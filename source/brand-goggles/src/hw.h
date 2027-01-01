/* What the pretend goggles share between the pretend chips (shim.c, inside the goggles' program) and the outside (hz.c): the file /dev/shm/hw. SPDX: MIT */
#include <stdint.h>
#define HW_PATH "/dev/shm/hw"
#define FB_PATH "/dev/shm/fb0"
#define FB_LEN (1920 * 1200 * 4 * 2)
typedef struct {
    volatile uint32_t magic, pushes, shown, w, h;          /* the screen memory: pictures given, drawn; its size, as set with dispw */
    volatile uint32_t signal;                              /* a picture is on the air */
    volatile uint32_t channel;                             /* the pretend transmitter's channel, as the radio chip's number for it */
    volatile uint32_t moving;                              /* the head moves */
    volatile uint32_t alpha;                               /* 1: the screen memory has see-through dots of its own (Ascent); 2: the same, with the colours multiplied already (AVATAR-SBC-VRX); 0: one colour is see-through over video (HDZero) */
    volatile uint32_t video;                               /* Ascent: the program shows video */
    volatile uint32_t osd, vtx, battery, beep, lq;         /* pretend flight controller data on or off; channel R1.. as typed; millivolts; beeping; link 0-100 */
    volatile uint32_t pics;                                /* AVATAR-SBC-VRX: pictures that came from the PC; where the program puts the picture (x, y, width, height on 1920 x 1080), and which part of 1280 x 720 it shows (x, width) */
    volatile uint32_t at[6];
    volatile uint32_t pad[10];
    volatile uint32_t spi[8][4096];                        /* the radio chips' registers */
    volatile uint8_t i2c[4][128][256];                     /* the registers of all other chips: bus, address, register */
} hw_t;
