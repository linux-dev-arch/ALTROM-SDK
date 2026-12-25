
#include "../../sdk/sdk.h"

#define KERNEL_LOAD_ADDR  0x00270000
#define HANDOFF_LOAD_ADDR 0x00100000

/*
 * Embedded cache handoff binary.
 * This blob must be linked to execute at HANDOFF_LOAD_ADDR.
 */
__asm__(
    ".section .rodata\n"
    ".balign 4\n"
    ".global handoff_start\n"
    "handoff_start:\n"
    ".incbin \"cache_handoff.bin\"\n"
    ".balign 4\n"
    ".global handoff_end\n"
    "handoff_end:\n"
    ".text\n"
);

extern const uint32_t handoff_start[];
extern const uint32_t handoff_end[];

static void switch_to_handoff(void)
{
    const uint32_t *src = handoff_start;
    volatile uint32_t *dst =
        (volatile uint32_t *)HANDOFF_LOAD_ADDR;

    while (src < handoff_end)
        *dst++ = *src++;

    /* Execute the handoff blob. */
    ((void (*)(void))HANDOFF_LOAD_ADDR)();

    for (;;)
        watchdog_feed();
}

void main(void)
{
    fat_dir_t dir;
    fat_ent_t ent;
    fat_file_t file;

    fb_clear(COL_BLACK);
    fb_flush();

    if (sd_init() != 0)
        goto error;

    if (fat_mount() != FAT_OK)
        goto error;

    if (fat_opendir(&dir, "/LINUX") != FAT_OK)
        goto error;

    int found = 0;

    while (fat_dir_next(&dir, &ent) == 0)
    {
        watchdog_feed();

        if (str_equal(ent.name, "XIPIMAGE") == 0)
        {
            found = 1;
            break;
        }
    }

    if (!found)
        goto error;

    if (fat_open(&file, "/LINUX/XIPIMAGE") != FAT_OK)
        goto error;

    int size = fat_read(
        &file,
        (void *)KERNEL_LOAD_ADDR,
        file.size
    );

    if (size != (int)file.size)
        goto error;

    /*
     * Prepare hardware for Linux handoff.
     */
    watchdog_disable();
    irq_disable();

    GPT1_CON = 0;
    (void)GPT_STA;

    *(volatile uint32_t *)0xA0060020 = 0xFFFFFFFFu;
    *(volatile uint32_t *)0xA0060024 = 0xFFFFFFFFu;

    /*
     * Execute the cache handoff blob.
     */
    switch_to_handoff();

error:
    draw_string8(
        5, 10,
        "LOAD FAILED",
        COL_RED,
        COL_BLACK,
        0, 0
    );

    fb_flush();

    for (;;)
        watchdog_feed();
}

