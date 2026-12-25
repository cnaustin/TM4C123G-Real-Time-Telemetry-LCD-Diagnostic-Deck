/* ============================================================================
 * tm4c123gh6pm.ld — Bare-Metal GNU Linker Script for TI TM4C123GH6PM
 * Flash: 256 KB (0x00000000 - 0x0003FFFF)
 * SRAM:   32 KB (0x20000000 - 0x20007FFF)
 * ============================================================================ */

ENTRY(Reset_Handler)

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x00000000, LENGTH = 256K
    SRAM  (rwx) : ORIGIN = 0x20000000, LENGTH = 32K
}

/* Top of stack placed at end of 32 KB SRAM (8-byte aligned per ARM AAPCS) */
_estack = ORIGIN(SRAM) + LENGTH(SRAM);

SECTIONS
{
    /* Interrupt vector table and executable code stored in Flash */
    .text :
    {
        . = ALIGN(4);
        KEEP(*(.isr_vector))    /* Cortex-M4 vector table at 0x00000000 */
        *(.text*)               /* Program code */
        *(.rodata*)             /* Read-only constants and string literals */
        . = ALIGN(4);
    } > FLASH

    /* C++ static constructor / destructor tables */
    .init_array :
    {
        . = ALIGN(4);
        __init_array_start = .;
        KEEP(*(SORT(.init_array.*)))
        KEEP(*(.init_array*))
        __init_array_end = .;
        . = ALIGN(4);
    } > FLASH

    /* Load address in Flash for initialized global/static variables */
    _sidata = LOADADDR(.data);

    /* Initialized variables copied from Flash to SRAM at startup */
    .data :
    {
        . = ALIGN(4);
        _sdata = .;             /* Start of .data in SRAM */
        *(.data*)
        . = ALIGN(4);
        _edata = .;             /* End of .data in SRAM */
    } > SRAM AT > FLASH

    /* Zero-initialized variables (.bss) cleared in SRAM at startup */
    .bss :
    {
        . = ALIGN(4);
        _sbss = .;              /* Start of .bss in SRAM */
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;              /* End of .bss in SRAM */
    } > SRAM
}