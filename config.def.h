/* See LICENSE file for copyright and license details. */

/* Aesthetics tokens matching our Luxury Cafe suite */
static const char col_cocoa[]      = "#2a1718";   /* Unified Dark Cocoa background */
static const char col_terracotta[] = "#b87060";   /* Soothing Matte Terracotta */
static const char col_almond[]     = "#dfcfc7b3"; /* 70% Transparent Almond Cream (#dfcfc7 + b3) */

/* 
 * Standardized fallback fonts 
 * (Xft font-strings, applied depending on widget requests)
 */
static const char font_family[] = "JetBrainsMono Nerd Font:style=Medium";

/*
 * Components configuration matrix:
 * { Function, Arguments, Interval(secs), X, Y, Font-Size, Color-Hex }
 *
 * Smart Coordinates:
 *   - Setting X = -1 will dynamically compute the horizontal center alignment.
 *   - Setting Y = -1 will dynamically compute the vertical center alignment.
 *
 * Note: If wallpaper fails to load (or is blank), the system natively falls 
 * back to filling the screen with col_cocoa!
 */
static const Component components[] = {
    /* Function        Arguments             Interval  X    Y    Size  Color */
    { draw_wallpaper,  "",                   3600,     0,   0,   0,    col_cocoa },
    { draw_clock,      "%H:%M",              60,       -1,  -1,  150,  col_terracotta },
    { draw_calendar,   "%A, %B %d, %Y",      3600,     -1,  680, 32,   col_almond },
};
