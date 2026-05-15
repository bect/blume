/* See LICENSE file for copyright and license details. */
#ifndef COMPONENTS_H
#define COMPONENTS_H

#include <X11/Xlib.h>

/* Interactive App launcher definition */
typedef struct {
    const char *icon;
    const char *cmd;
} LauncherApp;

/* Standardized Component struct modeled after slstatus */
typedef struct {
    void (*draw)(Display *dpy, int screen, Pixmap pm, GC gc, int width, int height, const void *arg, int x, int y, int font_size, const char *color, unsigned int alpha);
    const void *arg; /* Polymorphic pointer to support string formats OR Launcher arrays */
    unsigned int interval;
    int x;
    int y;
    int font_size;
    const char *color;
    unsigned int alpha; /* 0 to 255 */
} Component;

/* API for components to wire interactive regions directly into Blume's event hub */
void register_click_region(int x, int y, int w, int h, const char *cmd);

/* Prototypes for modular component implementations */
void draw_wallpaper(Display *dpy, int screen, Pixmap pm, GC gc, int width, int height, const void *arg, int x, int y, int font_size, const char *color, unsigned int alpha);
void draw_clock(Display *dpy, int screen, Pixmap pm, GC gc, int width, int height, const void *arg, int x, int y, int font_size, const char *color, unsigned int alpha);
void draw_calendar(Display *dpy, int screen, Pixmap pm, GC gc, int width, int height, const void *arg, int x, int y, int font_size, const char *color, unsigned int alpha);
void draw_analog_clock(Display *dpy, int screen, Pixmap pm, GC gc, int width, int height, const void *arg, int x, int y, int font_size, const char *color, unsigned int alpha);
void draw_launcher(Display *dpy, int screen, Pixmap pm, GC gc, int width, int height, const void *arg, int x, int y, int font_size, const char *color, unsigned int alpha);

#endif
