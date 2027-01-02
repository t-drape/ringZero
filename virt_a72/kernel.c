// A kernel written in C

#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

#define MAXARGS 20
#define NUMBERS_ASCII_BASELINE 48
#define HEX_ASCII_BASELINE 97

#define MAX_ADDRESS_DIGITS 16
#define MAX_INTEGER_DIGITS 10
#define MAX_HEX_DIGITS 8

struct fdt_header {
    uint32_t magic;
    uint32_t totalsize;
    uint32_t off_dt_struct;
    uint32_t off_dt_strings;
    uint32_t off_mem_rsvmap;
    uint32_t version;
    uint32_t last_cmp_version;
    uint32_t boot_cpuid_phys;
    uint32_t size_dt_strings;
    uint32_t size_dt_struct;
};

static uint32_t MMIO_BASE;

// The MMIO area base address depends on board type (using Pi 4)
// Change to actual function if using more than 1 board
static inline void mmio_init() {
    MMIO_BASE = 0X09000000;
}
// Memory-Mapped I/O output
static inline void mmio_write(uint32_t reg, uint32_t data) {
    // A volatile uint32_t pointer can change any time
    // This writes the data to the memory at base + reg (base + offset)
    *(volatile uint32_t*)(MMIO_BASE + reg) = data;
}

// Memory-Mapped I/O input
static inline uint32_t mmio_read(uint32_t reg) {
    // When taking input, we will read the data that is currently at the register
    return *(volatile uint32_t*)(MMIO_BASE + reg);
}

// Loop <delay> times in a way that the compiler won't optimize away
static inline void delay(int32_t count) {
    asm volatile("__delay_%=: subs %[count], %[count], #1; bne __delay_%=\n"
                : "=r"(count): [count]"0"(count) : "cc");
}

enum {
    // The base address for UART
    UART0_BASE = (0x0), // Physical Address for raspi4: 0xFE201000

    // Offsets for reach registers for UART
    UART0_DR = (UART0_BASE + 0x00),
    UART0_RSRECR = (UART0_BASE + 0x04),
    UART0_FR = (UART0_BASE + 0x18),
    UART0_ILPR = (UART0_BASE + 0x20),
    UART0_IBRD = (UART0_BASE + 0x24),
    UART0_FBRD = (UART0_BASE + 0x28),
    UART0_LCRH = (UART0_BASE + 0x2C),
    UART0_CR = (UART0_BASE + 0x30),
    UART0_IFLS = (UART0_BASE + 0x34),
    UART0_IMSC = (UART0_BASE + 0x38),
    UART0_RIS = (UART0_BASE + 0x3C),
    UART0_MIS = (UART0_BASE + 0x40),
    UART0_ICR = (UART0_BASE + 0x44),
    UART0_DMACR = (UART0_BASE + 0x48),
    UART0_ITCR = (UART0_BASE + 0x80),
    UART0_ITIP = (UART0_BASE + 0x84),
    UART0_ITOP = (UART0_BASE + 0x88),
    UART0_TDR = (UART0_BASE + 0x8C),
};


void uart_init() {
    mmio_init();

    // Disable UART0
    mmio_write(UART0_CR, 0x00000000);

    // Clear pending interrupts
    mmio_write(UART0_ICR, 0x7FF);

    // Enable FIFO & 8-bit data transmission (1 stop bit, no parity)
    mmio_write(UART0_LCRH, (1 << 4) | (1 << 5) | (1 << 6));

    // Enable UART0, receive & transfer part of UART
    mmio_write(UART0_CR, (1 << 0) | (1 << 8) | (1 << 9));
}

void uart_putc(unsigned char c) {
    // Wait for UART to become ready to transmit
    while (mmio_read(UART0_FR) & (1 << 5) ) {}
    mmio_write(UART0_DR, c);
}

unsigned char uart_getc() {
    // Wait for UART to have received something
    while (mmio_read(UART0_FR) & (1 << 4)) {}
    return mmio_read(UART0_DR);
}

void uart_puts(const char* str) {
    for (size_t i = 0; str[i] != '\0'; i++) {
        uart_putc((unsigned char)str[i]);
    }
}

/* Printf:
1: Take input, like %d, %x, %s, %p
2: Print every character using putc. 
3: Extend to case-switch to work with all identifiers
4: Extend to work with n parameters

Step 1: Get it to work with %d
So, we take a string as input, leaving us with printf("Hello Number #%d", x).
Thus, we need two inputs, the string literal, and the variable.

Example Code:
void printf(string s, int x) {
    for (size_t i = 0; str[i] != '\0'; i++) {
        if str[i] = '%' {
            uart_putc((unsigned char)str[i]);
            i++; // Need another increment to get past the whole "%d"
        }
    }
}

*/
// void printf(input) {

// }

void printf_char(const char* str, char c) {
    for (size_t i = 0; str[i] != '\0'; i++) {
        if (str[i] == '%') {
            // Need to convert int32_t to a single character, like '1'
            uart_putc((unsigned char)c);
            i++; // Need another increment to get past the whole "%d"
        } else {
            uart_putc((unsigned char)str[i]);
        }
    }
}

int fill_integer_printing_array(int value_slots[], int value) {
    // If raw int value > 9, need modulo to print correctly
    // Modulo by 10
    // Then, divide by 10 and keep the integer part
    // Recursively do this until the modulo is the number itself
    int number_of_indexes_for_this_value = 0;
    int modulo_value = value % 10;
    while (modulo_value != value) {
        // Add the baseline ASCII number value for printing
        value_slots[number_of_indexes_for_this_value] = (modulo_value + NUMBERS_ASCII_BASELINE);
        value = value / 10;
        modulo_value = value % 10;
        number_of_indexes_for_this_value++;
    }
    value_slots[number_of_indexes_for_this_value] = (modulo_value + NUMBERS_ASCII_BASELINE);

    return number_of_indexes_for_this_value;
}

int fill_hex_printing_array(int value_slots[], int value) {
    int number_of_indexes_for_this_value = 0;
    int modulo_value = value % 16;
    int slot_value = 0;
    while (modulo_value != value) {
        if (modulo_value > 9) {
            // Could also index off of 87, but is more intuitive using modulo
            // This starts at 'a', could also use 'A' at 65.
            // Every value will be added to the baseline, up until 'f'
            slot_value = (HEX_ASCII_BASELINE + (modulo_value % 10));
        } else {
            slot_value = (modulo_value + NUMBERS_ASCII_BASELINE);
        }
        value_slots[number_of_indexes_for_this_value] = slot_value;
        value = value / 16;
        modulo_value = value % 16;
        number_of_indexes_for_this_value++;
    }

    if (modulo_value > 9) {
    // Could also index off of 87, but is more intuitive using modulo
    // This starts at 'a', could also use 'A' at 65.
    // Every value will be added to the baseline, up until 'f'
    slot_value = (HEX_ASCII_BASELINE + (modulo_value % 10));
    } else {
        slot_value = (modulo_value + NUMBERS_ASCII_BASELINE);
    }
    value_slots[number_of_indexes_for_this_value] = slot_value;

    return number_of_indexes_for_this_value;
}


void printf(const char* str, int number_arguments, ...) {
    // Works with integer literals, like printf("%d", num_args=1, literal=4) => 4
    int integer_value;
    unsigned int unsigned_integer_value;
    unsigned long int memory_address_value;
    char* string_value;
    int integer_value_array[MAX_INTEGER_DIGITS];
    // Can just be ints, as %x only tells how to format output, and we store integer versions (ASCII)
    int hex_value_array[MAX_HEX_DIGITS];
    int memory_address_value_array[MAX_ADDRESS_DIGITS];
    int spots_filled = 0;
    va_list ap;
    va_start(ap, number_arguments);

    for (size_t i = 0; str[i] != '\0'; i++) {
        if (str[i] == '%') {
            char identifier = str[i+1];
            switch (identifier) {
                case ('d'):
                    // Cannot be char, as it will terminate the program. Promotes to int
                    integer_value = va_arg(ap,int);
                    if (integer_value < 0) {
                        uart_putc((unsigned char)'-');
                        integer_value *= -1;
                    }

                    spots_filled = fill_integer_printing_array(integer_value_array, integer_value);
                    // Once array is filled, print reverse
                    for (int i = spots_filled; i >= 0; i--) {
                        uart_putc((unsigned char)integer_value_array[i]);
                    }
                    break;
                case ('x'):
                    // Returns the value in hex
                    uart_putc((unsigned char)'0');
                    uart_putc((unsigned char)'x');
                    unsigned_integer_value = va_arg(ap, unsigned int);
                    spots_filled = fill_hex_printing_array(hex_value_array, unsigned_integer_value);
                    // Once array is filled, print reverse
                    for (int i = spots_filled; i >= 0; i--) {
                        uart_putc((unsigned char)hex_value_array[i]);
                    }
                    break;
                case ('p'):
                    uart_putc((unsigned char)'0');
                    uart_putc((unsigned char)'x');
                    memory_address_value = va_arg(ap, unsigned long int);
                    spots_filled = fill_hex_printing_array(memory_address_value_array, memory_address_value);
                    // Once array is filled, print reverse
                    for (int i = spots_filled; i >= 0; i--) {
                        uart_putc((unsigned char)memory_address_value_array[i]);
                    }
                    break;
                case ('s'):
                    string_value = va_arg(ap, char*);
                    for (int i = 0; string_value[i] != '\0'; i++) {
                        uart_putc((unsigned char)string_value[i]);
                    }
                    break;
                case ('%'):
                    uart_putc((unsigned char)str[i]);
                    break;
                default:
                    break;
            }
            i++;
        } else {
            uart_putc((unsigned char)str[i]);
        }
    } 
    va_end(ap);
    return;
}

#if defined(__cplusplus)
extern "C" // Use C linkage for kernel_main
#endif

#ifdef AARCH64
// arguments for AARCH64
void kernel_main(uint64_t dtb_ptr32, uint64_t x1, uint64_t x2, uint64_t x3)
#else
// // arguments for AARCH32
void kernel_main(uint32_t r0, uint32_t r1, uint32_t atags)
#endif
{
    // initialize UART
    uart_init();
    uart_puts("Hello Barebones World!\r\n");
    int x = 1;
    // On Pi, the firmware passes the address to the device tree to x0
    // In QEMU, it sits at the start of RAM
    printf("\nHex: %x\n", 1, 0xd00dfeed);
    struct fdt_header* header_ptr = (struct fdt_header*)(0x40000000);
    uint32_t magic = header_ptr->magic;
    printf("Test of the DTB POINTER: testing %x matches magic.", 1, 0xd00dfeed);

    while(1) {
        uart_putc(uart_getc());
    }
}