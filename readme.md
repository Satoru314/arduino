AruduinoUnoR4WIFI買ったけどAruduinoCLIとIDEが実装を隠しててきしょいので一旦なしで遊ぶ

## C（c/ で実行）

### XIAO RP2040

ビルド：

```sh
clang --target=thumbv6m-none-eabi -ffreestanding -c main.c -o xiao-rp2040/target/main.o
clang --target=thumbv6m-none-eabi -ffreestanding -c xiao-rp2040/board.c -o xiao-rp2040/target/board.o
ld.lld -T xiao-rp2040/link.ld -e Reset_Handler xiao-rp2040/target/main.o xiao-rp2040/target/board.o -o xiao-rp2040/target/main.elf
llvm-objcopy -O binary xiao-rp2040/target/main.elf xiao-rp2040/target/main.bin
```

書き込み（B ボタンを押しながら USB を挿して、書き込み待ちにしてから）：

```sh
picotool load -x xiao-rp2040/target/main.bin
```

### UNO R4 WiFi

ビルド：

```sh
clang --target=thumbv7em-none-eabi -ffreestanding -c main.c -o r4-wifi/target/main.o
clang --target=thumbv7em-none-eabi -ffreestanding -c r4-wifi/board.c -o r4-wifi/target/board.o
ld.lld -T r4-wifi/link.ld -e Reset_Handler r4-wifi/target/main.o r4-wifi/target/board.o -o r4-wifi/target/main.elf
llvm-objcopy -O binary r4-wifi/target/main.elf r4-wifi/target/main.bin
```

書き込み：

```sh
stty -f /dev/cu.usbmodemE072A1E30F382 1200
bossac -p cu.usbmodemE072A1E30F382 -U -e -w -R r4-wifi/target/main.bin
```

オブジェクトファイルまではCファイルごとにコンパイルし、その後リンカスクリプトで合体、elfファイルに仕上げる。

セットアップスクリプトと入出力関数をmain.c外に切り出し、契約をboard.hに記載している。
