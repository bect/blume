/* See LICENSE file for copyright and license details. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/Xft/Xft.h>

#include "drw.h"
#include "util.h"

Color *
drw_color_create(Display *dpy, int screen, const char *hex)
{
    Color *color = ecalloc(1, sizeof(Color));
    Colormap cmap = DefaultColormap(dpy, screen);
    Visual *vis = DefaultVisual(dpy, screen);

    /* Support 8-digit Hex with Alpha transparency (#RRGGBBAA) */
    if (hex && hex[0] == '#' && strlen(hex) == 9) {
        unsigned int r, g, b, a;
        XRenderColor rcolor;
        
        if (sscanf(hex + 1, "%02x%02x%02x%02x", &r, &g, &b, &a) == 4) {
            /* Expand 8-bit components to 16-bit standard XRender requirements */
            rcolor.red   = (r << 8) | r;
            rcolor.green = (g << 8) | g;
            rcolor.blue  = (b << 8) | b;
            rcolor.alpha = (a << 8) | a;

            if (!XftColorAllocValue(dpy, vis, cmap, &rcolor, &color->xft)) {
                free(color);
                return NULL;
            }
            color->pixel = color->xft.pixel;
            return color;
        }
    }

    /* Fallback to standard opaque 6-digit parsing */
    if (!XftColorAllocName(dpy, vis, cmap, hex, &color->xft)) {
        free(color);
        return NULL;
    }
    color->pixel = color->xft.pixel;
    return color;
}

void
drw_color_free(Display *dpy, int screen, Color *color)
{
    if (color) {
        XftColorFree(dpy, DefaultVisual(dpy, screen), DefaultColormap(dpy, screen), &color->xft);
        free(color);
    }
}

Fnt *
drw_font_create(Display *dpy, int screen, const char *name, int size)
{
    Fnt *font = ecalloc(1, sizeof(Fnt));
    char font_desc[256];
    
    snprintf(font_desc, sizeof(font_desc), "%s:size=%d", name, size);
    
    font->xft = XftFontOpenName(dpy, screen, font_desc);
    if (!font->xft) {
        /* Fallback to raw name if custom size loading fails */
        font->xft = XftFontOpenName(dpy, screen, name);
    }
    
    if (!font->xft) {
        free(font);
        return NULL;
    }
    return font;
}

void
drw_font_free(Display *dpy, Fnt *font)
{
    if (font) {
        if (font->xft)
            XftFontClose(dpy, font->xft);
        free(font);
    }
}

void
drw_get_text_extents(Display *dpy, Fnt *font, const char *text, unsigned int *w, unsigned int *h)
{
    XGlyphInfo ext;
    if (!font || !font->xft || !text) {
        if (w) *w = 0;
        if (h) *h = 0;
        return;
    }
    
    XftTextExtentsUtf8(dpy, font->xft, (XftChar8 *)text, strlen(text), &ext);
    if (w) *w = ext.xOff;
    if (h) *h = font->xft->ascent + font->xft->descent;
}

void
drw_text(Display *dpy, int screen, Pixmap pm, Fnt *font, Color *color, int x, int y, const char *text)
{
    if (!font || !font->xft || !color || !text)
        return;

    Visual *vis = DefaultVisual(dpy, screen);
    Colormap cmap = DefaultColormap(dpy, screen);
    XftDraw *xftdraw = XftDrawCreate(dpy, pm, vis, cmap);
    
    if (xftdraw) {
        /* Xft rendering expects the baseline coordinate for Y */
        int baseline_y = y + font->xft->ascent;
        XftDrawStringUtf8(xftdraw, &color->xft, font->xft, x, baseline_y, (XftChar8 *)text, strlen(text));
        XftDrawDestroy(xftdraw);
    }
}

void
drw_rect(Display *dpy, Pixmap pm, GC gc, int x, int y, int w, int h, unsigned long pixel_color)
{
    XSetForeground(dpy, gc, pixel_color);
    XFillRectangle(dpy, pm, gc, x, y, w, h);
}
