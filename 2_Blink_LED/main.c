#include <stdint.h>
#include <stdbool.h>

// Create a bit mask by shifting 1 left by x positions
// Example: BIT(3) = 0b1000 = 8
#define BIT(x) (1UL << (x))

// Encode GPIO bank + pin number into one integer. Example: 
// PIN('B', 6)
// ('B' - 'A') = 1
// 1 << 8 = 0x100
// 0x100 | 6 = 0x106
//
// Upper byte  -> GPIO bank
// Lower byte  -> pin number
#define PIN(bank, num) ((((bank) - 'A') << 8) | (num))

// Extract pin number from encoded pin. Example:
// PINNO(0x106) -> 6
//
// 255 = 0xFF
// Keeps lower 8 bits only
#define PINNO(pin) ((pin) & 255)

// Extract GPIO bank number from encoded pin. Example:
// PINBANK(0x106) -> 1
//
// 1 corresponds to GPIOB
#define PINBANK(pin) ((pin) >> 8)

#include <stdint.h>
#include <stdbool.h>

/*
|--------------------------------------------------------------------------
| RCC REGISTER MAP
|--------------------------------------------------------------------------
| This struct represents the RCC peripheral registers.
| Each field corresponds to a 32-bit hardware register.
|
| volatile:
|   Prevents compiler optimization because hardware registers
|   can change outside normal program flow.
|--------------------------------------------------------------------------
*/
struct rcc {
    volatile uint32_t CR;          // Clock control register
    volatile uint32_t PLLCFGR;     // PLL configuration register
    volatile uint32_t CFGR;        // Clock configuration register
    volatile uint32_t CIR;         // Clock interrupt register

    volatile uint32_t AHB1RSTR;    // AHB1 peripheral reset register
    volatile uint32_t AHB2RSTR;
    volatile uint32_t AHB3RSTR;
    volatile uint32_t RESERVED0;

    volatile uint32_t APB1RSTR;
    volatile uint32_t APB2RSTR;

    volatile uint32_t RESERVED1[2];

    volatile uint32_t AHB1ENR;     // AHB1 peripheral clock enable register
    volatile uint32_t AHB2ENR;
    volatile uint32_t AHB3ENR;
    volatile uint32_t RESERVED2;

    volatile uint32_t APB1ENR;
    volatile uint32_t APB2ENR;

    volatile uint32_t RESERVED3[2];

    volatile uint32_t AHB1LPENR;
    volatile uint32_t AHB2LPENR;
    volatile uint32_t AHB3LPENR;
    volatile uint32_t RESERVED4;

    volatile uint32_t APB1LPENR;
    volatile uint32_t APB2LPENR;

    volatile uint32_t RESERVED5[2];

    volatile uint32_t BDCR;
    volatile uint32_t CSR;

    volatile uint32_t RESERVED6[2];

    volatile uint32_t SSCGR;
    volatile uint32_t PLLI2SCFGR;
};

/*
|--------------------------------------------------------------------------
| RCC BASE ADDRESS
|--------------------------------------------------------------------------
| RCC peripheral base address in STM32F4 memory map.
|--------------------------------------------------------------------------
*/
#define RCC ((struct rcc*)0x40023800)

/*
|--------------------------------------------------------------------------
| GPIO REGISTER MAP
|--------------------------------------------------------------------------
| Represents one GPIO port (GPIOA, GPIOB, ...)
|--------------------------------------------------------------------------
*/
struct gpio {
    volatile uint32_t MODER;     // Pin mode register
    volatile uint32_t OTYPER;    // Output type
    volatile uint32_t OSPEEDR;   // Output speed
    volatile uint32_t PUPDR;     // Pull-up/pull-down
    volatile uint32_t IDR;       // Input data
    volatile uint32_t ODR;       // Output data
    volatile uint32_t BSRR;      // Bit set/reset register
    volatile uint32_t LCKR;      // Configuration lock
    volatile uint32_t AFR[2];    // Alternate function registers
};

/*
|--------------------------------------------------------------------------
| GPIO BASE ADDRESS CALCULATION
|--------------------------------------------------------------------------
| GPIOA = 0x40020000
| GPIOB = 0x40020400
| GPIOC = 0x40020800
| etc.
|--------------------------------------------------------------------------
*/
#define GPIO(bank) ((struct gpio*)(0x40020000 + 0x400 * (bank)))

/*
|--------------------------------------------------------------------------
| GPIO MODES
|--------------------------------------------------------------------------
| Each pin uses 2 bits in MODER register.
|
| 00 = Input
| 01 = Output
| 10 = Alternate Function
| 11 = Analog
|--------------------------------------------------------------------------
*/
enum {
    GPIO_MODE_INPUT,
    GPIO_MODE_OUTPUT,
    GPIO_MODE_AF,
    GPIO_MODE_ANALOG
};

/*
|--------------------------------------------------------------------------
| Configure GPIO pin mode
|--------------------------------------------------------------------------
*/
static inline void gpio_set_mode(uint16_t pin, uint8_t mode) {
    struct gpio* gpio = GPIO(PINBANK(pin));  // Get GPIO port
    int n = PINNO(pin);                      // Extract pin number

    // Clear old mode bits
    gpio->MODER &= ~(3U << (n * 2));

    // Set new mode
    gpio->MODER |= (mode & 3) << (n * 2);
}

/*
|--------------------------------------------------------------------------
| Write GPIO output
|--------------------------------------------------------------------------
| Uses BSRR register:
|
| Lower 16 bits  -> SET pins
| Upper 16 bits  -> RESET pins
|--------------------------------------------------------------------------
*/
static inline void gpio_write(uint16_t pin, bool val) {
    struct gpio* gpio = GPIO(PINBANK(pin));

    gpio->BSRR = (1U << PINNO(pin)) << (val ? 0 : 16);
}

/*
|--------------------------------------------------------------------------
| Simple delay loop
|--------------------------------------------------------------------------
| Crude software delay.
|--------------------------------------------------------------------------
*/
static inline void spin(volatile uint32_t count) {
    while (count--)
        (void)0;
}

/*
|--------------------------------------------------------------------------
| MAIN PROGRAM
|--------------------------------------------------------------------------
*/
int main(void)
{
    uint16_t led = PIN('B', 0);      // GPIOE pin 1

    // Enable GPIOE peripheral clock
    RCC->AHB4ENR |= BIT(PINBANK(led));

    // Configure pin as output
    gpio_set_mode(led, GPIO_MODE_OUTPUT);

    while (1) {
        gpio_write(led, true);   // LED ON
        spin(999999);

        gpio_write(led, false);  // LED OFF
        spin(999999);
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