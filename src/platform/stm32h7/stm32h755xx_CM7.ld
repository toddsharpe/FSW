/*
** Copyright (c) 2019 STMicroelectronics.
** All rights reserved.
**
** This software is licensed under terms that can be found in the LICENSE file
** in the root directory of this software component.
** If no LICENSE file comes with this software, it is provided AS-IS.
*/

ENTRY(Reset_Handler)

_estack = 0x20020000;
_Min_Heap_Size = 0x200;
_Min_Stack_Size = 0x400;

MEMORY
{
IMAGE (rx)      : ORIGIN = IMAGE_ORIGIN, LENGTH = IMAGE_LENGTH
RAM (xrw)      : ORIGIN = 0x20000000, LENGTH = 128K
ITCMRAM (xrw)      : ORIGIN = 0x00000000, LENGTH = 64K
SRAM2 (xrw)      : ORIGIN = 0x30020000, LENGTH = 128K
SRAM3 (xrw)      : ORIGIN = 0x30040000, LENGTH = 32K
SRAM4 (xrw)      : ORIGIN = 0x38000000, LENGTH = 64K
BKPSRAM (xrw)      : ORIGIN = 0x38800000, LENGTH = 4K
}

SECTIONS
{
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))
    . = ALIGN(4);
  } >IMAGE

  .text :
  {
    . = ALIGN(4);
    *(.text)
    *(.text*)
    *(.glue_7)
    *(.glue_7t)
    *(.eh_frame)

    KEEP (*(.init))
    KEEP (*(.fini))

    . = ALIGN(4);
    _etext = .;
  } >IMAGE

  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)
    *(.rodata*)
    . = ALIGN(4);
  } >IMAGE

  .ARM.extab (READONLY) :
  {
    . = ALIGN(4);
    *(.ARM.extab* .gnu.linkonce.armextab.*)
    . = ALIGN(4);
  } >IMAGE
  .ARM (READONLY) :
  {
    . = ALIGN(4);
    __exidx_start = .;
    *(.ARM.exidx*)
    __exidx_end = .;
    . = ALIGN(4);
  } >IMAGE

  .preinit_array (READONLY) :
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN (__preinit_array_start = .);
    KEEP (*(.preinit_array*))
    PROVIDE_HIDDEN (__preinit_array_end = .);
    . = ALIGN(4);
  } >IMAGE
  .init_array (READONLY) :
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN (__init_array_start = .);
    KEEP (*(SORT(.init_array.*)))
    KEEP (*(.init_array*))
    PROVIDE_HIDDEN (__init_array_end = .);
    . = ALIGN(4);
  } >IMAGE
  .fini_array (READONLY) :
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN (__fini_array_start = .);
    KEEP (*(SORT(.fini_array.*)))
    KEEP (*(.fini_array*))
    PROVIDE_HIDDEN (__fini_array_end = .);
    . = ALIGN(4);
  } >IMAGE

  _sidata = LOADADDR(.data);

  .data : 
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data*)

    . = ALIGN(4);
    _edata = .;
  } >RAM AT> IMAGE

  . = ALIGN(4);
  .bss :
  {
    _sbss = .;
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)

    . = ALIGN(4);
    _ebss = .;
    __bss_end__ = _ebss;
  } >RAM

  .ipc (NOLOAD) :
  {
    KEEP(*(.ipc))
  } >SRAM4
  ASSERT(ADDR(.ipc) == ORIGIN(SRAM4), "the IPC region leads SRAM4 on both cores")

  .nvstore (NOLOAD) :
  {
    KEEP(*(.nvstore))
    KEEP(*(.bootlog))
  } >SRAM2
  ASSERT(ADDR(.nvstore) == ORIGIN(SRAM2) && SIZEOF(.nvstore) == 24 + 2056, "the store and the boot log lead SRAM2 in every program of the boot chain")

  .rtt (NOLOAD) :
  {
    KEEP(*(.rtt))
  } >SRAM2
  ASSERT(SIZEOF(.rtt) == 0 || ADDR(.rtt) == ADDR(.nvstore) + SIZEOF(.nvstore), "RTT's ring is at one address in every program of the boot chain")

  .sram2 (NOLOAD) :
  {
    . = ALIGN(32);
    _ssram2 = .;
    *(.sram2)
    *(.sram2*)
    . = ALIGN(32);
    _esram2 = .;
  } >SRAM2

  .sram4 (NOLOAD) :
  {
    . = ALIGN(32);
    _ssram4 = .;
    *(.sram4)
    *(.sram4*)
    . = ALIGN(32);
    _esram4 = .;
  } >SRAM4

  .bkpsram (NOLOAD) :
  {
    . = ALIGN(32);
    _sbkpsram = .;
    *(.bkpsram)
    *(.bkpsram*)
    . = ALIGN(32);
    _ebkpsram = .;
  } >BKPSRAM

  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE ( end = . );
    PROVIDE ( _end = . );
    . = . + _Min_Heap_Size;
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
  } >RAM

  /DISCARD/ :
  {
    libc.a ( * )
    libm.a ( * )
    libgcc.a ( * )
  }

  .ARM.attributes 0 : { *(.ARM.attributes) }
}
