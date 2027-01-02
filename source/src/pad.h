/* What the pretend controllers' sticks and buttons do right now: one file in memory, /dev/g3/pad/state. g3pad writes it, the pretend Bluetooth controllers and DJI's pretend one read it. SPDX: MIT */
#include <stdint.h>
#define PAD_DIR "/dev/g3/pad"
enum { LX, LY, RX, RY, LT, RT, AX };                       /* sticks 0..65535 (up = 0, as gamepads have it), triggers 0..65535 */
enum { B_A, B_B, B_X, B_Y, B_LB, B_RB, B_VIEW, B_MENU, B_LS, B_RS, B_GUIDE, B_SHARE, BN };
typedef struct { volatile int32_t ax[AX], dial; volatile uint32_t buttons, hat, moving, forget, away; } pad_t;      /* hat 0 none, 1 up, 2 up-right .. 8; moving: by itself; away: no controller is switched on */
int chip_main(void);
pad_t *pad_open(void);
void pad_say(const char *fmt, ...);                         /* to the emulator's console and dmesg */
