
#include "../../sdk/sdk.h"

/* ============================================================
   VIDEO CONFIGURATION
   ============================================================ */

#define LCD_WIDTH       240
#define LCD_HEIGHT      320

#define VIDEO_WIDTH     240
#define VIDEO_HEIGHT    128

#define ROW_BYTES       (VIDEO_WIDTH / 8)
#define FRAME_SIZE      (ROW_BYTES * VIDEO_HEIGHT)

#define VIDEO_X         ((LCD_WIDTH - VIDEO_WIDTH) / 2)
#define VIDEO_Y         ((LCD_HEIGHT - VIDEO_HEIGHT) / 2)

#define HEADER_SIZE     16

#define COLOR_WHITE     0xFFFF
#define COLOR_BLACK     0x0000

#if (VIDEO_WIDTH % 8) != 0
#error "VIDEO_WIDTH must be divisible by 8"
#endif

#if VIDEO_WIDTH > LCD_WIDTH || VIDEO_HEIGHT > LCD_HEIGHT
#error "Video resolution exceeds LCD resolution"
#endif

/* ============================================================
   GLOBAL DATA
   ============================================================ */

uint8_t frame[FRAME_SIZE];
uint8_t previous_frame[FRAME_SIZE];

uint16_t pixel_lut[256][8];

uint16_t FPS = 0;
uint32_t frame_count = 0;

uint8_t header[HEADER_SIZE];
fat_file_t f;

/* ============================================================
   PIXEL LOOKUP TABLE
   ============================================================ */

void init_pixel_lut(void)
{
    for (uint32_t value = 0; value < 256; value++)
    {
        for (uint32_t bit = 0; bit < 8; bit++)
        {
            pixel_lut[value][bit] =
                (value & (0x80 >> bit))
                ? COLOR_WHITE
                : COLOR_BLACK;
        }
    }
}

/* ============================================================
   OPEN VIDEO
   ============================================================ */

int badapple_open(void)
{
    if (fat_open(&f, "/BADAPPLE.BIN") != FAT_OK)
        return -1;

    if (fat_read(&f, header, HEADER_SIZE) != HEADER_SIZE)
        return -1;

    if (header[0] != 'B' ||
        header[1] != 'A' ||
        header[2] != 'P' ||
        header[3] != 'L')
        return -1;

    if (header[4] != 1 || header[5] != 0)
        return -1;

    uint16_t width =
        (uint16_t)header[6] |
        ((uint16_t)header[7] << 8);

    uint16_t height =
        (uint16_t)header[8] |
        ((uint16_t)header[9] << 8);

    if (width != VIDEO_WIDTH || height != VIDEO_HEIGHT)
        return -1;

    FPS =
        (uint16_t)header[10] |
        ((uint16_t)header[11] << 8);

    frame_count =
        (uint32_t)header[12] |
        ((uint32_t)header[13] << 8) |
        ((uint32_t)header[14] << 16) |
        ((uint32_t)header[15] << 24);

    if (FPS == 0 || frame_count == 0)
        return -1;

    if (f.size < HEADER_SIZE)
        return -1;

    if (frame_count >
        (f.size - HEADER_SIZE) / FRAME_SIZE)
        return -1;

    return 0;
}

/* ============================================================
   READ FRAME
   ============================================================ */

int badapple_read_frame(uint32_t index)
{
    if (index >= frame_count)
        return -1;

    uint32_t offset = HEADER_SIZE + index * FRAME_SIZE;

    if (fat_seek(&f, offset) != FAT_OK)
        return -1;

    int result = fat_read(&f, frame, FRAME_SIZE);

    if (result != FRAME_SIZE)
        return -1;

    return 0;
}

/* ============================================================
   DELTA RENDERER
   ============================================================ */

void show_frame(void)
{
    for (uint32_t y = 0; y < VIDEO_HEIGHT; y++)
    {
        volatile uint16_t *dst =
            &FB[(VIDEO_Y + y) * LCD_WIDTH + VIDEO_X];

        uint8_t *src = &frame[y * ROW_BYTES];
        uint8_t *old = &previous_frame[y * ROW_BYTES];

        int first_changed = -1;
        int last_changed = -1;

        for (uint32_t bx = 0; bx < ROW_BYTES; bx++)
        {
            if (src[bx] == old[bx])
            {
                dst += 8;
                continue;
            }

            if (first_changed < 0)
                first_changed = bx;

            last_changed = bx;

            uint8_t changed = src[bx] ^ old[bx];

            for (uint32_t bit = 0; bit < 8; bit++)
            {
                if (changed & (0x80 >> bit))
                {
                    dst[bit] = pixel_lut[src[bx]][bit];
                }
            }

            dst += 8;
        }

        if (first_changed >= 0)
        {
            fb_flush_rect(
                VIDEO_X + first_changed * 8,
                VIDEO_Y + y,
                (last_changed - first_changed + 1) * 8,
                1
            );
        }
    }

    for (uint32_t i = 0; i < FRAME_SIZE; i++)
        previous_frame[i] = frame[i];
}

/* ============================================================
   PLAYBACK
   ============================================================ */

int badapple_play(void)
{
    uint32_t next_frame = millis();
    uint32_t remainder = 0;

    for (uint32_t i = 0; i < frame_count; i++)
    {
        watchdog_feed();

        if (badapple_read_frame(i) != 0)
            return -1;

        show_frame();

        if (!KP_LEFT)
            break;

        uint32_t frame_time = 1000 / FPS;

        remainder += 1000 % FPS;

        if (remainder >= FPS)
        {
            frame_time++;
            remainder -= FPS;
        }

        next_frame += frame_time;

        int32_t wait =
            (int32_t)(next_frame - millis());

        if (wait > 0)
            delay_ms((uint32_t)wait);
        else
            watchdog_feed();
    }

    return 0;
}

/* ============================================================
   ERROR SCREEN
   ============================================================ */

void error_screen(const char *error_msg)
{
    fb_clear(COLOR_BLACK);

    draw_string8(5, 30, (char *)error_msg,
                 COL_RED, COL_BLACK, 0, 0);

    draw_string8(5, 50, "LEFT: BACK",
                 COL_WHITE, COL_BLACK, 0, 0);

    fb_flush();

    while (kp_read_int() != -1)
        watchdog_feed();

    jump(ALTROM_RETURN);
}

/* ============================================================
   PLAYBACK END SCREEN
   ============================================================ */

void ended_screen(void)
{
    fb_clear(COLOR_BLACK);

    draw_string8(5, 30, "PLAYBACK ENDED",
                 COL_WHITE, COL_BLACK, 0, 0);

    draw_string8(5, 50, "LEFT: BACK",
                 COL_WHITE, COL_BLACK, 0, 0);

    fb_flush();

    while (kp_read_int() != -1)
        watchdog_feed();

    jump(ALTROM_RETURN);
}

/* ============================================================
   MAIN
   ============================================================ */

int main(void)
{
    init_pixel_lut();

    /* Force the first frame to redraw completely. */
    for (uint32_t i = 0; i < FRAME_SIZE; i++)
        previous_frame[i] = 0xFF;

    fb_clear(COLOR_BLACK);
    fb_flush();

    if (sd_init() != 0)
        error_screen("SD INIT FAILED");

    if (fat_mount() != FAT_OK)
        error_screen("FAT MOUNT FAILED");

    if (badapple_open() != 0)
        error_screen("VIDEO OPEN FAILED");

    if (badapple_play() != 0)
        error_screen("VIDEO READ FAILED");

    ended_screen();

    return 0;
}

