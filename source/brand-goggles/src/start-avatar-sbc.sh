#!/bin/sh
# What board/vrx.sh of AVATAR-SBC-VRX does on the real board: starts the receiver and its screen program, again when one ends, and carries out what the menu asks for.
# Here radio (made-up values) stands in for the receiver. Settings stay in the emulator; recordings and reports go to the card.
export PATH=/usr/local/bin:/bin:/sbin:/usr/bin HOME=/root
mkdir -p /root/vrx /mnt/app/vrx /mnt/extsd/recordings /mnt/extsd/reports /dev/dri; # 32 GB, as on a usual card: with less than 1 GB the menu warns. It is memory, so the settings are copied to the disk below
mount -t tmpfs -o size=32g,mode=755 vrx /root/vrx; cp -r /mnt/app/vrx/. /root/vrx/; mkdir -p /root/vrx/rec /root/vrx/reports
mount --bind /mnt/extsd/recordings /root/vrx/rec; mount --bind /mnt/extsd/reports /root/vrx/reports; ulimit -c 0
while :; do
    # your own build of the screen program: put it on the card as view
    p=/mnt/app/bin/view; if [ -f /mnt/extsd/view ]; then cp /mnt/extsd/view /tmp/view; chmod 755 /tmp/view; p=/tmp/view; echo "running the card's view"; fi
    a=; grep -qs '^mode 1$' /root/vrx/conf && a=1
    case $(sed -n 's/^avchan //p' /root/vrx/conf 2>/dev/null) in 0) m=5735;; 1) m=5770;; 2) m=5805;; 4) m=5695;; 5) m=5700;; 6) m=5745;; 7) m=5878;; *) m=5839;; esac
    rm -f /dev/shm/avcmd; : > /dev/dri/card0; ANALOG=$a; [ -n "$a" ] && export ANALOG || unset ANALOG; AVMHZ=$m /mnt/app/bin/radio $p 5 & r=$!
    while kill -0 $r 2>/dev/null; do sleep 0.5; [ ! -f /root/vrx/conf ] || cmp -s /root/vrx/conf /mnt/app/vrx/conf || { cp /root/vrx/conf /mnt/app/vrx/conf.new && sync && mv /mnt/app/vrx/conf.new /mnt/app/vrx/conf && sync; }; [ -f /dev/shm/avcmd ] || continue; c=$(cat /dev/shm/avcmd); rm -f /dev/shm/avcmd; echo "menu: $c"; kill $r
        case $c in off) sleep 1; exec hz off;; esac; done
    wait $r; echo "screen program ended, starting again"; sleep 1
done
