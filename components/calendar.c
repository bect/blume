/* See LICENSE file for copyright and license details. */
#include <stdio.h>
#include <time.h>
#include <X11/Xlib.h>

#include "../drw.h"
#include "../components.h"
#include "../config.h"

void
draw_calendar(Display *dpy, int screen, Pixmap pm, GC gc, int width, int height,
              const void *arg, int x, int y, int font_size, const char *color_hex, unsigned int alpha)
{
    char buf[128];
    time_t t;
    struct tm *tm;
    const char *fmt = (const char *)arg;
    
    /* 1. Retrieve and format system date using standard strftime hooks */
    t = time(NULL);
    tm = localtime(&t);
    if (!strftime(buf, sizeof(buf), fmt ? fmt : "%A, %B %d", tm))
        return;

    /* 2. Load components font and color nodes */
    Fnt *font = drw_font_create(dpy, screen, font_family, font_size);
    Color *color = drw_color_create(dpy, screen, color_hex ? color_hex : "#ffffff", alpha);

    if (!font || !color) {
        drw_font_free(dpy, font);
        drw_color_free(dpy, screen, color);
        return;
    }

    /* 3. Run real-time auto-alignment geometric mapping */
    unsigned int text_w = 0, text_h = 0;
    drw_get_text_extents(dpy, font, buf, &text_w, &text_h);

    int draw_x = (x == -1) ? (width - (int)text_w) / 2 : x;
    int draw_y = (y == -1) ? (height - (int)text_h) / 2 : y;

    /* 4. Draw physical antialiased text vectors */
    drw_text(dpy, screen, pm, font, color, draw_x, draw_y, buf);

    /* 5. Dynamic Memory Teardown */
    drw_font_free(dpy, font);
    drw_color_free(dpy, screen, color);
}
