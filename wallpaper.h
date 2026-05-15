/* See LICENSE file for copyright and license details. */
#ifndef WALLPAPER_H
#define WALLPAPER_H

#include <X11/Xlib.h>

/* API for built-in wallpaper loading, scaling, and hardware-buffering */
void update_wallpaper(Display *dpy, int screen, Pixmap pm, GC gc, int width, int height, const char *path, const char *color_hex);

#endif
