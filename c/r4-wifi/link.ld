/* UNO R4 WiFi（RA4M1）用リンカスクリプト */

/* ① メモリの地図 */
MEMORY
{
  FLASH (rx)  : ORIGIN = 0x00004000, LENGTH = 256K - 16K   /* ブートローダーの後ろ */
  RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 32K
}

/* ② 何をどこに置くか */
SECTIONS
{
  .text :
  {
    KEEP(*(.vectors))   /* ベクタテーブルを一番先頭に */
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

  _stack_top = ORIGIN(RAM) + LENGTH(RAM);   /* = 0x20008000 */
}
