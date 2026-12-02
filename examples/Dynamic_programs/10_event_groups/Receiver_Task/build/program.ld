ENTRY(program_entry)

SECTIONS
{


    .text : ALIGN(4)
    {
        KEEP(*(.text.program_entry))
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    }

    .data : ALIGN(4)
    {
        *(.data*)
        . = ALIGN(4);
    }

    .bss : ALIGN(4)
    {
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
    }
    
    .got : ALIGN(4)
    {
        *(.got)
        *(.got.plt)
        . = ALIGN(4);
    }
}
