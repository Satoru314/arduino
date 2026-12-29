/* Seeed XIAO RP2040 用リンカスクリプト */

/* ① メモリの地図 */
MEMORY
{
  FLASH (rx)  : ORIGIN = 0x10000000, LENGTH = 2048K   /* 外付けフラッシュ 2MB */
  RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 256K
}

/* ② 何をどこに置くか */
SECTIONS
{
  .boot2 :
  {
    KEEP(*(.boot2))     /* 起動係（256バイト。チェックサム込み） */
  } > FLASH

  .text :
  {
    KEEP(*(.vectors))   /* ベクタテーブル（0x10000100 に来る） */
    *(.text*)           /* 命令 */
    *(.rodata*)         /* 定数、文字列リテラル */
  } > FLASH

  .data :
  {
    _data_start = .;
    *(.data*)           /* 初期値ありの変数 */
    _data_end = .;
  } > RAM AT > FLASH    /* 使うのはRAM、初期値はFLASHにしまっておく */
  _data_load = LOADADDR(.data);

  .bss :
  {
    _bss_start = .;
    *(.bss*)            /* 初期値0の変数 */
    *(COMMON)
    _bss_end = .;
  } > RAM

  /DISCARD/ :
  {
    *(.ARM.exidx*)      /* エラー時に関数呼び出しをさかのぼる表。使わないので捨てる */
  }

  _stack_top = ORIGIN(RAM) + LENGTH(RAM);   /* = 0x20040000 */
}
