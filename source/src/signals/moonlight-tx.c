/* moonlight-tx: a made-up Walksnail Moonlight VTX for the pretend radio (src/moonlight.h). Takes an H.265 stream (moonlight-clip.py) and writes, for every tone of every burst, the bits that are on the air:
 * 128 bursts 40 MHz wide and 128 of 20 MHz, 64-QAM, a byte a tone.   moonlight-tx VIDEO.hevc PICTURES40 PICTURES20 > OUT
 * The order of the bits on the air, the code and the scrambler are findings of open-avatar by Rockthecasbahh and its contributors, built on fpvOS by bkleiner
 * (github.com/Rockthecasbahh/open-avatar at 234f181: service/ml_wide_host.c, service/ar8030_ldpc.c, include/ml_ldpc8.h). open-avatar/interleaver.c is a part of it, text unchanged; so this program is under their licence.
 * SPDX-License-Identifier: AGPL-3.0-or-later */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "open-avatar/interleaver.c"
enum { N = 2304, K = 1152, THIRD = 768, Z = 96 };
static uint32_t at[2][96 * N];
static void order40(uint32_t *to, unsigned held) {
    static uint16_t narrow[2 * N], next[THIRD][97], list[THIRD]; memset(next, 0, sizeof next); (void)ar8030_interleaver(0, narrow);
    for (int i = 0; i < N; i++) list[narrow[i] % THIRD] = (uint16_t)(i % THIRD);
    for (int count = 1; count >= 0; count--) {
        for (unsigned p = 0; p < 16 * held * N; p++) {
            const unsigned s = p / held / 48, k = p / held % 48, v = (30 + 4 * (s / 32) + 96 - s % 32 / 8 + 48 * (s % 2) + 27 * k) % 96, in = (p + 384 + 240 * (held - 1 - p % held) + 3 * 48 * held * (k + 1)) % THIRD;
            if (count) next[in][v]++; else to[--next[in][v] * THIRD + list[in]] = p;
        }
        for (int in = 0; count && in < THIRD; in++) for (int v = 1; v < 96; v++) next[in][v] = (uint16_t)(next[in][v] + next[in][v - 1]);
    }
}
static const int E[12][8] = { { 1,94, 2,73, 8,55, 9,83 }, { 1,27, 5,22, 6,79, 7,9 }, { 3,24, 4,22, 5,81, 7,33 }, { 0,61, 2,47, 8,65, 9,25 }, { 2,39, 6,84, 9,41, 10,72 }, { 4,46, 5,40, 7,82, 11,79 },
    { 2,95, 3,53, 9,14, 10,18 }, { 1,11, 2,73, 6,2, 9,47 }, { 0,12, 4,83, 5,24, 7,43 }, { 5,94, 7,59, 10,70, 11,72 }, { 2,7, 3,65, 8,39, 9,49 }, { 0,43, 5,66, 7,41, 11,26 } };      /* and column 11 in rows 1, 2 and 8 */
static void encode(const uint8_t *d, uint8_t *c) {          /* 144 bytes to 2,304 bits */
    uint8_t s[12][Z]; for (int i = 0; i < K; i++) c[i] = d[i / 8] >> (7 - i % 8) & 1;
    for (int r = 0; r < 12; r++) for (int v = 0; v < Z; v++) { int x = r == 5; for (int j = 0; j < 8; j += 2) x ^= c[E[r][j] * Z + (v + E[r][j + 1]) % Z]; if (r == 1) x ^= c[11 * Z + (v + 12) % Z]; if (r == 2) x ^= c[11 * Z + v]; if (r == 8) x ^= c[11 * Z + (v + 51) % Z]; s[r][v] = (uint8_t)x; }
    uint8_t *p = c + 12 * Z; for (int v = 0; v < Z; v++) { int x = 0; for (int r = 0; r < 12; r++) x ^= s[r][v]; p[v] = (uint8_t)x; }
    for (int r = 0; r < 11; r++) for (int v = 0; v < Z; v++) { int x = s[r][v]; if (r) x ^= p[r * Z + v]; if (r == 0) x ^= p[(v + 7) % Z]; if (r == 5) x ^= p[v]; p[(r + 1) * Z + v] = (uint8_t)x; }
    for (int v = 0; v < Z; v++) if ((s[11][v] ^ p[(v + 7) % Z] ^ p[11 * Z + v]) & 1) { fprintf(stderr, "the code does not close\n"); exit(1); }
}
int main(int n, char **a) {
    static uint8_t vid[1 << 24], data[32767], mask[13824]; FILE *f = n < 4 ? NULL : fopen(a[1], "rb"); if (!f) { fprintf(stderr, "moonlight-tx VIDEO.hevc PICTURES40 PICTURES20 > OUT\n"); return 2; } const size_t len = fread(vid, 1, sizeof vid, f); fclose(f);
    static size_t pic[4096]; int pics = 0; int slice = 1;
    for (size_t i = 0; i + 6 < len; i++) if (!vid[i] && !vid[i + 1] && !vid[i + 2] && vid[i + 3] == 1) { const int t = vid[i + 4] >> 1, first = t < 32 ? vid[i + 6] >> 7 : 1; if (first && slice) pic[pics++] = i; slice = t < 32; }
    pic[pics] = len; fprintf(stderr, "%d pictures\n", pics);
    for (int i = 0; i < 32767; i++) data[i] = i < 15 ? 1 : data[i - 14] ^ data[i - 15];
    for (int i = 0; i < 8 * 13824; i++) if (data[(5097 + i) % 32767]) mask[i / 8] |= (uint8_t)(0x80 >> i % 8);
    order40(at[0], 6); if (ar8030_interleaver_wide(20, 10, at[1]) != 48) { fprintf(stderr, "order\n"); return 1; }
    enum { CYC = 128 }; const uint32_t h[16] = { 0x4e4f4f4d, 1, 64, CYC, 64 + CYC * 4 * 24 * 1536, CYC }; fwrite(h, 64, 1, stdout);
    for (int nar = 0; nar < 2; nar++) {
        const int words = nar ? 48 : 96, rows = nar ? 12 : 24, rec = words / 2, room = rec * 280, want = atoi(a[2 + nar]); static uint8_t q[1 << 25]; size_t qn = 0, qo = 0; int given = 0;
        for (int b = 0; b < CYC * 4; b++) {
            while (given < want && given * (CYC * 4) <= b * want) { const size_t l = pic[given % pics + 1] - pic[given % pics]; memcpy(q + qn, vid + pic[given % pics], l); qn += l; given++; }
            uint8_t bank[13824] = { 0 }, all[13440] = { 0 }; const int l = qn - qo > (size_t)room ? room : (int)(qn - qo); memcpy(all, q + qo, (size_t)l); qo += (size_t)l;
            for (int r = 0; r < rec; r++) { uint8_t *o = bank + r * 288; o[0] = (uint8_t)b; o[1] = (uint8_t)(l >> 8); o[2] = (uint8_t)l; o[7] = 0x5a; memcpy(o + 8, all + r * 280, 280); }
            for (int i = 0; i < words * 144; i++) bank[i] ^= mask[i];
            static uint8_t tone[24 * 1536]; memset(tone, 0, sizeof tone);
            for (int w = 0; w < words; w++) { uint8_t c[N]; encode(bank + w * 144, c); for (int i = 0; i < N; i++) { const uint32_t p = at[nar][w * N + i]; tone[p / 6] |= (uint8_t)(c[i] << p % 6); } }
            fwrite(tone, (size_t)rows * 1536, 1, stdout);
        }
        fprintf(stderr, "%d MHz: %d pictures, %zu bytes, left over %zu\n", nar ? 20 : 40, given, qn, qn - qo);
    }
    return 0;
}
