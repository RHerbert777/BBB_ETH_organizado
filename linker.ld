ENTRY(_start)
MEMORY { ram (rwx) : ORIGIN = 0x80000000, LENGTH = 128M }
SECTIONS {
    .text : {
        KEEP(*(.text.boot))
        . = ALIGN(32);
        KEEP(*(.vectors))
        *(.text*)
        *(.rodata*)
    } > ram
    .data : ALIGN(4) { *(.data*) } > ram
    .bss (NOLOAD) : ALIGN(8) {
        __bss_start__ = .;
        *(.bss*) *(COMMON)
        . = ALIGN(8);
        __bss_end__ = .;
    } > ram
    .stacks (NOLOAD) : ALIGN(8) {
        . += 4096; __svc_stack_top = .;
        . += 16384; __irq_stack_top = .;
        . += 8192; __abt_stack_top = .;
        . += 8192; __und_stack_top = .;
        . += 65536; __sys_stack_top = .;
    } > ram
    /DISCARD/ : { *(.comment*) *(.note*) *(.ARM.exidx*) *(.ARM.extab*) }
    ASSERT(__sys_stack_top < ORIGIN(ram) + LENGTH(ram), "RAM overflow")
}
