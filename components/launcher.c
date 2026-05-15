/* See LICENSE file for copyright and license details. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>

#include "../drw.h"
#include "../components.h"
#include "../config.h"

void
draw_launcher(Display *dpy, int screen, Pixmap pm, GC gc, int width, int height,
              const void *arg, int x, int y, int font_size, const char *color_hex, unsigned int alpha)
{
    const LauncherApp *apps = (const LauncherApp *)arg;
    if (!apps)
        return;

    /* 1. Initialize graphics nodes for vector icons */
    int size = (font_size > 0) ? font_size : 48;
    Fnt *font = drw_font_create(dpy, screen, font_family, size);
    Color *color = drw_color_create(dpy, screen, color_hex ? color_hex : "#ffffff", alpha);

    if (!font || !color) {
        drw_font_free(dpy, font);
        drw_color_free(dpy, screen, color);
        return;
    }

    /* 2. Visual Layout Metrics */
    int current_x = (x == -1) ? 100 : x;
    int current_y = (y == -1) ? height - 150 : y;
    
    /* Generous padding & horizontal spacing proportional to font size */
    int spacing = size * 1.8; 
    int padding = size * 0.5;

    /* 3. Loop through Null-Terminated application array */
    for (int i = 0; apps[i].icon != NULL && apps[i].cmd != NULL; i++) {
        unsigned int tw = 0, th = 0;
        
        /* Get precise vector boundaries for current glyph */
        drw_get_text_extents(dpy, font, apps[i].icon, &tw, &th);

        /* Center vertically on baseline */
        int draw_x = current_x;
        int draw_y = current_y;

        /* Render the glyph onto our hardware backbuffer */
        drw_text(dpy, screen, pm, font, color, draw_x, draw_y, apps[i].icon);

        /* 
         * 4. Wire Clickable Bounding Box
         * Expands boundary by padding so the user has a generous, comfortable 
         * clicking footprint around the floating icon.
         */
        int bx = draw_x - (padding / 2);
        int by = draw_y - th - (padding / 2);
        int bw = tw + padding;
        int bh = th + padding;

        register_click_region(bx, by, bw, bh, apps[i].cmd);

        /* Advance to the next horizontal grid cell */
        current_x += spacing;
    }

    /* 5. Core Teardown */
    drw_font_free(dpy, font);
    drw_color_free(dpy, screen, color);
}
