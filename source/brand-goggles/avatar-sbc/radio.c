/* In place of the receiver (rx, or ana in analog mode), for the emulator: starts the screen program and tells it made-up values, as the receiver would.
 * No radio signal is received or decoded here. Each picture that arrives from the PC is passed on as an empty one: the emulator draws the real one.
 * radio VIEW-PROGRAM        exits when the screen program does. SPDX-License-Identifier: GPL-2.0-only */
#define _GNU_SOURCE
#include "shared.h"
#include "../src/hw.h"
#include <fcntl.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
static uint64_t us(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000 + (uint64_t)t.tv_nsec / 1000; }
static void *map(const char *p, size_t n) { const int f = open(p, O_RDWR | O_CREAT | O_CLOEXEC, 0644); if (f < 0 || ftruncate(f, (off_t)n)) return 0; void *m = mmap(0, n, PROT_READ | PROT_WRITE, MAP_SHARED, f, 0); close(f); return m == MAP_FAILED ? 0 : m; }
static int all(int f, const void *b, size_t n) { const char *p = b; while (n) { const ssize_t k = write(f, p, n); if (k <= 0) return 0; p += k; n -= (size_t)k; } return 1; }
static volatile sig_atomic_t quit; static void term(int x) { quit = 1; }
static Shared *s; static uint16_t cell[60 * 22];
static void text(int row, int col, const char *t) { for (; *t && col < 53; t++, col++) cell[row * 53 + col] = (uint16_t)(unsigned char)*t; }
/* the air unit's own grid is 53 x 20 (shared.h). The signs are those of Betaflight's OSD font */
static void osd(int on, double t) {
    memset(cell, 0, sizeof cell); if (on) { char b[40]; const int sec = (int)t, mv = 1650 - sec % 300; text(1, 20, "EMULATOR TEST"); snprintf(b, sizeof b, "\x90%d.%02dV", mv / 100, mv % 100); text(17, 3, b); snprintf(b, sizeof b, "\x9c%02d:%02d", sec / 60 % 100, sec % 60); text(17, 43, b); text(10, 25, "\x72\x73\x74"); text(18, 24, sec % 20 < 4 ? "ANGL" : "ACRO"); }
    if (s->osd_cols == 53 && !memcmp(s->osd, cell, sizeof cell)) return;
    s->osd_seq = s->osd_seq | 1; __sync_synchronize(); memcpy(s->osd, cell, sizeof cell); s->osd_cols = 53; s->osd_rows = 20; s->osd_frames++; __sync_synchronize(); s->osd_seq++;
}
int main(int c, char **v) {
    hw_t *hw = map(HW_PATH, sizeof *hw); s = map("/dev/shm/avrx", sizeof *s); if (c < 2 || !hw || !s) return 1; signal(SIGPIPE, SIG_IGN); { struct sigaction a; memset(&a, 0, sizeof a); a.sa_handler = term; sigaction(SIGTERM, &a, 0); }
    const uint32_t id = s->vtx_id; memset(s, 0, sizeof *s); s->magic = SHARED_MAGIC; s->vtx_id = id ? id : 0x1900a1b2;       /* made up, as in the makers' own menutest.c */
    const char *e = getenv("ANALOG"); const int ana = e && *e; const char *m = getenv("AVMHZ"); s->ana_mhz = m ? atoi(m) : 5839;
    int p[2]; if (pipe2(p, O_CLOEXEC)) return 1; const pid_t pid = fork(); if (!pid) { signal(SIGPIPE, SIG_DFL); dup2(p[0], 0); execv(v[1], v + 1); _exit(127); } close(p[0]);
    static uint8_t empty[720 * 480 * 3 / 2]; memset(empty, 16, 720 * 480); memset(empty + 720 * 480, 128, sizeof empty - 720 * 480);
    const uint32_t n = ana ? sizeof empty : 2000; uint32_t last = hw->pics; uint64_t sec = us(), bt = 0, bs = 0, pt = 0, rt = 0; const uint64_t t0 = sec; int pw = 0, ps = 0, wb = 0, wr = 0, st;
    for (;; usleep(3000)) {
        if (waitpid(pid, &st, WNOHANG) == pid) { printf("view ended: %s %d\n", WIFSIGNALED(st) ? "signal" : "exit", WIFSIGNALED(st) ? WTERMSIG(st) : WEXITSTATUS(st)); return 0; }
        if (quit) { close(p[1]); for (int i = 0; i < 60 && waitpid(pid, &st, WNOHANG) != pid; i++) { usleep(50000); if (i == 58) kill(pid, SIGKILL); } hw->video = 0; return 0; }          /* the screen program ends by itself when the pipe does, as on the board */
        const uint64_t now = us(); const int away = ana ? s->ana_busy : (s->bind == 1 && s->bind_step < 'e') || now < rt, pic = hw->signal && !away;
        if (hw->pics != last) { last = hw->pics; if (pic) { const uint32_t h[2] = { n, (uint32_t)now }; if (!all(p[1], h, 8) || !all(p[1], empty, n)) continue; } }
        if (!pic) hw->video = 0;
        /* binding: the steps of the real receiver (rx/avatar/bindflow.h), with an air unit whose button is always pressed */
        if (s->want_bind != wb) { wb = s->want_bind; if (s->bind == 1) { s->bind = 3; strcpy(s->bind_note, "cancelled"); } else { s->bind_step = 'a'; s->bind_note[0] = 0; s->bind = 1; bt = bs = now; } }
        if (s->bind == 1 && now - bt > (s->bind_step == 'e' ? 5000000u : 1500000u)) { bt = now; if (!hw->signal && s->bind_step == 'a') { bt = now - 1400000; if (now - bs > 60000000) { s->bind = 3; strcpy(s->bind_note, "no_reply"); } } else if (s->bind_step < 'e') s->bind_step++; else { s->vtx_id = 0x1900a1b2; s->bind = 2; } }
        if (s->want_redial != wr) { wr = s->want_redial; s->redials++; rt = now + 3000000; }
        if ((s->want_vtx_power && s->want_vtx_power != pw) || (s->want_vtx_standby && s->want_vtx_standby != ps)) { pw = s->want_vtx_power; ps = s->want_vtx_standby; s->vtx_set = 1; pt = now; } if (s->vtx_set == 1 && now - pt > 1000000) s->vtx_set = pic ? 2 : 3;
        if (ana) { static uint64_t at; if (s->want_mhz && s->ana_mhz != s->want_mhz) { if (!s->ana_busy) { s->ana_busy = 1; at = now; } else if (now - at > 800000) { s->ana_mhz = s->want_mhz; s->ana_busy = 0; } } }
        { static uint64_t ot; if (now - ot > 250000) { ot = now; osd(!ana && hw->osd && pic, (double)(now - t0) / 1e6); } }
        if (now - sec < 1000000) continue; sec = now; const double w = sin((double)(now - t0) / 7e6);
        s->bursts = pic ? 140 : 0; s->tried = s->synced = pic ? 558 : 0; s->good = pic ? (int)((552 + 5 * w) * (1000 - s->want_loss) / 1000) : 0; s->lost_pics += pic ? s->want_loss / 50 : 0;
        s->rate = s->want_rate ? s->want_rate : 3; s->bits = s->rate < 3 ? 2 : s->rate == 3 ? 4 : 6; s->mbps = pic && !ana ? (s->rate < 3 ? 8.f : s->rate == 3 ? 16.f : 23.f) * (float)s->good / 558 : 0; s->snr = pic ? (float)(21 + 2 * w) : 0; s->level = pic ? 27 : 2; s->quiet = 2.5f; s->kurt = 2.2f; s->evm = -12.9f; s->cfo = 53300; s->ms_block = 3; s->gain = s->want_gain ? s->want_gain : 10; s->ana_burst = ana && pic ? .3f : 0;
        if (pic && !ana) { s->tel_n++; s->vtx_v = (float)hw->battery / 1000; s->vtx_t = 52; s->vtx_snr = 21; for (int i = 0; i < 4; i++) s->vtx_agc[i] = 61; }
        s->rec = 0; s->play = 0; if (s->want_rec) { s->want_rec = 0; puts("recording is not possible in the emulator"); } fflush(stdout); s->beat++;
    }
}
