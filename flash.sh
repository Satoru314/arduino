#!/bin/sh
# main.s をビルドして UNO R4 WiFi に書き込む
set -e   # どこかで失敗したらそこで止める

PORT=cu.usbmodemE072A1E30F382

# ビルド
clang --target=thumbv7em-none-eabi -c main.s -o main.o
ld.lld -e reset main.o -o main.elf
llvm-objcopy -O binary main.elf main.bin

# 書き込み
stty -f /dev/$PORT 1200
bossac -p $PORT -U -e -w -R main.bin
