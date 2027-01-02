# makes the guest test program: every changed instruction, awkward numbers, all modes
ops=[]
for sz,ts in(('h',('8h','4h')),('s',('4s','2s'))):
    for t in ts:
        for o in 'fadd fsub fmul fmla fmls fmax fmin fmaxnm fminnm'.split(): ops.append((f'{o} v0.{t}, v1.{t}, v2.{t}',sz))
        if sz=='h':
            ops.append((f'faddp v0.{t}, v1.{t}, v2.{t}',sz))
            for i in(0,3,7):
                for o in('fmul','fmla','fmls'): ops.append((f'{o} v0.{t}, v1.{t}, v2.h[{i}]',sz))
            for o in 'fcvtzs fcvtns fcvtms fcvtps fcvtas scvtf'.split(): ops.append((f'{o} v0.{t}, v1.{t}',sz))
            for n in(1,4,9,10,16): ops.append((f'scvtf v0.{t}, v1.{t}, #{n}',sz)); ops.append((f'fcvtzs v0.{t}, v1.{t}, #{n}',sz))
for o in('fadd','fsub','fmul','fnmul'): ops.append((f'{o} s0, s1, s2','s'))
for o in('fmadd','fmsub','fnmadd','fnmsub'): ops.append((f'{o} s0, s1, s2, s3','s'))
for t in('16b','8b','8h','4h','4s','2s'): ops.append((f'sqabs v0.{t}, v1.{t}','h' if t[-1]!='s' else 's'))
# same register as source and destination
for o in('fadd v0.8h, v0.8h, v1.8h','fmla v0.8h, v0.8h, v1.8h','faddp v0.8h, v1.8h, v0.8h','fmla v0.4s, v1.4s, v0.4s','fmls v0.8h, v1.8h, v0.h[2]'): ops.append((o,'h' if '8h' in o else 's'))
# 16-bit compares, by-element single precision, and single numbers converted between half and single precision
for t in('8h','4h'):
    for o in 'fcmeq fcmge fcmgt facge facgt'.split(): ops.append((f'{o} v0.{t}, v1.{t}, v2.{t}','h'))
    for o in 'fcmeq fcmge fcmgt fcmle fcmlt'.split(): ops.append((f'{o} v0.{t}, v1.{t}, #0.0','h'))
for t in('4s','2s'):
    for i in(0,1,3):
        for o in('fmul','fmla','fmls'): ops.append((f'{o} v0.{t}, v1.{t}, v2.s[{i}]','s'))
ops.append(('fmls v0.4s, v1.4s, v0.s[2]','s'))
ops+=[('fcmgt v0.8h, v1.8h, v0.8h','h'),('fcmlt v0.8h, v0.8h, #0.0','h'),('fcvt h0, s1','s'),('fcvt s0, h1','h')]
print('''#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint64_t u; static u S; static u rn(void){S^=S<<13;S^=S>>7;S^=S<<17;return S*0x2545F4914F6CDD1DULL;}
static const uint16_t H[]={0,0x8000,1,0x8001,0x3ff,0x83ff,0x400,0x8400,0x401,0x7bff,0xfbff,0x7c00,0xfc00,0x7c01,0xfe00,0x7e55,0x3c00,0xbc00,0x3c01,0x7800,0x77ff,0x0200,0x1400};
static const uint32_t F[]={0,0x80000000,1,0x80000001,0x7fffff,0x807fffff,0x800000,0x80800000,0x800001,0x7f7fffff,0xff7fffff,0x7f800000,0xff800000,0x7f800001,0xffc00000,0x7fc12345,0x3f800000,0xbf800000,0x3f800001,0x7f000000};
static uint16_t h(int k){u r=rn();if(k==0)return r;if(k==1)return (r>>20&3)?r&0xbfff:H[(r>>32)%(sizeof H/2)];if(k==2)return (r&0x8000)|((8+(r>>16)%14)<<10)|(r>>40&0x3ff);if(k==3)return (r&0x8000)|((r>>16)%6)<<10|(r>>40&0x3ff);return (r&0x8000)|((10+(r>>16)%6)<<10)|(r>>40&0x380);}
static uint32_t f(int k){u r=rn();if(k==0)return r;if(k==1)return (r>>40&3)?(uint32_t)r:F[(r>>32)%(sizeof F/4)];if(k==2)return (r&0x80000000)|((100+(r>>32)%50)<<23)|(r&0x7fffff);if(k==3)return (r&0x80000000)|((50+(r>>32)%30)<<23)|(r&0x7fffff);return (r&0x80000000)|((120+(r>>32)%16)<<23)|(r&0x780000);}
static const uint32_t X[]={0x0401,0x3401,0x00800001,0x3e800001,1};typedef struct{uint32_t w[4];}Q; static Q q[4],o;
static void hash(u*z,const void*p,int n){const uint8_t*b=p;while(n--){*z=(*z^*b++)*0x100000001b3ULL;}}
int main(int c,char**v){int N=c>1?atoi(v[1]):2000;u seed=c>2?strtoull(v[2],0,0):1;u all=0xcbf29ce484222325ULL;''')
for i,(o,sz) in enumerate(ops):
    print(f'''{{u z=0xcbf29ce484222325ULL;S=seed*0x9e3779b97f4a7c15ULL+{i}*77777+1;static const u M[]={{0,1<<24,1<<19,(1<<24)|(1<<19),1<<25,1<<22,2<<22,3<<22,1<<26}};
for(int m=0;m<9;m++)for(int p=0;p<4;p++)for(int k=0;k<5;k++)for(int n=0;n<N;n++){{u sr=0;
for(int a=0;a<4;a++)for(int j=0;j<{'8' if sz=='h' else '4'};j++){{int kk=(n&15)==15&&j==3?1:k; if({1 if sz=='h' else 0})((uint16_t*)q[a].w)[j]=h(kk);else q[a].w[j]=f(kk);}}
u cr=M[m],out;asm volatile("msr fpcr,%[c]\\n msr fpsr,%[s]\\n cbz %w[p],9f\\n fmov h4,#1.0\\n fmov h5,#3.0\\n fdiv h6,h4,h5\\n fmov s4,#1.0\\n fmov s5,#3.0\\n fdiv s6,s4,s5\\n tbz %w[p],#1,9f\\n ldr s4,[%[x]]\\n ldr s5,[%[x],#4]\\n fmul h6,h4,h5\\n ldr s4,[%[x],#8]\\n ldr s5,[%[x],#12]\\n fmul s6,s4,s5\\n tbz %w[p],#0,9f\\n ldr s4,[%[x],#16]\\n fadd h6,h4,h5\\n fadd s6,s4,s5\\n 9: ldp q0,q1,[%[q]]\\n ldp q2,q3,[%[q],#32]\\n {o}\\n str q0,[%[o]]\\n mrs %[r],fpsr\\n msr fpcr,xzr":[r]"=&r"(out):[c]"r"(cr),[s]"r"(sr),[p]"r"(p),[x]"r"(X),[q]"r"(q),[o]"r"(&o):"v0","v1","v2","v3","v4","v5","v6","memory");
hash(&z,&o,16);hash(&z,&out,4);}}
printf("%016llx {o}\\n",(unsigned long long)z);hash(&all,&z,8);}}''')
print('printf("ALL %016llx\\n",(unsigned long long)all);return 0;}')
