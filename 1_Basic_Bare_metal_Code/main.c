#include <stdint.h> 

int main(void)
{
    uint32_t cnt = 0, half;
    // Your application code here
    while (1)
    {
        // Main loop
        cnt += 2;
        half = cnt / 2;
        ++half;
    }
}

// Startup code
// This is the startup/reset handler code that runs immediately after reset, before main()
// naked - Compiler does not generate normal function prologue/epilogue. Needed because stack/runtime may not be fully ready yet.
// noreturn - Tells compiler this function never returns.
__attribute__((naked, noreturn)) void _reset(void) {
    
    // Linker Symbols [extern long _sbss, _ebss, _sdata, _edata, _sidata;] - These addresses come from linker script.
    extern long _sbss, _ebss, _sdata, _edata, _sidata;
    
    // Zero-initialize uninitialized global/static variables. Example: int counter; -> counter = 0;
    for (long* dst = &_sbss; dst < &_ebss; dst++) *dst = 0;
    
    // Copies initialized variables from FLASH to RAM. Example: int x = 5; Initial value 5 is stored in Flash, then copied into RAM.
    for (long *src = &_sidata, *dst = &_sdata; dst < &_edata;) *dst++ = *src++;
    
    // Now runtime environment is ready, so application starts.
    main();
    
    // Prevents accidental return from main(). Embedded firmware typically should never exit.
    for (;;) (void)0; // Infinite loop = should never be reached
}

extern void _estack(void);

// Create the interrupt vector table.
// tab - An array of function pointers: 16 standard and 91 SMT32-specific handlers.
// Place this tab array into .vector section, so linker puts it at start of Flash.
// 0th entry - Stack pointer and 1st entry - Reset Handler 
// We are enforcing/setting to put this tab array inside vector section during compiling and the linker script will put this vector in flash using linking
// Without: __attribute__((section(".vector"))) the compiler would usually place tab into a default section like: .data, .rodata —not into the vector section automatically.
__attribute__((section(".vectors"))) void (*const tab[16 + 91])(void) = { _estack, _reset};