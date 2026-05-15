/* See LICENSE file for copyright and license details. */

/* Aesthetics tokens matching our Luxury Cafe suite */
static const char col_terracotta[] = "#b87060"; /* Soothing Matte Terracotta */
static const char col_almond[]     = "#dfcfc7"; /* Soft Almond Cream */

/* 🎨 Core Background Engine Configuration */
static const char bg_color[]     = "#2a1718"; /* Solid background fallback */
static const char bg_wallpaper[] = "";        /* Filepath OR Directory (Cycles randomized images!) */
static const unsigned int bg_interval = 3600; /* Cycle interval in seconds */

/* ⏳ Dynamic Widget Refresh Rate (Wakeups per second) */
static const unsigned int widget_interval = 60; /* Standard: 60 (Minutely), Sweeping: 1 (Secondly) */

/* 🧠 Smart Logic Toggle */
static const int smart_sleep = 1; /* 1: Sleep if windows are on top (Optimal), 0: Always Draw */

/* 
 * Standardized fallback fonts 
 * (Xft font-strings, applied depending on widget requests)
 */
static const char font_family[] = "JetBrainsMono Nerd Font:style=Medium";

/*
 * Components configuration matrix:
 * { Function, Arguments, X, Y, Font-Size, Color-Hex, Alpha(0-255) }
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
    /* Function        Arguments             X    Y    Size  Color            Alpha */
    { draw_clock,      "%H:%M",              -1,  -1,  150,  col_terracotta,  255 },
    { draw_calendar,   "%A, %B %d, %Y",      -1,  680, 32,   col_almond,      180 }, /* 70% Transparent */
    
    /* Luxury Alternative: Sweeping Analog Clock (Radius=120px, Alpha=80%) */
    /* { draw_analog_clock, "seconds",        -1,  -1,  120,  col_terracotta,  200 }, */
};
