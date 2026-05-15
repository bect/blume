/* See LICENSE file for copyright and license details. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <sys/select.h>

#include "util.h"
#include "drw.h"
#include "components.h"
#include "config.h"

static Display *dpy;
static int screen;
static Window root;
static int width, height;
static Pixmap pm_master = 0;
static Pixmap pm_back = 0;
static GC gc;
static int running = 1;

/* Interactive Component Click Registration Registry */
typedef struct {
    int x, y, w, h;
    char cmd[256];
} ClickRegion;

static ClickRegion click_regions[64];
static int num_regions = 0;

void
register_click_region(int x, int y, int w, int h, const char *cmd)
{
    if (!cmd || num_regions >= LENGTH(click_regions))
        return;
        
    click_regions[num_regions].x = x;
    click_regions[num_regions].y = y;
    click_regions[num_regions].w = w;
    click_regions[num_regions].h = h;
    strncpy(click_regions[num_regions].cmd, cmd, sizeof(click_regions[num_regions].cmd) - 1);
    click_regions[num_regions].cmd[sizeof(click_regions[num_regions].cmd) - 1] = '\0';
    num_regions++;
}

static void
spawn(const char *cmd)
{
    if (fork() == 0) {
        /* Detached double-fork guarantees no zombie processes are left */
        if (fork() == 0) {
            setsid();
            execl("/bin/sh", "sh", "-c", cmd, (char *)NULL);
            exit(EXIT_SUCCESS);
        }
        exit(EXIT_SUCCESS);
    }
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

    /* Capture direct left/right clicks on the blank desktop background */
    XSelectInput(dpy, root, ButtonPressMask);

    /* Perform Initial Clean Sweep (Fill master with background color) */
    Color *bg_color = drw_color_create(dpy, screen, col_cocoa, 255);
    if (bg_color) {
        drw_rect(dpy, pm_master, gc, 0, 0, width, height, bg_color->pixel);
        drw_color_free(dpy, screen, bg_color);
    }

    /* Core High-Performance Event & Rendering Loop */
    while (running) {
        current_time = time(NULL);
        int updated = 0;

        /* A. Handle Pending X11 Input Events (Desktop Clicks!) */
        while (XPending(dpy)) {
            XEvent ev;
            XNextEvent(dpy, &ev);
            
            if (ev.type == ButtonPress && ev.xbutton.button == Button1) {
                /* Iterate hitboxes registered by active visual layout */
                for (int r = 0; r < num_regions; r++) {
                    if (ev.xbutton.x >= click_regions[r].x && 
                        ev.xbutton.x <= click_regions[r].x + click_regions[r].w &&
                        ev.xbutton.y >= click_regions[r].y && 
                        ev.xbutton.y <= click_regions[r].y + click_regions[r].h) {
                        
                        /* MATCH! Ignite application spawn sequence */
                        spawn(click_regions[r].cmd);
                        break;
                    }
                }
            }
        }

        /* B. Check if any components require rendering at this timestamp */
        for (i = 0; i < LENGTH(components); i++) {
            if (current_time - last_runs[i] >= components[i].interval) {
                updated = 1;
                break;
            }
        }

        if (updated) {
            /* Flush interactive hitbox registries prior to dynamic layout recalculation */
            num_regions = 0;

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

        /* C. Determine optimal sleep duration to maximize battery efficiency */
        current_time = time(NULL);
        next_run = current_time + 60; /* Default cap */
        
        for (i = 0; i < LENGTH(components); i++) {
            time_t comp_next = last_runs[i] + components[i].interval;
            if (comp_next < next_run)
                next_run = comp_next;
        }

        time_t sleep_secs = next_run - current_time;
        if (sleep_secs <= 0) sleep_secs = 1;
        
        /* D. High-Performance Kernel Multiplex Sleep */
        /* Suspends Blume until the timer expires OR an X11 click signal interrupts it */
        struct timeval tv;
        tv.tv_sec = sleep_secs;
        tv.tv_usec = 0;
        
        int x11_fd = ConnectionNumber(dpy);
        fd_set in_fds;
        FD_ZERO(&in_fds);
        FD_SET(x11_fd, &in_fds);
        
        select(x11_fd + 1, &in_fds, NULL, NULL, &tv);
    }

    /* Graceful Teardown */
    free(last_runs);
    cleanup();
    return 0;
}
