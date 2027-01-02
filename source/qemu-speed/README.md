# A faster QEMU for the emulators (test, not in any zip yet)

QEMU runs the goggles' ARM programs on your computer. Avatar decoders work with 16-bit floating point numbers, eight at a time. Real goggles do that in one instruction. QEMU 11.2.0 does it in software, one number at a time. This patch lets QEMU use your PC's own float instructions for it, and for some 32-bit float work. It also makes QEMU's four pretend processor cores wait less for each other.

**State:** works in our tests on Linux and on one Windows PC. Nobody outside this project has tried it. The emulators don't use it yet.

**Licence:** the patch is GPL-2.0-or-later. QEMU as a whole is GPL-2.0, [text](LICENSE-GPL-2.0.txt). If you give out a built QEMU, its source must come with it.

**Written with an AI (Claude).** QEMU's own project [limits AI-written code](https://www.qemu.org/docs/master/devel/llm-usage.html): a person has to understand it and be able to explain it. So please don't just pass this on to them.

## What it changes: float maths

- Vector add, subtract, multiply, multiply-add, minimum, maximum and conversions on 16-bit floats, and the matching 32-bit ones. Single 32-bit add, subtract, multiply and multiply-add.
- Also since 2 January 2027: 16-bit vector compares, single numbers converted between 16 and 32 bit, and 32-bit multiply and multiply-add by one element. Avatar video gained nothing from these in our test. Other decoders can.
- It uses the PC's result only when that must be the same as QEMU's own. In all other cases (very small numbers, NaN, unusual rounding and so on) QEMU's own code runs.
- x86-64 PCs only. It looks for the instructions it needs (F16C, AVX2, FMA) when it starts. Without them QEMU works as before. On an ARM computer it does nothing.
- At its start QEMU also tests the C library's `fmaf()` and `fma()`. Some Windows libraries round them wrongly.
- Set `QEMU_NO_HOST_FPV=1` to switch the fast part off and compare.

## What it changes: waiting for the lock (new on 2 January 2027)

QEMU has one big lock. With the video running, its four cores took it about 90,000 times a second. Each time it is held for a few microseconds, but a core that has to wait went to sleep, and waking up took far longer.

- A core now tries for a short moment before it goes to sleep. `QEMU_BQL_SPIN=0` switches that off, another number sets how often it tries (100 is normal).
- Reading the goggles' clock (not its timer control registers, those keep the lock), checking an interrupt that is masked anyway, and returning from the kernel when nobody listens for it no longer take the lock.

Avatar video, Linux server with 4 cores, both with the goggles' kernel option `kpti=off`, two runs each of about 45 seconds:

| | Without this part | With it |
|---|---|---|
| nothing else running | 42 and 38 bursts a second | 46 and 51 |
| three more busy programs | 28 and 27 | 29 and 30 |

## On a real Windows PC

One Windows 11 PC (Intel i9-12900KS), **busy with other long tests**: 84 to 90 % before each run. An idle PC may be faster. Avatar video, 2 January 2027 UTC, minutes 2 and 3 of each run, without the compares and conversions above:

| QEMU | Goggles' kernel | Pictures a second |
|---|---|---|
| normal 11.2.0 | as always | 1.7 (one run) |
| patched | as always | 6.1 (one run) |
| patched, without the lock's short tries (`QEMU_BQL_SPIN=0`) | `kpti=off` | 8.2 and 7.7 |
| patched | `kpti=off` | 9.2 and 9.0 |

A second test with the newest patch, same PC, 75 to 80 % busy before each run, second minute of video:

| QEMU | Goggles' kernel | Pictures a second |
|---|---|---|
| normal 11.2.0 | as always | 2.2 (one run) |
| newest patch | `kpti=off` | 12.8 and 14.9 |

The PC had less other work than in the first test, so compare only within one table. No crash in 13 runs. Our Windows build writes "GLib: WaitForMultipleObjectsEx failed: The handle is invalid". In the four runs where we noted the time, it came only while QEMU was switching off. We don't know the cause yet.

Timer stress in the pretend Goggles 3, two runs of 12 seconds each on the Linux server: eight threads that wake up every 1 to 4 ms, alone and beside four busy threads. No sleep ended too early and the clock never ran backwards.

| | Normal QEMU 11.2.0 | Patched |
|---|---|---|
| alone: average and longest delay | 0.65 and 8.5 ms | 0.45 and 5.7 ms |
| beside busy threads | 1.9 and 14.2 ms | 0.5 and 14.5 ms |
| wake-ups a second beside busy threads | 1984 | 3229 |

How often a core tries before it sleeps, same video, `kpti=off`, about 40 seconds for each number:

| `QEMU_BQL_SPIN` | Nothing else running | Three more busy programs |
|---|---|---|
| 0 | 39 and 49 bursts a second | 29 |
| 32 | 51 | 31 |
| 100 (normal) | 59 | 33 |

More bursts also arrived late with it on the busy server: 74, 147 and 141 in 40 seconds.

## Build it (Linux)

```
git clone --depth 1 --branch v11.2.0 https://gitlab.com/qemu-project/qemu.git
cd qemu
git apply /path/to/qemu-11.2.0-host-float-and-lock.patch
mkdir b && cd b
../configure --target-list=aarch64-softmmu,aarch64-linux-user --enable-sdl --disable-docs --disable-werror --disable-rust
ninja
```

Then start the emulator with it: `QEMU=/path/to/qemu/b/qemu-system-aarch64 sh start.sh`. Your installed QEMU stays as it is.

For Windows we built it on Linux with mingw-w64. We don't give out a built one yet.

## Check that it still calculates the same

```
python3 make-float-test.py > float-test.c
aarch64-linux-gnu-gcc -O2 -static -march=armv8.2-a+fp16 float-test.c -o float-test
b/qemu-aarch64 ./float-test 300 7 | tail -1
```

It must say `ALL 52b75c4d2f012bab`, the same as a QEMU without the patch. The test runs 150 forms of the changed instructions with many awkward numbers.
