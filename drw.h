/* See LICENSE file for copyright and license details. */
#ifndef DRW_H
#define DRW_H

#include <X11/Xlib.h>
#include <X11/Xft/Xft.h>

/* Custom color and font handles */
typedef struct {
    XftColor xft;
    unsigned long pixel;
} Color;

typedef struct {
    XftFont *xft;
} Fnt;

/* Prototypes for drawing primitives */
Color *drw_color_create(Display *dpy, int screen, const char *hex, unsigned int alpha);
void drw_color_free(Display *dpy, int screen, Color *color);

Fnt *drw_font_create(Display *dpy, int screen, const char *name, int size);
void drw_font_free(Display *dpy, Fnt *font);

void drw_get_text_extents(Display *dpy, Fnt *font, const char *text, unsigned int *w, unsigned int *h);

void drw_text(Display *dpy, int screen, Pixmap pm, Fnt *font, Color *color, int x, int y, const char *text);

void drw_rect(Display *dpy, Pixmap pm, GC gc, int x, int y, int w, int h, unsigned long pixel_color);

#endif
