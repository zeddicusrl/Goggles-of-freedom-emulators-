// Shows what obsview.py sends. It has its own clock, so that the warning also comes when that program stops or hangs. SPDX: MIT
const PORT = location.port || 5780, LOST = 700, SILENT = 1000;      // ms without a picture; without any word from the program
const $ = s => document.querySelector(s), canvas = $('#picture'), body = document.body, now = () => performance.now();
let ws, state = null, heard = 0, drawn = 0, ever = false, shape = [16, 9], paint = null, since = 0;

function webgl() {
  const gl = canvas.getContext('webgl', { alpha: false, antialias: false }); if (!gl) return null;
  const p = gl.createProgram(), add = (t, s) => { const x = gl.createShader(t); gl.shaderSource(x, s); gl.compileShader(x); gl.attachShader(p, x); };
  add(gl.VERTEX_SHADER, 'attribute vec2 a; varying vec2 v; void main() { v = vec2(a.x, 1. - a.y); gl_Position = vec4(a * 2. - 1., 0, 1); }');
  add(gl.FRAGMENT_SHADER, 'precision mediump float; varying vec2 v; uniform sampler2D t; void main() { gl_FragColor = vec4(texture2D(t, v).rgb, 1); }');
  gl.linkProgram(p); if (!gl.getProgramParameter(p, gl.LINK_STATUS)) return null;
  gl.useProgram(p); gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([0, 0, 1, 0, 0, 1, 1, 1]), gl.STATIC_DRAW);
  const at = gl.getAttribLocation(p, 'a'); gl.enableVertexAttribArray(at); gl.vertexAttribPointer(at, 2, gl.FLOAT, false, 0, 0);
  gl.bindTexture(gl.TEXTURE_2D, gl.createTexture()); gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1);
  for (const [k, v] of [[gl.TEXTURE_MIN_FILTER, gl.LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, k, v);
  return (w, h, b) => { gl.viewport(0, 0, w, h); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGB, w, h, 0, gl.RGB, gl.UNSIGNED_BYTE, b); gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4); };
}
function plain() {
  const c = canvas.getContext('2d'); let im;
  return (w, h, b) => {
    if (!im || im.width !== w || im.height !== h) im = c.createImageData(w, h);
    const o = im.data; for (let i = 0, j = 0; i < b.length; i += 3, j += 4) { o[j] = b[i]; o[j + 1] = b[i + 1]; o[j + 2] = b[i + 2]; o[j + 3] = 255; } c.putImageData(im, 0, 0);
  };
}
function fit() { if (!canvas) return; const k = Math.min(innerWidth / shape[0], innerHeight / shape[1]); canvas.style.width = shape[0] * k + 'px'; canvas.style.height = shape[1] * k + 'px'; }
function picture(buf) {
  const d = new DataView(buf); if (buf.byteLength < 16 || d.getUint32(0, true) !== 0x3156474f) return;       // OGV1
  const w = d.getUint16(4, true), h = d.getUint16(6, true); if (buf.byteLength !== 16 + w * h * 3) return;
  if (canvas.width !== w || canvas.height !== h) { canvas.width = w; canvas.height = h; }
  const s = [d.getUint16(8, true), d.getUint16(10, true)]; if (s + '' !== shape + '') shape = s; fit();
  paint ||= webgl() || plain(); paint(w, h, new Uint8Array(buf, 16)); drawn = now() - d.getUint32(12, true); ever = true;
}
function connect() {
  const s = ws = new WebSocket(`ws://127.0.0.1:${PORT}/ws`); s.binaryType = 'arraybuffer';
  s.onopen = () => { if (!canvas) s.send('state only'); };
  s.onmessage = e => { if (s !== ws) return; heard = now(); if (typeof e.data === 'string') state = JSON.parse(e.data); else { picture(e.data); s.send('ack'); } check(); };
  s.onclose = () => { if (s === ws) setTimeout(connect, 1000); };
}
// What to say: [big words or '', small words, note, whether the picture itself still moves]
function judge() {
  const t = now(), dead = t - heard > SILENT;
  if (!heard) return ['NO PICTURE', 'Goggles View is not running', ''];
  if (dead) return ['SIGNAL LOST', `Goggles View stopped ${ago((t - heard) / 1000)}`, ''];
  const s = state || {}, sec = s.since || 0;
  if (s.state === 'stuck') return ['GOGGLES STOPPED', `no answer from them for ${ago(sec, '')}`, ''];
  if (s.state === 'unseen') return ['', '', 'No signal check: decoded in the goggles'];
  if (s.state === 'waiting') return ['NO SIGNAL YET', s.label || 'waiting for the first picture', ''];
  if (s.state === 'lost') return ['SIGNAL LOST', `no good picture for ${ago(sec, '')}`, '', canvas && t - drawn < LOST];
  if (canvas && (!ever || t - drawn > LOST)) return ['SIGNAL LOST', ever ? `last picture ${ago((t - drawn) / 1000)}` : 'waiting for the next picture', ''];
  if (s.state === 'same') return ['', '', `Picture has not changed for ${Math.floor(sec)} s`];
  return ['', '', ''];
}
function ago(s, end = ' ago') { return (s < 60 ? `${Math.floor(s)} s` : `${Math.floor(s / 60)} min ${Math.floor(s % 60)} s`) + end; }
function put(e, t) { if (e.textContent !== t) e.textContent = t; }
function check() {
  const [big, small, note, live] = judge();
  body.classList.toggle('lost', !!big); body.classList.toggle('live', !!big && !!live); body.classList.toggle('note', !big && !!note);
  put($('#warning b'), big); put($('#warning span'), small); put($('#note'), note);
}
addEventListener('resize', fit); setInterval(check, 100); check(); connect();
