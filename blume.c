/* See LICENSE file for copyright and license details. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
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
    time_t current_time, next_run, last_wallpaper_run = 0;
    
    /* Track the last execution time for each component individually */
    time_t *last_runs = ecalloc(LENGTH(components), sizeof(time_t));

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

    /* Core High-Performance Rendering Loop */
    while (running) {
        current_time = time(NULL);
        int updated = 0;

        /* Check if the desktop wallpaper requires cycling/refreshing */
        if (current_time - last_wallpaper_run >= bg_interval) {
            update_wallpaper(dpy, screen, pm_master, gc, width, height, bg_wallpaper, bg_color);
            last_wallpaper_run = current_time;
            updated = 1;
        }

        /* Check if any components require rendering at this timestamp */
        for (i = 0; i < LENGTH(components); i++) {
            if (current_time - last_runs[i] >= components[i].interval) {
                updated = 1;
                break;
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
                
                /* Mark component as executed at this timestamp */
                last_runs[i] = current_time;
            }

            /* 3. Perform the Atomic Swap! Set root background instantly */
            XSetWindowBackgroundPixmap(dpy, root, pm_back);
            
            /* 4. Command X server to repaint screen and flush the pipelines */
            XClearWindow(dpy, root);
            XFlush(dpy);
        }

        /* Determine optimal sleep duration to maximize battery efficiency */
        current_time = time(NULL);
        next_run = current_time + 60; /* Default cap */
        
        /* Align sleep interval with next wallpaper refresh */
        time_t bg_next = last_wallpaper_run + bg_interval;
        if (bg_next < next_run)
            next_run = bg_next;
        
        for (i = 0; i < LENGTH(components); i++) {
            time_t comp_next = last_runs[i] + components[i].interval;
            if (comp_next < next_run)
                next_run = comp_next;
        }

        time_t sleep_secs = next_run - current_time;
        if (sleep_secs <= 0) sleep_secs = 1;
        
        /* Hardware-level hibernation: 0.0% CPU overhead */
        sleep(sleep_secs);
    }

    /* Graceful Teardown */
    free(last_runs);
    cleanup();
    return 0;
}
