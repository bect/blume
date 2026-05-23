/* See LICENSE file for copyright and license details. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <sys/select.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "util.h"
#include "drw.h"
#include "components.h"
#include "wallpaper.h"
#include "config.h"

static Display *dpy;
static int screen;
static Window root;
static int width, height;
static Pixmap pm_master = 0;
static Pixmap pm_back = 0;
static GC gc;
static int running = 1;

static int
is_obscured(void)
{
    Window r, p, *children;
    unsigned int n;
    int obscured = 0;

    if (XQueryTree(dpy, root, &r, &p, &children, &n)) {
        for (unsigned int i = 0; i < n; i++) {
            XWindowAttributes wa;
            if (XGetWindowAttributes(dpy, children[i], &wa)) {
                if (wa.map_state == IsViewable && !wa.override_redirect) {
                    /* DWM hides windows by moving them off-screen. Check if actually visible on screen bounds. */
                    if (wa.x + wa.width > 0 && wa.x < width && wa.y + wa.height > 0 && wa.y < height) {
                        obscured = 1;
                        break;
                    }
                }
            }
        }
        XFree(children);
    }
    return obscured;
}

static void
cleanup(void)
{
    if (pm_master) XFreePixmap(dpy, pm_master);
    if (pm_back) XFreePixmap(dpy, pm_back);
    if (gc) XFreeGC(dpy, gc);
    if (dpy) XCloseDisplay(dpy);
}

static void
sighandler(int sig)
{
    running = 0;
}

static void
daemonize(void)
{
    if (fork() != 0)
        exit(0);
    setsid();
    if (fork() != 0)
        exit(0);
    
    /* Close standard file descriptors for silent backgrounding */
    close(0);
    close(1);
    close(2);
}

int
main(int argc, char *argv[])
{
    struct sigaction sa;
    unsigned int i;
    time_t current_time, next_run;
    time_t last_wallpaper_run = 0;
    time_t last_widget_run = 0;
    int was_obscured = 0;

    /* Handle command line options */
    int run_as_daemon = 1;
    for (int j = 1; j < argc; j++) {
        if (strcmp(argv[j], "-f") == 0) /* Frontground mode for testing */
            run_as_daemon = 0;
    }

    if (run_as_daemon)
        daemonize();

    /* Wire clean signal interception for graceful teardown */
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sighandler;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    /* Establish contact with Xorg server */
    if (!(dpy = XOpenDisplay(NULL)))
        die("blume: cannot open display.");

    screen = DefaultScreen(dpy);
    root = RootWindow(dpy, screen);
    
    /* Fetch monitor resolution */
    width = DisplayWidth(dpy, screen);
    height = DisplayHeight(dpy, screen);
    
    /* Create raw drawing contexts and backbuffers matching visual depth */
    int depth = DefaultDepth(dpy, screen);
    pm_master = XCreatePixmap(dpy, root, width, height, depth);
    pm_back = XCreatePixmap(dpy, root, width, height, depth);
    gc = XCreateGC(dpy, root, 0, NULL);



    /* Initialize and load the core desktop canvas onto the GPU master buffer */
    update_wallpaper(dpy, screen, pm_master, gc, width, height, bg_wallpaper, bg_color);
    last_wallpaper_run = time(NULL);

    /* Register for safe, non-exclusive substructure notifications to detect map/unmap */
    if (smart_sleep)
        XSelectInput(dpy, root, SubstructureNotifyMask);

    /* Core High-Performance Rendering Loop */
    while (running) {
        current_time = time(NULL);
        int updated = 0;
        int currently_obscured = 0;

        /* Evaluate smart occlusion state */
        if (smart_sleep) {
            currently_obscured = is_obscured();
            
            /* If transitioning from covered to visible, force an instant redraw! */
            if (was_obscured && !currently_obscured)
                updated = 1;
            was_obscured = currently_obscured;
        }

        /* Only proceed with rendering checks if background is actually visible */
        if (!currently_obscured) {
            /* Check if the desktop wallpaper requires cycling/refreshing */
            if (current_time / bg_interval > last_wallpaper_run / bg_interval) {
                update_wallpaper(dpy, screen, pm_master, gc, width, height, bg_wallpaper, bg_color);
                last_wallpaper_run = current_time;
                updated = 1;
            }

            /* Check if dynamic widgets require rendering at this timestamp */
            if (current_time / widget_interval > last_widget_run / widget_interval) {
                updated = 1;
            }
        }

        if (updated) {
            /* 1. Copy pristine master wallpaper buffer to backbuffer */
            XCopyArea(dpy, pm_master, pm_back, gc, 0, 0, width, height, 0, 0);

            /* 2. Overlay all active dynamic widgets sequentially */
            for (i = 0; i < LENGTH(components); i++) {
                /* Run component drawer */
                components[i].draw(dpy, screen, pm_back, gc, width, height,
                                   components[i].arg, components[i].x, components[i].y,
                                   components[i].font_size, components[i].color, components[i].alpha);
            }
            
            last_widget_run = current_time;

            /* 3. Perform the Atomic Swap! Set root background instantly */
            XSetWindowBackgroundPixmap(dpy, root, pm_back);
            
            /* 4. Command X server to repaint screen and flush the pipelines */
            XClearWindow(dpy, root);
            XFlush(dpy);
        }

        /* Sleep and Event Processing block */
        int x11_fd = ConnectionNumber(dpy);
        fd_set fds;
        struct timeval tv;
        
        /* Determine optimal sleep duration to maximize battery efficiency */
        current_time = time(NULL);
        time_t next_widget = (current_time / widget_interval + 1) * widget_interval;
        time_t next_bg = (current_time / bg_interval + 1) * bg_interval;
        next_run = next_widget < next_bg ? next_widget : next_bg;

        time_t sleep_secs = next_run - current_time;
        if (sleep_secs <= 0) sleep_secs = 1;

        /* Setup select() waiting structures */
        FD_ZERO(&fds);
        FD_SET(x11_fd, &fds);
        tv.tv_sec = sleep_secs;
        tv.tv_usec = 0;

        /* Perform efficient hardware block until timer OR X11 activity */
        if (XPending(dpy) == 0)
            select(x11_fd + 1, &fds, NULL, NULL, &tv);

        /* Flush/consume all accumulated X11 events to maintain stability */
        while (XPending(dpy)) {
            XEvent ev;
            XNextEvent(dpy, &ev);
        }
    }

    /* Graceful Teardown */
    cleanup();
    return 0;
}
