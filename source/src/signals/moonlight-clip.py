"""An x265 stream with one slice a row of blocks, headers rewritten to the shape a Moonlight VTX sends and open-avatar reads: the reference set in the sequence's header, no wavefronts.   moonlight-clip.py IN.hevc OUT.hevc   SPDX: MIT
IN: x265 with slices=12:wpp=1, 1280x720, one key picture at the start, no B pictures"""
import re,sys
class R:
    def __init__(s,b): s.b=b; s.i=0
    def u(s,k):
        v=0
        for _ in range(k): v=v<<1|(s.b[s.i>>3]>>(7-(s.i&7))&1); s.i+=1
        return v
    def ue(s):
        z=0
        while not s.u(1): z+=1
        return (1<<z)-1+s.u(z)
    def se(s): v=s.ue(); return (v+1)//2 if v&1 else -(v//2)
class W:
    def __init__(s): s.t=''
    def u(s,v,k): s.t+=format(v,'0%db'%k) if k else ''
    def ue(s,v): b=bin(v+1)[2:]; s.t+='0'*(len(b)-1)+b
    def se(s,v): s.ue(2*v-1 if v>0 else -2*v)
    def end(s):
        s.t+='1'; s.t+='0'*(-len(s.t)%8); return bytes(int(s.t[i:i+8],2) for i in range(0,len(s.t),8))
def bare(b): return re.sub(b'\0\0\3',b'\0\0',b)
def esc(b):
    o=bytearray(); z=0
    for c in b:
        if z>=2 and c<=3: o.append(3); z=0
        o.append(c); z=0 if c else z+1
    return bytes(o)
def copy(r,w,f,*a): i=r.i; v=getattr(r,f)(*a); w.t+=''.join(str(r.b[k>>3]>>(7-(k&7))&1) for k in range(i,r.i)); return v
S={}
def sps(b):
    r=R(b); w=W(); c=lambda f,*a: copy(r,w,f,*a)
    c('u',8); [c('u',8) for _ in range(12)]; c('ue'); c('ue'); S['w']=c('ue'); S['h']=c('ue')
    if c('u',1): [c('ue') for _ in range(4)]
    c('ue'); c('ue'); S['poc']=c('ue')+4; c('u',1); c('ue'); c('ue'); c('ue'); m=c('ue')+3; S['ctb']=m+c('ue'); c('ue'); c('ue'); c('ue'); c('ue')
    assert not c('u',1); c('u',1); S['sao']=c('u',1); assert not c('u',1)
    assert r.ue()==0; w.ue(1); w.ue(1); w.ue(0); w.ue(0); w.u(1,1)
    assert not c('u',1); S['tmvp']=c('u',1); c('u',1); r.u(1); w.u(0,1); w.u(0,1); return w.end()      # without the VUI
def pps(b):
    r=R(b); w=W(); c=lambda f,*a: copy(r,w,f,*a)
    c('ue'); c('ue'); S['dep']=r.u(1); w.u(0,1); assert not c('u',1); S['extra']=c('u',3); c('u',1); S['ci']=c('u',1); c('ue'); c('ue'); c('se'); c('u',1); c('u',1); c('u',1); S['cuqp']=w.t[-1]
    if S['cuqp']=='1': c('ue')
    c('se'); c('se'); c('u',1); wp=c('u',1); wb=c('u',1); c('u',1); t=c('u',1); S['wpp']=r.u(1); w.u(0,1); S['across']=c('u',1); S['dbc']=c('u',1); assert not t and not wp and not S['dbc'],(t,wp,S)
    for _ in range(1): assert not c('u',1)
    c('u',1); c('ue'); c('u',1); c('u',1); return w.end()
def sl(b,t):
    r=R(b); w=W(); c=lambda f,*a: copy(r,w,f,*a); n=-(-S['w']>>S['ctb'])*-(-S['h']>>S['ctb'])
    first=c('u',1)
    if t>=16: c('u',1)
    c('ue')
    if not first:
        if S['dep']: assert not r.u(1)
        c('u',(n-1).bit_length())
    c('u',S['extra']); ty=c('ue')
    if t<16:
        c('u',S['poc']); assert r.u(1)==0; k=r.ue(); assert r.ue()==0; q=[(r.ue(),r.u(1)) for _ in range(k)]; assert q[0]==(0,1); w.u(1,1)
        if S['tmvp']: c('u',1)
    if S['sao']: c('u',1); c('u',1)
    if ty==1:
        if c('u',1): assert c('ue')==0
        if S['ci']: c('u',1)
        c('ue')
    c('se')
    if S['across']: c('u',1)
    if S['wpp']: assert r.ue()==0
    assert r.u(1)==1
    return w.end()+b[(r.i+7)//8:]
def shape(d):
    o=b''
    for x in re.split(b'\0\0\1',d)[1:]:
        x=x.rstrip(b'\0') ; t=x[0]>>1; h=x[:2]; b=bare(x[2:])
        if t==33: b=sps(b)
        elif t==34: b=pps(b)
        elif t in(39,40,35): continue
        elif t<32: b=sl(b,t); t2=19 if t>=16 else 1; h=bytes([t2<<1,1])
        o+=b'\0\0\0\1'+h+esc(b)
    return o
if __name__=='__main__': d=shape(open(sys.argv[1],'rb').read()); open(sys.argv[2],'wb').write(d); print(S,len(d))
