/* The order of the bits on the air: a part of open-avatar's service/ar8030_ldpc.c (github.com/Rockthecasbahh/open-avatar at 234f181), text unchanged.
 * Derived from apoorv1in/fpvDROID native/ar8030/ldpc.cpp (GPL-2.0-or-later).   SPDX-License-Identifier: AGPL-3.0-or-later */
#include <stdint.h>
#include <string.h>
#define AR8030_LDPC_N 2304

/* The interleaver, place on air -> code bit. The places are taken in rows of 48 steps (MCS -1: 24); a step is one bit at
 * MCS 0 and a tone's 2, 4 or 6 bits at the faster rates. Every step goes 27/96 of the block further, and a row starts at
 * row_start(). That gives the third of a code word; the bit in it is this list's. Worked out from recordings: the list has no
 * rule that we know, all the rest is exact for the four rates (test_interleaver). */
static const uint16_t k_in_third[768] = {
    395,  30, 241,  72, 127, 646, 297, 540, 523, 614, 441, 168, 227,  18, 749, 320,  39,  14, 229, 592, 239, 406, 469, 220,
    139, 234, 137, 488, 403, 678, 637, 272, 427, 334, 289,  80, 495, 634,  85, 620, 707, 522, 193, 632,  87, 422, 541, 480,
    375, 558, 209, 180, 639, 438, 449,  44, 283, 102, 381, 404, 439, 586, 473, 136, 599, 574, 329, 328, 511, 198, 153, 572,
    667, 506, 141, 736, 475, 218, 417, 296, 183, 254, 657, 740, 655, 578, 705, 204, 339,  90, 733, 184, 179, 250, 361, 376,
    551, 214, 489, 648, 207, 602, 257,  92, 443, 710, 365, 432, 323, 398, 145, 672, 163, 566, 277, 720, 367, 518, 425, 508,
    167, 742,  45, 688,  83, 158, 213, 352, 363,  82, 681, 148, 111,  42, 697, 668, 471, 138, 653,  36, 615, 670, 641, 336,
    399, 342, 693, 324, 675, 394, 677, 588, 311, 682, 445, 440, 407, 494, 433, 128, 607, 482,  65,  48, 195, 538, 369,  76,
    307,  26, 525, 756,  19, 270, 553,   0, 255, 242, 341, 760, 563, 594, 737, 140, 379, 130, 557, 564, 103, 638, 561, 112,
     95,  58, 741, 316,  43, 310, 373, 544, 507,  22, 429, 536,  35, 382, 457, 436, 287, 426, 169, 364, 459, 754, 761, 340,
    731, 410, 685, 528, 247, 366, 501, 280, 351, 698, 597, 268, 571, 762, 581,   8, 647, 246,  13,   4, 387, 702,   9, 472,
    671, 106, 177, 636, 423,  66, 157,  20, 631, 114, 273, 356,  11, 622, 665, 408, 687, 662, 601, 172, 135,  86, 477, 744,
    119, 434, 105,  24, 499, 302, 485, 144, 415, 454, 465, 348, 359, 618, 589, 344, 295, 554, 101, 548, 259, 462,  89, 456,
    623, 370,  17, 236, 131, 186, 173, 752,  27, 606,  53, 640, 503, 450, 709, 224, 591, 598, 293, 700, 635, 294, 509, 704,
    727, 206, 225, 372, 467,  34, 421, 400, 431, 498,  49, 156, 455, 658, 413, 256,  67, 190,  97, 596, 327, 546, 725, 552,
    347, 706, 325, 460, 759,  98, 669, 288, 107, 350, 537, 160,  15, 282,  69,  64, 743, 418, 713, 524, 275, 514, 269, 696,
    659, 430, 409, 512, 303, 274, 753, 152, 343, 470,  33, 396, 267, 122, 461, 692, 155, 126, 337, 452, 143,  50, 513, 228,
    371, 362,  41, 196,  23, 210, 205, 312, 451,  78, 533, 676, 383, 486, 357, 716, 683, 610, 245, 660, 171, 534, 765, 176,
    315, 526,   5, 712, 223, 338, 645,  12, 679, 626, 745, 576, 215, 650, 493, 388, 519, 510, 649,  52,  31, 642, 161, 476,
    587,  38, 237, 120, 619, 170, 721, 644, 539, 238, 181, 560, 767,   6, 265, 252,  75,  70, 109, 104, 263, 550, 505,  16,
    187, 446, 377, 192, 191,   2, 673, 124, 535, 306, 189, 516,  91, 314, 729, 532, 583, 414, 497, 212, 527, 150, 401, 604,
    411, 354,  93, 260, 723, 750, 565,  56, 211, 194, 309, 200, 751, 162, 121,  60, 699, 502, 333, 728, 331, 734, 585, 504,
    651, 466, 661,  40, 575, 146, 393, 428, 555, 582, 253, 132, 603,  46, 481, 680, 115, 666, 529, 384, 447, 330, 233, 284,
    487, 346, 701,  68,  59, 686, 613, 600, 271, 690, 437, 484, 747, 202, 625, 188, 491, 562, 125, 496, 219, 590,  25, 580,
    175,  10, 545, 100,  99, 134, 113, 444,   7, 570, 621, 612, 531, 766, 281, 248, 479,  74, 345, 724, 663, 326, 549, 732,
    711, 722, 349, 500, 299, 318, 149, 216,  63, 458, 305, 652, 147, 154, 313, 664,  51, 178, 397, 116, 203,  94, 689, 656,
    543, 322, 389, 332, 763, 726,   1, 448, 579,  54, 285, 420, 567, 174, 593,  96, 559, 358,  37,  28, 595, 266, 609, 164,
    695, 674,  57, 392, 355, 654, 757,  84, 463, 278, 405, 412, 435, 694,  77, 208, 755, 390, 569, 616, 243, 222, 577, 568,
    159, 298, 249, 684, 391, 378,  61, 264, 279, 166, 385, 468,   3, 286,  73, 292, 703, 530, 197, 764, 123, 262, 301, 464,
    643, 142, 201, 276, 235, 490, 165, 360,  79, 386, 217, 108, 251, 442, 573, 416, 419, 478, 117, 424, 611, 758, 129, 240,
     47, 402,  21, 380, 715, 226, 717, 628, 231,  62, 517, 584, 691, 714, 633,  32, 719, 374, 185, 748, 739, 738, 605, 232,
    199, 110, 453, 308, 735, 258, 353,  88, 547, 118, 261, 556, 483, 474,  29, 520, 291, 542, 521, 368, 335, 290,  81, 708,
    151, 730, 617, 492,  55, 630, 221, 304,  71, 718, 629, 244, 319, 230, 321, 608, 627, 182, 133, 300, 515, 746, 317, 624,
};

static unsigned row_start(unsigned row, int slow) {
    const unsigned u = 34u + 8u * (row / 8u) - row % 8u;
    return u + (slow ? 24u * (u % 3u + 1u) : u % 3u != 1u ? 48u : 0u);
}

int ar8030_interleaver(int mcs, uint16_t *at) {
    enum { THIRD = 768, ROW = 48 };
    const int words = mcs == -1 ? 1 : mcs == 0 ? 2 : mcs == 3 || mcs == 5 ? 4 : mcs == 6 || mcs == 8 ? 8 : mcs == 10 ? 12 : 0;
    const unsigned held = words > 2 ? (unsigned)words / 2u : 1u; /* bits a step */
    for (unsigned p = 0; p < (unsigned)words * AR8030_LDPC_N; p++) {
        unsigned third, in;
        if (words == 1) { /* two steps share a sixteenth, and every other column is half a row away */
            const unsigned v = (row_start(p / 24u, 1) + 27u * (p % 24u)) % 96u / 2u, col = (p + (p % 2u ? 0u : 24u)) % ROW;
            third = v / 16u;
            in = (2u + 11u * col + 48u - v % 16u) % 16u * ROW + col;
        } else {
            const unsigned step = p / held;
            const unsigned v = (row_start(step / ROW, 0) + 27u * (step % ROW)) % 96u;
            in = held == 1u ? p % THIRD : (p + 384u + 240u * (held - 1u - p % held)) % THIRD;
            /* 6 bits a step: a 96th of the block does not lie in one third alone. The list's rows tell which sixteenth it is. */
            third = held == 6u ? (6u * v + 15u - (2u + 11u * (in % ROW) + 16u - in / ROW) % 16u) / 16u : v / (16u / held);
        }
        at[third * THIRD + k_in_third[in]] = (uint16_t)p;
    }
    return words;
}

/* The same at 10 and 20 MHz, and 40 is as 20: twice and four times the rows. The start is another, and the list is entered five or fifteen
 * rows further on with every step. MCS -1 has the order MCS 0 has at half the width. */
int ar8030_interleaver_wide(int mhz, int mcs, uint32_t *at) {
    enum { THIRD = 768, ROW = 48 };
    if (mhz != 10 && mhz != 20 && mhz != 40) return 0;
    if (mcs == -1) {
        static uint16_t narrow[2 * AR8030_LDPC_N];
        if (mhz >= 20) return ar8030_interleaver_wide(10, 0, at);
        const int words = ar8030_interleaver(0, narrow);
        for (int i = 0; i < words * AR8030_LDPC_N; i++) at[i] = narrow[i];
        return words;
    }
    const unsigned more = mhz >= 20 ? 2u : 1u, far = more == 2u ? 15u : 5u;
    const unsigned held = mcs == 0 ? 1u : mcs == 3 || mcs == 5 ? 2u : mcs == 6 || mcs == 8 ? 4u : mcs == 10 ? 6u : 0u, words = 4u * more * held;
    static uint8_t next[THIRD][97];
    memset(next, 0, sizeof next);
    /* A step's third goes by its rank among all with the same place in one. At 6 bits a step two may be alike: then the later one is first */
    for (int count = held == 6u; count >= 0; count--) {
        for (unsigned p = 0; p < words * AR8030_LDPC_N; p++) {
            const unsigned row = p / held / ROW, k = p / held % ROW;
            const unsigned v = (34u + 8u * (row / (16u * more)) - row % (16u * more) / (2u * more) + 48u * (row % 2u) + 27u * k) % 96u;
            const unsigned in = (p + 384u + 240u * (held - 1u - p % held) + far * ROW * held * (k + 1u)) % THIRD;
            if (count) next[in][v]++;
            else at[(held == 6u ? --next[in][v] : v * more * held / 8u) * THIRD + k_in_third[in]] = p;
        }
        for (unsigned in = 0; count && in < THIRD; in++) for (unsigned v = 1; v < 96u; v++) next[in][v] = (uint8_t)(next[in][v] + next[in][v - 1u]);
    }
    return (int)words;
}
