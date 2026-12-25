#include "../../sdk/sdk.h"

#define MAX_LINE 240

static char line[MAX_LINE];
static int pos = 0;

void main(void)
{
    fb_clear(UI_BG);

    int x = 0;
    int y = 0;

    for (;;)
    {
        watchdog_feed();
        usb_poll();

        uint8_t ch;
        int n = usb_read(&ch, 1);

        if (n > 0)
        {
            if (ch == '\r' || ch == '\n')
            {
                pos = 0;
                x = 0;
                y += 10;
            }
            else if (ch == '\b' || ch == 127)
            {
                if (pos > 0)
                {
                    pos--;
                    x -= 10;
                    fb_rect(x, y, 10, 10, UI_BG);
                }
            }
            else if (ch >= 32 && ch <= 126)
            {
                if (pos < MAX_LINE)
                {
                    line[pos++] = ch;

                    char tmp[2] = { (char)ch, '\0' };
                    draw_string8(x, y, tmp, UI_TEXT, UI_BG, 0, 0);

                    x += 10;
                }
            }

            if (y >= 310 || !KP_RIGHT)
            {
                fb_clear(UI_BG);
                y = 0;
                x = 0;
            }

            fb_flush();
        }

        if (!KP_LEFT)
            jump(ALTROM_RETURN);
    }
}
