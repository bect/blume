/* See LICENSE file for copyright and license details. */
#define STB_IMAGE_IMPLEMENTATION
#include "../stb_image.h"

#include <stdio.h>
#include <stdlib.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include "../drw.h"
#include "../components.h"
#include "../util.h"

void
draw_wallpaper(Display *dpy, int screen, Pixmap pm, GC gc, int width, int height,
               const char *arg, int x, int y, int font_size, const char *color_hex)
{
    int img_w, img_h, channels;
    unsigned char *data = NULL;
    unsigned long fallback_pixel = 0;

    /* 1. Pre-resolve fallback color handle for safety */
    Color *fallback = drw_color_create(dpy, screen, color_hex ? color_hex : "#2a1718");
    if (fallback) {
        fallback_pixel = fallback->pixel;
        drw_color_free(dpy, screen, fallback);
    }

    /* 2. Load raw image bytes using the static Pure-C STB single-header */
    if (arg && arg[0] != '\0') {
        data = stbi_load(arg, &img_w, &img_h, &channels, 4); /* Request RGBA (4 channels) */
    }

    /* 3. Fallback Scenario: Fill with solid cocoa hex if no image loads */
    if (!data) {
        drw_rect(dpy, pm, gc, 0, 0, width, height, fallback_pixel);
        return;
    }

    /* 4. Allocate native X11-ordered 32-bit TrueColor pixel buffer */
    unsigned long *pixels = ecalloc(width * height, sizeof(unsigned long));

    /* 5. High-speed Hardware-Scale & Color-space pipeline (RGBA to BGRA/TrueColor) */
    for (int dy = 0; dy < height; dy++) {
        /* Compute source Y coordinate proportionally */
        int sy = (dy * img_h) / height;
        for (int dx = 0; dx < width; dx++) {
            /* Compute source X coordinate proportionally */
            int sx = (dx * img_w) / width;
            
            int src_idx = (sy * img_w + sx) * 4;
            unsigned char r = data[src_idx + 0];
            unsigned char g = data[src_idx + 1];
            unsigned char b = data[src_idx + 2];
            
            /* Construct native X11 TrueColor pixel value */
            pixels[dy * width + dx] = (r << 16) | (g << 8) | b;
        }
    }

    /* 6. Wrap raw buffer in an XImage metadata struct for X server handoff */
    int depth = DefaultDepth(dpy, screen);
    Visual *vis = DefaultVisual(dpy, screen);
    XImage *ximg = XCreateImage(dpy, vis, depth, ZPixmap, 0, (char *)pixels, width, height, 32, 0);

    if (ximg) {
        /* Push the entire frame in a single atomic hardware pipeline blast */
        XPutImage(dpy, pm, gc, ximg, 0, 0, 0, 0, width, height);
        
        /* 7. Clean Up Memory: XDestroyImage automatically frees the pixels pointer too */
        XDestroyImage(ximg);
    } else {
        free(pixels);
    }

    /* Free raw STB image data node */
    stbi_image_free(data);
}
