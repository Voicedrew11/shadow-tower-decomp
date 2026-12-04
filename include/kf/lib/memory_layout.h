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

#endif
