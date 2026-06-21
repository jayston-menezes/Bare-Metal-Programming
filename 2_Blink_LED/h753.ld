/*===========================================================================
 *
 *  STM32H7 Linker Script
 *  Target  : STM32H743 / STM32H753 class MCU
 *  Core    : ARM Cortex-M7
 *
 *===========================================================================*/

/*---------------------------------------------------------------------------
 * Entry point
 *---------------------------------------------------------------------------*
 *
 * _reset is the symbol defined in the startup file.
 * After reset, CPU execution starts from this address.
 *
 * Usually this points to Reset_Handler.
 *
 *---------------------------------------------------------------------------*/
ENTRY(_reset)

/*---------------------------------------------------------------------------
 * Memory regions
 *---------------------------------------------------------------------------*
 *
 * STM32H7 contains multiple RAM domains:
 *
 * FLASH      -> Internal program flash memory
 * DTCMRAM    -> Fast tightly-coupled RAM (best for stack/data)
 * RAM_D1     -> AXI SRAM (large general-purpose RAM)
 * RAM_D2     -> SRAM1/SRAM2/SRAM3
 * RAM_D3     -> Backup/low-power SRAM
 *
 *---------------------------------------------------------------------------*/
MEMORY
{
    /*-----------------------------------------------------------------------
     * Internal Flash Memory
     *
     * Used for:
     * - vector table
     * - program code (.text)
     * - constants (.rodata)
     * - initialized variable images
     *-----------------------------------------------------------------------*/
    FLASH (rx) :
        ORIGIN = 0x08000000,
        LENGTH = 2048K

    /*-----------------------------------------------------------------------
     * DTCM RAM (Data Tightly Coupled Memory)
     *
     * Very fast RAM directly connected to Cortex-M7 core.
     * Ideal for:
     * - stack
     * - frequently accessed variables
     * - RT critical data
     *
     * NOT DMA accessible on STM32H7.
     *-----------------------------------------------------------------------*/
    DTCMRAM (rwx) :
        ORIGIN = 0x20000000,
        LENGTH = 128K

    /*-----------------------------------------------------------------------
     * AXI SRAM (Domain D1)
     *
     * Large general-purpose RAM.
     * DMA accessible.
     * Good for:
     * - framebuffers
     * - DMA buffers
     * - large arrays
     *-----------------------------------------------------------------------*/
    RAM_D1 (rwx) :
        ORIGIN = 0x24000000,
        LENGTH = 512K

    /*-----------------------------------------------------------------------
     * SRAM1 + SRAM2 + SRAM3 (Domain D2)
     *
     * Shared peripheral/DMA accessible SRAM.
     *-----------------------------------------------------------------------*/
    RAM_D2 (rwx) :
        ORIGIN = 0x30000000,
        LENGTH = 288K

    /*-----------------------------------------------------------------------
     * SRAM4 (Domain D3)
     *
     * Low-power SRAM domain.
     *-----------------------------------------------------------------------*/
    RAM_D3 (rwx) :
        ORIGIN = 0x38000000,
        LENGTH = 64K
}

/*---------------------------------------------------------------------------
 * Initial Stack Pointer
 *---------------------------------------------------------------------------*
 *
 * Cortex-M loads initial SP value from first vector table entry.
 *
 * Stack grows downward from end of DTCMRAM.
 *
 *---------------------------------------------------------------------------*/
_estack = ORIGIN(DTCMRAM) + LENGTH(DTCMRAM);

/*---------------------------------------------------------------------------
 * Sections
 *---------------------------------------------------------------------------*/
SECTIONS
{

    /*-----------------------------------------------------------------------
     * Interrupt Vector Table
     *-----------------------------------------------------------------------*
     *
     * KEEP() prevents linker garbage collection.
     * KEEP() tells the linker: Do NOT remove this section even if it looks unused.
     * Some sections are used directly by hardware or startup mechanisms, not by normal C code references.So the linker may think: "Nothing calls this -> remove it"
     * even though the hardware needs it.
     * Must be placed at beginning of FLASH.
     *
     *---------------------------------------------------------------------------*/
    .vectors :
    {
        . = ALIGN(4);

        KEEP(*(.vectors))
        KEEP(*(.isr_vector))

        . = ALIGN(4);
    } > FLASH



    /*-----------------------------------------------------------------------
     * Program Code Section
     *---------------------------------------------------------------------------*
     *
     * Contains:
     * - executable instructions/code 
     * - functions
     *---------------------------------------------------------------------------*/
    .text : /* Start definition of .text output section. */
    {
        . = ALIGN(4); /*Align current memory address to a 4-byte boundary. Move current address to the next multiple of 4. */
                      /*STM32H7’s Cortex-M7 CPU is a 32-bit processor. A 32-bit word = 4 bytes. ARM Cortex-M accesses instructions efficiently when aligned.*/

        /*Compiler generates many of these.*/
        *(.text)        /*Include all .text sections from object files. Contains normal compiled functions.*/
        *(.text*)       /*Include all subsections like: .text.main, .text.GPIO_Init, .text.delay. The linker then collects and combines them into the final .text section in Flash.*/
        *(.glue_7)      /*ARM/Thumb interworking helper code. Mostly legacy support from GCC/ARM toolchain.*/
        *(.glue_7t)

        KEEP(*(.init))  /*Keep startup initialization code. Prevents linker from removing it.*/
        KEEP(*(.fini))  /*Keep finalization/cleanup code. Mostly relevant for C++ destructors/libc cleanup.*/

        . = ALIGN(4);   /*Ensure section ends on 4-byte boundary. Helps proper placement of next section.*/
    } > FLASH           /*Place entire .text section into Flash memory. Because code must persist after power-off.*/



    /*-----------------------------------------------------------------------
     * Read-Only Data
     *---------------------------------------------------------------------------*
     * The compiler automatically places read-only constants into .rodata.
     * Then the linker places .rodata into Flash memory.
     * Contains:
     * - const variables
     * - string literals
     * - lookup tables
     *---------------------------------------------------------------------------*/
    .rodata :
    {
        . = ALIGN(4);

        *(.rodata)
        *(.rodata*)

        . = ALIGN(4);
    } > FLASH



    /*-----------------------------------------------------------------------
     * ARM Exception Tables
     * ARM Exception Tables mainly support: exception unwinding, stack tracing, C++ exceptions, debugging.
     * Sections: .ARM.extab, .ARM.exidx, store metadata about functions and stack frames.
     * Used by: C++ throw/catch, backtraces, fault analysis, some libc routines
     *---------------------------------------------------------------------------*/
    .ARM.extab :
    {
        *(.ARM.extab*)
    } > FLASH

    .ARM.exidx :
    {
        *(.ARM.exidx*)
    } > FLASH



    /*-----------------------------------------------------------------------
     * Initialized Data Section
     *---------------------------------------------------------------------------*
     *
     * Variables with initial values:
     *
     *      int x = 5;
     *
     * Stored in FLASH initially.
     * Copied to RAM during startup.
     *
     * AT > FLASH:
     *   tells linker to store initialization image in FLASH.
     *
     * > DTCMRAM:
     *   runtime location after startup copy.
     *
     *---------------------------------------------------------------------------*/
    .data :
    {
        . = ALIGN(4);

        _sdata = .;             /*start of .data in RAM*/

        *(.data)
        *(.data*)
        *(.RamFunc)

        . = ALIGN(4);

        _edata = .;             /*end of .data in RAM*/
    } > DTCMRAM AT > FLASH


    /*-----------------------------------------------------------------------
     * Load address of .data in FLASH
     *---------------------------------------------------------------------------*
     *
     * Startup code uses this symbol to copy initialized data
     * from FLASH to RAM.
     *
     *---------------------------------------------------------------------------*/
    _sidata = LOADADDR(.data);  /*.data initial values in FLASH*/



    /*-----------------------------------------------------------------------
     * Uninitialized Data Section
     *---------------------------------------------------------------------------*
     *
     * Variables without explicit initialization:
     *
     *      int counter;
     *
     * Startup code clears this section to zero.
     *
     *---------------------------------------------------------------------------*/
    .bss :
    {
        . = ALIGN(4);

        _sbss = .;              /*start of .bss*/

        *(.bss)
        *(.bss*)
        *(COMMON)

        . = ALIGN(4);

        _ebss = .;              /*end of .bss*/
    } > DTCMRAM 



    /*-----------------------------------------------------------------------
     * Heap Section
     *---------------------------------------------------------------------------*
     *
     * Optional heap region for malloc/new.
     *
     *---------------------------------------------------------------------------*/
    ._user_heap_stack :
    {
        . = ALIGN(8);

        PROVIDE(end = .);
        PROVIDE(_end = .);

        . = . + 0x4000;     /* 16 KB heap */

        . = ALIGN(8);
    } > DTCMRAM



    /*-----------------------------------------------------------------------
     * DMA Buffers Section
     *---------------------------------------------------------------------------*
     *
     * Example dedicated section for DMA-accessible buffers.
     *
     * Important:
     * DTCM is NOT DMA accessible.
     *
     * Use this section for:
     * - Ethernet DMA
     * - ADC DMA
     * - SPI DMA
     * - SDMMC DMA
     *
     *---------------------------------------------------------------------------*/
    .dma_buffer (NOLOAD) :
    {
        . = ALIGN(32);

        *(.dma_buffer)

        . = ALIGN(32);
    } > RAM_D1



    /*-----------------------------------------------------------------------
     * Discard unwanted standard library sections
     *---------------------------------------------------------------------------*/
    /DISCARD/ :
    {
        *(.note*)
        *(.comment*)
    }
}