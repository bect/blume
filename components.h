/* See LICENSE file for copyright and license details. */
#ifndef COMPONENTS_H
#define COMPONENTS_H

#include <X11/Xlib.h>

/* Standardized Component struct modeled after slstatus */
typedef struct {
    void (*draw)(Display *dpy, int screen, Pixmap pm, GC gc, int width, int height, const char *arg, int x, int y, int font_size, const char *color);
    const char *arg;
    unsigned int interval;
    int x;
    int y;
    int font_size;
    const char *color;
} Component;

/* Prototypes for modular component implementations */
void draw_wallpaper(Display *dpy, int screen, Pixmap pm, GC gc, int width, int height, const char *arg, int x, int y, int font_size, const char *color);
void draw_clock(Display *dpy, int screen, Pixmap pm, GC gc, int width, int height, const char *arg, int x, int y, int font_size, const char *color);
void draw_calendar(Display *dpy, int screen, Pixmap pm, GC gc, int width, int height, const char *arg, int x, int y, int font_size, const char *color);

#endif
