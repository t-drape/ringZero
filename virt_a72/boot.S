// AArch64 mode

// Keeps this in the first portion of the binary
.section ".text.boot"

// Make the _start entry global
.globl _start
	// .org 0x80000 REMOVE COMMENTS IF NOT OFFSETTING IN LINKER
// Entry point for kernel
// Registers:
// x0 -> 32 bit pointer to DTB in memory (primary core only) / 0 (secondary cores)
// x1 -> 0
// x2 -> 0
// x3 -> 0
// x4 -> 32 bit kernel entry point, _start location

_start:
	// set stack before our code
	LDR x5, =_start // Load into Register 5 the address location of _start (this function itself)
	MOV sp, x5 // Set the Stack pointer to the address of x5 (same as _start)
	
	// Clear BSS
	LDR x5, =__bss_start
	LDR w6, =__bss_size // W6 is a 32-bit register value
1:	CBZ w6, 2f // Checks if w6 is zero, and branches forward (f) to the label "2" (2:)
	STR xzr, [x5], #8 // Store in xzr the value located at the memory pointed to by register x5,
	// Offset by two points (8 bits)
	SUB w6, w6, #1 // Subtract 1 from w6
	CBNZ W6, 1b // This will loop back to the "1:" point if w6 is non-zero (b=back)

// Jump to C code, shouldn't return
2: 	BL kernel_main

// For Failsafe, halt this core
halt:
	WFE
	B halt

