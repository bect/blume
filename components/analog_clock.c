/* See LICENSE file for copyright and license details. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <X11/Xlib.h>

#include "../drw.h"
#include "../components.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void
draw_analog_clock(Display *dpy, int screen, Pixmap pm, GC gc, int width, int height,
                 const void *arg, int x, int y, int font_size, const char *color_hex, unsigned int alpha)
{
    time_t t;
    struct tm *tm;
    int h, m, s;
    int radius, cx, cy;
    int show_seconds = 0;
    const char *str_arg = (const char *)arg;

    /* 1. Retrieve system time states */
    t = time(NULL);
    tm = localtime(&t);
    h = tm->tm_hour;
    m = tm->tm_min;
    s = tm->tm_sec;

    /* 2. Configuration mappings (Radius mapped from size argument) */
    radius = (font_size > 0) ? font_size : 100;
    cx = (x == -1) ? width / 2 : x;
    cy = (y == -1) ? height / 2 : y;

    if (str_arg && strcmp(str_arg, "seconds") == 0)
        show_seconds = 1;

    /* 3. Allocate programmatic hardware composited color */
    Color *color = drw_color_create(dpy, screen, color_hex ? color_hex : "#ffffff", alpha);
    if (!color)
        return;

    XSetForeground(dpy, gc, color->pixel);

    /* 4. Draw Static Outer Rim */
    /* X11 arc coordinates use 1/64th degree units */
    XSetLineAttributes(dpy, gc, 4, LineSolid, CapRound, JoinRound);
    XDrawArc(dpy, pm, gc, cx - radius, cy - radius, radius * 2, radius * 2, 0, 360 * 64);

    /* 5. Draw Discrete Hourly Tick Marks */
    XSetLineAttributes(dpy, gc, 2, LineSolid, CapRound, JoinRound);
    for (int i = 0; i < 12; i++) {
        double tick_angle = (i * 30.0) * (M_PI / 180.0);
        int x1 = cx + (int)((radius - 12) * cos(tick_angle));
        int y1 = cy + (int)((radius - 12) * sin(tick_angle));
        int x2 = cx + (int)((radius - 2) * cos(tick_angle));
        int y2 = cy + (int)((radius - 2) * sin(tick_angle));
        XDrawLine(dpy, pm, gc, x1, y1, x2, y2);
    }

    /* 6. Render Hour Hand (Thick, Stubby) */
    /* Angle = (Hours * 30) + (Minutes * 0.5) - 90 deg (offset to 12 o'clock) */
    double h_angle = ((h % 12) * 30.0 + m * 0.5 - 90.0) * (M_PI / 180.0);
    int hx = cx + (int)((radius * 0.5) * cos(h_angle));
    int hy = cy + (int)((radius * 0.5) * sin(h_angle));
    XSetLineAttributes(dpy, gc, 8, LineSolid, CapRound, JoinRound);
    XDrawLine(dpy, pm, gc, cx, cy, hx, hy);

    /* 7. Render Minute Hand (Medium, Long) */
    /* Angle = (Minutes * 6) - 90 deg */
    double m_angle = (m * 6.0 - 90.0) * (M_PI / 180.0);
    int mx = cx + (int)((radius * 0.75) * cos(m_angle));
    int my = cy + (int)((radius * 0.75) * sin(m_angle));
    XSetLineAttributes(dpy, gc, 5, LineSolid, CapRound, JoinRound);
    XDrawLine(dpy, pm, gc, cx, cy, mx, my);

    /* 8. Render Second Hand (Optional: Ultra-Thin) */
    if (show_seconds) {
        double s_angle = (s * 6.0 - 90.0) * (M_PI / 180.0);
        int sx = cx + (int)((radius * 0.85) * cos(s_angle));
        int sy = cy + (int)((radius * 0.85) * sin(s_angle));
        XSetLineAttributes(dpy, gc, 2, LineSolid, CapRound, JoinRound);
        XDrawLine(dpy, pm, gc, cx, cy, sx, sy);
    }

    /* 9. Render Center Cap (Floating Centerpin Pinion) */
    XFillArc(dpy, pm, gc, cx - 6, cy - 6, 12, 12, 0, 360 * 64);

    /* 10. Standard Reset to prevent pipeline interference */
    XSetLineAttributes(dpy, gc, 1, LineSolid, CapButt, JoinMiter);

    /* Free color struct safely */
    drw_color_free(dpy, screen, color);
}
