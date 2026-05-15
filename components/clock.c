/* See LICENSE file for copyright and license details. */
#include <stdio.h>
#include <time.h>
#include <X11/Xlib.h>

#include "../drw.h"
#include "../components.h"
#include "../config.h"

void
draw_clock(Display *dpy, int screen, Pixmap pm, GC gc, int width, int height,
           const void *arg, int x, int y, int font_size, const char *color_hex, unsigned int alpha)
{
    char buf[64];
    time_t t;
    struct tm *tm;
    const char *fmt = (const char *)arg;
    
    /* 1. Retrieve and format system time */
    t = time(NULL);
    tm = localtime(&t);
    if (!strftime(buf, sizeof(buf), fmt ? fmt : "%H:%M", tm))
        return;

    /* 2. Instatiate custom-sized font and color structs */
    Fnt *font = drw_font_create(dpy, screen, font_family, font_size);
    Color *color = drw_color_create(dpy, screen, color_hex ? color_hex : "#ffffff", alpha);

    if (!font || !color) {
        drw_font_free(dpy, font);
        drw_color_free(dpy, screen, color);
        return;
    }

    /* 3. Compute Dynamic Alignment Metrics */
    unsigned int text_w = 0, text_h = 0;
    drw_get_text_extents(dpy, font, buf, &text_w, &text_h);

    int draw_x = (x == -1) ? (width - (int)text_w) / 2 : x;
    int draw_y = (y == -1) ? (height - (int)text_h) / 2 : y;

    /* 4. Render visual vector elements onto hardware pixmap buffer */
    drw_text(dpy, screen, pm, font, color, draw_x, draw_y, buf);

    /* 5. Critical Teardown: Absolute guarantee of zero memory leaks */
    drw_font_free(dpy, font);
    drw_color_free(dpy, screen, color);
}
