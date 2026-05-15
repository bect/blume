/* See LICENSE file for copyright and license details. */
#define STB_IMAGE_IMPLEMENTATION
#include "../stb_image.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <dirent.h>
#include <time.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include "../drw.h"
#include "../components.h"
#include "../util.h"

static int
is_image(const char *filename)
{
    const char *ext = strrchr(filename, '.');
    if (!ext)
        return 0;
    return (strcasecmp(ext, ".jpg") == 0 ||
            strcasecmp(ext, ".jpeg") == 0 ||
            strcasecmp(ext, ".png") == 0);
}

void
draw_wallpaper(Display *dpy, int screen, Pixmap pm, GC gc, int width, int height,
               const void *arg, int x, int y, int font_size, const char *color_hex, unsigned int alpha)
{
    int img_w, img_h, channels;
    unsigned char *data = NULL;
    unsigned long fallback_pixel = 0;
    char full_path[1024] = {0};
    const char *target_path = (const char *)arg;
    struct stat st;

    /* 1. Pre-resolve fallback color handle for safety */
    Color *fallback = drw_color_create(dpy, screen, color_hex ? color_hex : "#2a1718", 255);
    if (fallback) {
        fallback_pixel = fallback->pixel;
        drw_color_free(dpy, screen, fallback);
    }

    if (!target_path || target_path[0] == '\0') {
        drw_rect(dpy, pm, gc, 0, 0, width, height, fallback_pixel);
        return;
    }

    /* 2. Path Intelligence: Detect if path is a single file or a directory */
    if (stat(target_path, &st) == 0 && S_ISDIR(st.st_mode)) {
        DIR *dir = opendir(target_path);
        if (dir) {
            struct dirent *ent;
            int count = 0;

            /* First Pass: Count total matching images in directory */
            while ((ent = readdir(dir)) != NULL) {
                if (is_image(ent->d_name))
                    count++;
            }

            if (count > 0) {
                /* Seed randomizer using real-time clock state */
                srand(time(NULL) ^ (getpid() << 16));
                int selection = rand() % count;
                int current = 0;

                /* Second Pass: Retrieve the selected target string */
                rewinddir(dir);
                while ((ent = readdir(dir)) != NULL) {
                    if (is_image(ent->d_name)) {
                        if (current == selection) {
                            /* Safely construct full OS filepath */
                            snprintf(full_path, sizeof(full_path), "%s/%s", target_path, ent->d_name);
                            target_path = full_path;
                            break;
                        }
                        current++;
                    }
                }
            }
            closedir(dir);
        }
    }

    /* 3. Load raw image bytes using the static Pure-C STB single-header */
    data = stbi_load(target_path, &img_w, &img_h, &channels, 4); /* Request RGBA (4 channels) */

    /* 4. Fallback Scenario: Fill with solid cocoa hex if image load fails */
    if (!data) {
        drw_rect(dpy, pm, gc, 0, 0, width, height, fallback_pixel);
        return;
    }

    /* 5. Allocate native X11-ordered 32-bit TrueColor pixel buffer */
    unsigned long *pixels = ecalloc(width * height, sizeof(unsigned long));

    /* 6. High-speed Hardware-Scale & Color-space pipeline (RGBA to BGRA/TrueColor) */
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

    /* 7. Wrap raw buffer in an XImage metadata struct for X server handoff */
    int depth = DefaultDepth(dpy, screen);
    Visual *vis = DefaultVisual(dpy, screen);
    XImage *ximg = XCreateImage(dpy, vis, depth, ZPixmap, 0, (char *)pixels, width, height, 32, 0);

    if (ximg) {
        /* Push the entire frame in a single atomic hardware pipeline blast */
        XPutImage(dpy, pm, gc, ximg, 0, 0, 0, 0, width, height);
        
        /* 8. Clean Up Memory: XDestroyImage automatically frees the pixels pointer too */
        XDestroyImage(ximg);
    } else {
        free(pixels);
    }

    /* Free raw STB image data node */
    stbi_image_free(data);
}
