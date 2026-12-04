#ifndef KF_MEMORY_LAYOUT_H
#define KF_MEMORY_LAYOUT_H

/* Fixed main-RAM capacity, independent of image/arena placement policy. */
enum {
    KF_MAIN_RAM_MEGABYTES = 2,
    KF_MAIN_RAM_BYTES = 0x200000
};

/* Fixed PlayStation addresses: the 1 KiB scratchpad (data cache) and the
 * cached KSEG0 window main RAM is addressed through. A port maps these to
 * its own buffers here. */
#define KF_SCRATCHPAD_ADDR 0x1f800000
#define KF_KSEG0_BASE 0x80000000

/* The program mailbox: PSX.EXE (src/boot/main.c) loads the program whose index is in
 * the next-program byte, and the programs leave each other flags in the bytes after
 * it. 0x800103f0-0x800103f8 lie just past PSX.EXE's linked bss, inside its load
 * window and below the 0x80011000 load address of the other programs. Only these
 * fixed addresses are evidenced; whether the original spelled numbers or link-time
 * symbols is unknown. Users include kf/lib/types.h for u8. */
#define NEXT_PROGRAM_BYTE ((u8 *)0x800103f0)
#define MAILBOX_BYTE_1 ((u8 *)0x800103f1)
#define MAILBOX_BYTE_2 ((u8 *)0x800103f2)
#define MAILBOX_BYTE_8 ((u8 *)0x800103f8)

#endif
