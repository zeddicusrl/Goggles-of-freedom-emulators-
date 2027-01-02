/* The pretend radio's fifth life, part of sparrow2.c: open-avatar's own radio program. That mod starts neither DJI's radio nor a hook, but a program of its own, which shows up as 1209:5332 and is
 * spoken to in its own words. Here this program answers in its place, and plays the Walksnail Moonlight VTX on the other end.
 * What is real in it: the mod itself, its loader, its schedule, the order of its questions, its error correction, its picture. What is not: no radio wave is made up here. While linking, the
 * VTX is a burst of noise of the right length at the right time; its picture comes as the values that the radio's DSP would have read from the air (with some noise), not from samples.
 * The VTX answers only while the mod's transmitter is on, after 20 calls; it goes where the mod calls it, and is gone 2 s after the last call. Called on another channel than its own it is there after 60 calls. It cannot be bound.
 * Learned from open-avatar's public source (github.com/rockthecasbahh/open-avatar, AGPL-3.0: dsp/m7/ap_fpvos.c, service/s2_loader.c, include/fpvos_tx_sched.h); the code is our own.   SPDX-License-Identifier: MIT
 * Signal: a line "MHZ FILE", FILE made by src/signals/moonlight-tx.c: what is on the air at 40 and at 20 MHz, a byte a tone. */
#define MS 122880u                                        /* ticks of the radio's clock in a millisecond */
#define WRAP 1024ull
enum { M_MAGIC = 0x53565046, M_PKT = 0x57505646, SLOT = 65536, TLM = 61504, TONES = 1728 };
static struct { uint64_t t; double at; } clk;              /* the radio's clock: as fast as the real one at most, and not faster than its samples are taken */
static struct { uint32_t on, flags, burst, gen, seq, fires, misses, late, done, writes, last, slot; uint64_t next; uint64_t period; struct { uint32_t state, seq, addr; uint64_t until; } s[2]; } sch;      /* next: in 1/256 ticks */
static struct { uint64_t at[8]; int n, heard, mhz, alone; uint64_t last; } vtx;      /* its bursts: when our calls went out that they follow */
static struct { uint32_t want, wide, mod, delay; int gain; uint32_t cycles, hop; } ml;
static struct { const uint8_t *p; size_t n; char spec[300]; struct timespec at; int mhz; uint32_t from[2], cyc[2]; } film;
static uint32_t m_seq, m_nf = 2656, m_heat; static struct box *held;
static uint32_t bb28(uint64_t t) { return (uint32_t)(t / MS % WRAP) << 20 | (uint32_t)(t % MS); }
static void film_open(void) {
    struct stat s; if (stat(DIR "/signal", &s)) { film.mhz = 0; return; } if (film.mhz && !memcmp(&s.st_mtim, &film.at, sizeof film.at)) return;
    film.at = s.st_mtim; if (film.p) munmap((void *)film.p, film.n); film.p = NULL; film.mhz = 0; char b[300] = "", path[256]; int f = open(DIR "/signal", O_RDONLY | O_CLOEXEC), m; if (f >= 0) { (void)!read(f, b, sizeof b - 1); close(f); }
    if (sscanf(b, "%d %255s", &m, path) != 2 || (f = open(path, O_RDONLY | O_CLOEXEC)) < 0) return; if (!fstat(f, &s) && s.st_size > 64) { film.n = (size_t)s.st_size; film.p = mmap(NULL, film.n, PROT_READ, MAP_SHARED, f, 0); } close(f);
    const uint32_t *h = (const uint32_t *)film.p; if (film.p == MAP_FAILED || !film.p) { film.p = NULL; return; } if (h[0] != 0x4e4f4f4d) { say("signal %s: not one of moonlight-tx", path); munmap((void *)film.p, film.n); film.p = NULL; return; }
    film.from[0] = h[2]; film.cyc[0] = h[3]; film.from[1] = h[4]; film.cyc[1] = h[5]; film.mhz = vtx.mhz = m; say("a Moonlight VTX on %d MHz", m);
}
static int hears(void) { return film.mhz && abs((int)m_nf + 3186 - 3 - vtx.mhz) < 3; }
static int sends(void) { return vtx.heard >= 20 && clk.t + MS * 2 - vtx.last < 2000ull * MS && hears(); }
/* the clock goes on to t; on the way the calls go out, each handed over 1 ms before */
static void until(uint64_t t, int patient) {
    for (;;) { const double d = now() - clk.at; const double real = d * MS * 1000; if (real >= (double)(t - clk.t) || t <= clk.t) { if (real > (double)(t - clk.t) + 20. * MS) clk.at = now() - (double)(t - clk.t) / (MS * 1000.); break; } usleep((useconds_t)(((double)(t - clk.t) - real) / 122.88) + 50); }
    if (patient) for (int i = 0; i < 100; i++) { static char b[16384]; int f = open("/proc/stat", O_RDONLY | O_CLOEXEC); ssize_t n = f >= 0 ? read(f, b, sizeof b - 1) : 0; if (f >= 0) close(f); b[n > 0 ? n : 0] = 0; const char *r = strstr(b, "procs_running "); if (!r || atoi(r + 14) <= 1) break; usleep(1000); }
    while (sch.on && (sch.next >> 8) <= t + MS) {
        const uint64_t tx = sch.next >> 8; const int k = sch.seq & 1; for (int i = 0; i < 2; i++) if (sch.s[i].state == 2 && sch.s[i].until <= tx) { sch.s[i].state = 0; sch.done++; }
        vtx.at[vtx.n++ & 7] = tx;
        if (sch.s[k].state == 1 && sch.s[k].seq == sch.seq) {
            sch.fires++; sch.seq++; sch.last = bb28(tx); sch.slot = (uint32_t)k; if (sch.flags & 5) { sch.s[k].state = 2; sch.s[k].until = tx + sch.burst; } else { sch.s[k].state = 0; sch.done++; }
            if ((sch.flags & 1) && hears()) { if (tx - vtx.last > 2000ull * MS) vtx.heard = 0; vtx.heard++; vtx.last = tx; vtx.alone = 0; }
            else if ((sch.flags & 1) && film.mhz && clk.t + MS * 2 - vtx.last > 2000ull * MS && ++vtx.alone > 60) { vtx.alone = 0; vtx.mhz = (int)m_nf + 3183; say("the VTX looks for the goggles and finds them on %d MHz", vtx.mhz); }
        } else sch.misses++;
        sch.next += sch.period;
    }
    if (t > clk.t) { clk.at += (double)(t - clk.t) / (MS * 1000.); clk.t = t; if (clk.at < now() - .02) clk.at = now() - .02; }
    for (int i = 0; i < 2; i++) if (sch.s[i].state == 2 && sch.s[i].until <= clk.t) { sch.s[i].state = 0; sch.done++; }
}
static void catch_up(void) { const double d = now() - clk.at; if (d > .007) { const uint64_t n = (uint64_t)((d > .5 ? .5 : d) * MS * 1000 * .15); clk.at = now() - 1; until(clk.t + n, 0); clk.at = now(); } }      /* between its samples too, no faster than they come here: the mod reckons the time of 1.024 s by them */
static void told(uint32_t *o) {                          /* the schedule's words, in every slot */
    const uint32_t w[16] = { sch.gen, (uint32_t)((sch.next >> 8) % (WRAP * MS)), (uint32_t)(sch.next & 255), sch.seq, sch.fires, sch.misses, sch.late, sch.last, 0, sch.slot, 0, 0, 0, sch.done, sch.on ? 0x31535854 : 0,
        sch.s[0].state | sch.s[1].state << 4 | (sch.s[0].seq & 0x3fff) << 8 | (sch.s[1].seq & 0x3ff) << 22 }; memcpy(o, w, sizeof w);
}
static void heat(uint32_t *o) { const uint32_t n = (uint32_t)(clk.t / (200ull * MS)) % 255 + 1; m_heat = 45 | 44 << 8 | 50 << 16 | n << 24; o[30] = m_heat; }      /* 45 C, made up */
static uint32_t anchored(const uint32_t *p) {            /* a time of the 1.024 s clock becomes one of ours: the nearest to now */
    const uint64_t w = WRAP * MS, base = clk.t / w * w; uint64_t best = base + p[0]; if (best + w / 2 < clk.t) best += w; else if (best > clk.t + w / 2 && best >= w) best -= w;
    sch.next = best << 8 | (p[1] & 255); const uint32_t lo = p[1] >> 8; if (lo) { const int32_t d = (int32_t)((lo - ((uint32_t)sch.period & 0xffffff)) << 8) / 256; if (abs(d) < (int)(sch.period / 1000)) sch.period += (uint64_t)(int64_t)d; }
    sch.gen++; return 0;
}
static int m_reply(int t, uint32_t cmd, uint32_t st, const void *d, uint32_t n) { const uint32_t r[4] = { M_MAGIC, cmd, st, n }; return give(t, 1, r, 16) || (n && give(t, 1, d, n)) ? -1 : 0; }
static void store(uint32_t a, const uint8_t *d, uint32_t n) { pthread_mutex_lock(&mu); for (uint32_t i = 0; i + 4 <= n; i += 4) { uint32_t v; memcpy(&v, d + i, 4); *cell(a + i) = v; } pthread_mutex_unlock(&mu); }
static uint8_t m_data[20000];
static int rest(int t, struct box *m, uint32_t want) {     /* what belongs to a question: behind it or in the next transfers */
    uint32_t n = m->len > 16 ? m->len - 16 : 0; if (want > sizeof m_data) return -1; if (n > want) n = want; memcpy(m_data, m->b + 16, n);
    while (n < want && t == turn) { struct box *x = take(t, 3000); if (!x) return -1; const uint32_t k = x->len < want - n ? x->len : want - n; memcpy(m_data + n, x->b, k); n += k; free(x); }
    return n == want ? 0 : -1;
}
/* what the mod sends while the stream runs. 1: the stream is over */
static int orders(int t) {
    for (struct box *m; (m = take(t, 0)); free(m)) {
        uint32_t q[4]; if (m->len < 16) continue; memcpy(q, m->b, 16); if (q[0] == M_MAGIC) { held = m; return 1; } if (q[0] != M_PKT) continue;
        if (q[1] == 5) { free(m); return 1; }
        if (q[1] == 1) { if (!rest(t, m, q[3])) for (int k = 0; k < 2; k++) if (q[2] >= sch.s[k].addr && q[2] < sch.s[k].addr + 102400 && sch.s[k].state != 2) { sch.writes++; sch.s[k].state = 0; break; } }
        else if (q[1] == 2 && q[2] < 2) { sch.s[q[2]].seq = q[3]; sch.s[q[2]].state = 1; }
        else if (q[1] == 4) { anchored(q + 2); }
        else if (q[1] == 11) {
            if (q[2] < 0x80) { ml.want = q[2] & 1; ml.delay = q[3]; } else if (q[2] == 0x90) ml.wide = q[3] & 7; else if (q[2] == 0x8d) ml.mod = q[3] / 4;
            else if (q[2] == 0x92) { m_nf = q[3] & 0xffff; if (sends()) vtx.mhz = (int)m_nf + 3183; ml.hop++; say("the mod goes to %d MHz", m_nf + 3183); }
            else if (q[2] == 0x93) { const int s = (int32_t)q[3]; sch.next += (uint64_t)(int64_t)(s * (ml.wide & 1 ? 96 : 192) / 35 * 256); }
        }
    }
    return t != turn;
}
static uint32_t m_rand(void) { static uint32_t r = 2463534242u; r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; }
static void head(uint8_t *b, uint32_t mark, uint32_t bytes) { uint32_t *h = (uint32_t *)b; memset(b, 0, 64); if (!++m_seq) m_seq = 1; h[0] = h[2] = m_seq; h[1] = 0x31514946; h[3] = bb28(clk.t); h[6] = mark; h[7] = bytes; h[10] = ml.hop << 24; h[11] = m_nf; }
/* linking: 1 ms of one antenna at 5.6 million samples a second. The VTX: noise, 1288.91 us after our call, for as long as its burst lasts */
static int link_slot(int t) {
    static uint8_t b[32768]; until(clk.t + MS, 1); if (orders(t)) return 1; head(b, 1, 22400); int16_t *x = (int16_t *)(b + 64); const uint64_t from = clk.t - MS - 192; const uint32_t len = (uint32_t)((sch.period >> 8) < 7000 * 122.88 ? 5100 * 122.88 : 5380 * 122.88); const int on = sends(); const uint32_t step = 5615;      /* 21.943 ticks a sample, in 1/256 */
    for (int b0 = 0; b0 < 5600; b0 += 560) for (int p = 0; p < 35; p++) for (int n = 0; n < 16; n++) {
        const uint64_t at = from + ((uint64_t)(b0 + n * 35 + p) * 12288 / 560); (void)step; int amp = 6; if (on) for (int k = 0; k < 8 && k < vtx.n; k++) { const uint64_t v = vtx.at[k] + 158381; if (at >= v && at < v + len) amp = 700; }
        const uint32_t r = m_rand(); int16_t *o = x + 2 * (b0 + p * 16 + n); o[0] = (int16_t)(((int)(r & 255) + (int)(r >> 8 & 255) - 255) * amp >> 7); o[1] = (int16_t)(((int)(r >> 16 & 255) + (int)(r >> 24) - 255) * amp >> 7); }
    for (int i = 12; i < 16; i++) ((uint32_t *)b)[i] = 50000; uint32_t *w = (uint32_t *)(b + TLM - 32768); memset(w, 0, 128); told(w); heat(w); ((uint32_t *)b)[8191] = m_seq; return give(t, 1, b, sizeof b);
}
/* its picture: a word a tone, six values of five bits, as the DSP writes them for 64-QAM, in 64 kinds of noise */
static uint32_t soft[64][64];
static void soft_make(void) {
    for (int k = 0; k < 64; k++) for (int b = 0; b < 64; b++) { uint32_t w = 0; for (int ax = 0; ax < 2; ax++) {
        const int c = b >> 3 * ax; const double s42 = 1 / sqrt(42); double a = (c & 2 ? (c & 4 ? 7 : 5) : (c & 4 ? 1 : 3)) * s42, g = 0; for (int i = 0; i < 6; i++) g += m_rand() / 4294967296. - .5; a = (c & 1 ? -a : a) + g * 1.414 * .05;      /* 23 dB */
        const double v[3] = { a, .617 - fabs(a), .309 - fabs(fabs(a) - .617) }; for (int i = 0; i < 3; i++) { int q = (int)lrint(v[i] * 10.9); q = q > 15 ? 15 : q < -15 ? -15 : q; w |= (uint32_t)(q + 16) << (16 * ax + 5 * i); } } soft[k][b] = w; }
}
static uint8_t m_slot[SLOT];
static int m_send(int t) { uint32_t *w = (uint32_t *)(m_slot + TLM); memset(w, 0, 128); told(w); heat(w); ((uint32_t *)m_slot)[16383] = m_seq; return give(t, 1, m_slot, SLOT); }
static int picture(int t) {                              /* Moonlight mode, a cycle at a time, until the mod ends it. 1: the stream is over too */
    if (!soft[0][0]) soft_make(); uint64_t base = sch.next; uint32_t gen = sch.gen; ml.cycles = 0; say("Moonlight mode, %d MHz", ml.wide & 1 ? 40 : 20);
    while (t == turn) {
        if (!(ml.cycles & 7)) film_open();
        if (gen != sch.gen) { gen = sch.gen; base = sch.next; }
        const int nar = !(ml.wide & 1), rows = nar ? 12 : 24, slots = nar ? 8 : 12, pairs = nar ? 3 : 4, wide = (sch.period >> 8) < 7000 * 122.88, go = sends() && film.p; const uint64_t tx = base >> 8, r0 = tx + (ml.delay >> 8), len = (uint64_t)((nar ? 5200 : 4950) * 122.88);
        for (int q = 0; q < slots; q++) {
            until(r0 + len * (uint64_t)(q + 1) / (uint64_t)slots, 1); if (orders(t)) return 1; if (!ml.want) return 0;
            if (!go) { if (q % 3 == 2) { head(m_slot, 0x4d57000e, 0); ((uint32_t *)m_slot)[8] = ml.cycles; if (m_send(t)) return 1; } continue; }
            head(m_slot, 0x4d570000 | (uint32_t)q, (uint32_t)pairs * 13824); uint32_t *h = (uint32_t *)m_slot, *o = (uint32_t *)(m_slot + 4096); h[8] = ml.cycles; h[9] = (1u << pairs) - 1 | 256;
            const int bank = q * pairs * 2 / rows, ok = ml.mod == 6 && wide == !nar; const uint8_t *src = film.p + film.from[nar] + (size_t)(ml.cycles % film.cyc[nar]) * 4 * (size_t)rows * 1536 + (size_t)q * (size_t)pairs * 2 * 1536;
            for (int r = 0; r < 2 * pairs; r++) { const int pr = (q * pairs * 2 + r) % rows / 2, c0 = (8 + 3 * ((1 + pr) % 3)) % 9; uint32_t rn = m_rand();
                for (int hf = 0; hf < 2; hf++) { const int c = hf ? (c0 + 8) % 9 : c0; for (int i = 0; i < TONES / 2; i++) { if (i % 9 == c) { *o++ = 0x42104210; continue; } rn = rn * 1664525u + 1013904223u; *o++ = soft[rn >> 26][ok ? *src & 63 : rn >> 16 & 63]; src++; } } } (void)bank;
            if (m_send(t)) return 1;
        }
        head(m_slot, 0x4d57000f, 1024); uint32_t *h = (uint32_t *)m_slot, *v = h + 16; h[8] = ml.cycles; memset(v, 0, 1024);
        v[0] = ml.cycles; v[1] = go ? 3 : 0; v[2] = (uint32_t)rows * 4; v[3] = go ? (uint32_t)rows * 2 : 0; v[7] = 1500; v[8] = (uint32_t)rows * 4 * 1200; v[9] = (uint32_t)rows * 4; v[10] = go ? 100000 : 400; v[11] = 400; v[14] = 4; v[18] = 300; v[19] = nar ? 44800 : 44800; v[20] = 0x14141414; v[24] = sch.fires; v[25] = sch.misses; v[29] = (uint32_t)(tx % (WRAP * MS)); v[31] = (uint32_t)sch.period; v[33] = ml.wide;
        for (int a = 0; a < 4; a++) { v[36 + a] = go ? 100000 : 400; v[40 + a] = 400; v[44 + a] = 16384; } if (m_send(t)) return 1;
        ml.cycles++; base += sch.period; if (!sch.on) return 0; while ((base >> 8) + (ml.delay >> 8) + len < clk.t) base += sch.period;
        static double t0; static uint32_t c0; if (ml.cycles <= c0) { t0 = now(); c0 = ml.cycles; } if (now() - t0 > 2) { state("%s, %d MHz, %s, %.1f bursts/s\n", LIFE[life], m_nf + 3183, go ? "the VTX sends its picture" : "no VTX", t0 ? (ml.cycles - c0) / (now() - t0) : 0); t0 = now(); c0 = ml.cycles; }
    }
    return 1;
}
static void bridge(int t) {
    memset(&sch, 0, sizeof sch); memset(&vtx, 0, sizeof vtx); memset(&ml, 0, sizeof ml); ml.mod = 6; film.mhz = 0; clk.t = 5000ull * MS; clk.at = now(); held = NULL; uint32_t dsp = 0;
    while (t == turn) {
        struct box *m = held ? held : take(t, 200); held = NULL; catch_up(); film_open(); if (!m) continue; uint32_t q[4]; if (m->len < 16) { free(m); continue; } memcpy(q, m->b, 16); if (q[0] != M_MAGIC) { free(m); continue; }
        uint32_t o[32] = { 0 };
        switch (q[1]) {
        case 2: { const uint32_t n = q[3] & ~3u; if (!n || n > 4096) { m_reply(t, 2, 0xe0000001, NULL, 0); break; } pthread_mutex_lock(&mu); for (uint32_t i = 0; i < n; i += 4) { const uint32_t v = *cell(q[2] + i); memcpy(m_data + i, &v, 4); } pthread_mutex_unlock(&mu); m_reply(t, 2, 0, m_data, n); break; }
        case 8: case 18: if (rest(t, m, q[3])) { m_reply(t, q[1], 0xe000000a, NULL, 0); break; } if (q[1] == 8) store(q[2], m_data, q[3]); m_reply(t, q[1], 0, NULL, 0); break;
        case 4: m_nf = q[2] & 0xffff; o[0] = m_nf; o[1] = 3; for (int i = 2; i < 6; i++) o[i] = 400; say("the mod listens on %d MHz", m_nf + 3183); m_reply(t, 4, 0, o, 44); break;
        case 11: o[0] = 0x73100000; o[1] = 102400; o[4] = bb28(clk.t); m_reply(t, 11, 0, o, 44); break;
        case 15: o[0] = 0x43314c46; o[30] = m_seq; m_reply(t, 15, 0, o, 128); break;
        case 21: if (!q[2]) dsp = 2; o[0] = dsp; o[14] = (uint32_t)(clk.t / MS); o[15] = bb28(clk.t); m_reply(t, 21, 0, o, 64); break;
        case 19: { const uint32_t n = q[3]; uint32_t st = 0; if (n > 4096 || rest(t, m, n)) { m_reply(t, 19, 0xe0000031, NULL, 0); break; } uint32_t p[256]; memcpy(p, m_data, n < 1024 ? n : 1024);
            if (q[2] == 1) { const uint32_t g = sch.gen; memset(&sch, 0, sizeof sch); sch.gen = g; sch.flags = p[0]; sch.period = p[1]; sch.burst = p[3]; sch.s[0].addr = p[6]; sch.s[1].addr = p[7]; vtx.n = 0; }
            else if (q[2] == 2) { sch.seq = p[2]; anchored(p); sch.on = 1; } else if (q[2] == 3) anchored(p); else if (q[2] == 4) sch.on = 0; else if (q[2] == 6 && p[0] < 2) { sch.s[p[0]].seq = p[1]; sch.s[p[0]].state = 1; }
            told(o); o[16] = sch.writes; m_reply(t, 19, st, o, 80); break; }
        case 16: case 20: { const int all = q[3] == 0xffffffff; const uint32_t r[4] = { M_MAGIC, q[1], 0, all ? q[3] : q[3] * SLOT }; free(m); m = NULL; if (give(t, 1, r, 16)) break; ml.want = ml.wide = 0; m_seq += 16; state("%s, %d MHz, calling\n", LIFE[life], m_nf + 3183);
            for (uint32_t i = 0; (all || i < q[3]) && t == turn; i++) { if (ml.want && sch.on) { if (picture(t)) break; m_seq += 16; } if (link_slot(t)) break; if (!(i & 255)) film_open(); } sch.on = 0; break; }
        default: m_reply(t, q[1], 0xdead0001, NULL, 0);
        }
        free(m);
    }
    free(held); held = NULL;
}
