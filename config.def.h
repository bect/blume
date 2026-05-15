/* See LICENSE file for copyright and license details. */

/* Aesthetics tokens matching our Luxury Cafe suite */
static const char col_cocoa[]      = "#2a1718"; /* Unified Dark Cocoa background */
static const char col_terracotta[] = "#b87060"; /* Soothing Matte Terracotta */
static const char col_almond[]     = "#dfcfc7"; /* Soft Almond Cream */

/* 
 * Standardized fallback fonts 
 * (Xft font-strings, applied depending on widget requests)
 */
static const char font_family[] = "JetBrainsMono Nerd Font:style=Medium";

/*
 * Interactive Application Launcher Registry 
 * (Array MUST be terminated with a {NULL, NULL} node!)
 */
static const LauncherApp system_apps[] = {
    /* Icon    Shell Command */
    { "",     "firefox" },
    { "",     "st" },
    { "",     "pcmanfm" },
    { NULL,    NULL }
};

/*
 * Components configuration matrix:
 * { Function, Arguments, Interval(secs), X, Y, Font-Size, Color-Hex, Alpha(0-255) }
 *
 * Smart Coordinates:
 *   - Setting X = -1 will dynamically compute the horizontal center alignment.
 *   - Setting Y = -1 will dynamically compute the vertical center alignment.
 *
 * Alpha Scale:
 *   - 255 = Fully Opaque (Solid)
 *   - 128 = 50% Transparent (Glassmorphism)
 *   - 0   = Fully Invisible
 */
static const Component components[] = {
    /* Function        Arguments             Interval  X    Y    Size  Color            Alpha */
    { draw_wallpaper,  "",                   3600,     0,   0,   0,    col_cocoa,       255 },
    { draw_clock,      "%H:%M",              60,       -1,  -1,  150,  col_terracotta,  255 },
    { draw_calendar,   "%A, %B %d, %Y",      3600,     -1,  680, 32,   col_almond,      180 }, /* 70% Transparent */
    
    /* Interactive Floating App Launcher (Bottom Left: 100, height-150) */
    { draw_launcher,   system_apps,          3600,     100, -1,  48,   col_almond,      200 }, /* 80% Transparent */
    
    /* Luxury Alternative: Sweeping Analog Clock (Radius=120px, Alpha=80%) */
    /* { draw_analog_clock, "seconds",        1,        -1,  -1,  120,  col_terracotta,  200 }, */
};
