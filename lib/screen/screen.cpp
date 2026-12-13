#include "screen.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

// Print text horizontally centered, with its top edge at y.
static void print_centered(GFXcanvas1 &canvas, const char *text, int16_t y) {
    int16_t tx, ty;
    uint16_t tw, th;
    canvas.getTextBounds(text, 0, 0, &tx, &ty, &tw, &th);
    canvas.setCursor((SCREEN_WIDTH - tw) / 2 - tx, y - ty);
    canvas.print(text);
}

// Numbers use the built-in font too, but "." and ":" get 5 columns instead
// of 6, so "12.4" and "1:07" fit the dashboard corners at 4x. Both glyphs
// only use columns 1-2, which leaves 2 columns of space on either side.
static bool narrow(char c) {
    return c == '.' || c == ':';
}

static int16_t number_width(const char *text, uint8_t size) {
    int16_t w = 0;
    for (const char *c = text; *c; c++) w += (narrow(*c) ? 5 : 6) * size;
    return w > 0 ? w - size : 0;  // no trailing gap after the last character
}

// Print a number with its top edge at y and its left edge at x
static void print_number(GFXcanvas1 &canvas, const char *text, int16_t x, int16_t y,
                         uint8_t size) {
    for (const char *c = text; *c; c++) {
        canvas.drawChar(x, y, *c, SCREEN_BLACK, SCREEN_BLACK, size);
        x += (narrow(*c) ? 5 : 6) * size;
    }
}

// Largest size, up to max_size, at which a number fits in width pixels
static uint8_t fit_number(const char *text, uint8_t max_size, int16_t width = SCREEN_WIDTH - 8) {
    for (uint8_t size = max_size; size > 1; size--) {
        if (number_width(text, size) <= width) return size;
    }
    return 1;
}

static void print_number_centered(GFXcanvas1 &canvas, const char *text, int16_t y, uint8_t size) {
    print_number(canvas, text, (SCREEN_WIDTH - number_width(text, size)) / 2, y, size);
}

// Largest text size, up to max_size, at which text fits in width pixels.
// Built-in font: 6 px per character at size 1, 7 px tall.
static uint8_t fit_size(const char *text, uint8_t max_size, int16_t width = SCREEN_WIDTH - 8) {
    int16_t len = (int16_t)strlen(text);
    for (uint8_t size = max_size; size > 1; size--) {
        if (len * 6 * size - size <= width) return size;
    }
    return 1;
}

// Units under the numbers: 3x, 21 px tall
#define UNIT_SIZE 3

// Black bar along the bottom with the text in white, 2x (14 px tall)
static void draw_status(GFXcanvas1 &canvas, const char *status) {
    if (!*status) return;
    canvas.fillRect(0, SCREEN_HEIGHT - STATUS_HEIGHT, SCREEN_WIDTH, STATUS_HEIGHT, SCREEN_BLACK);
    canvas.setTextColor(SCREEN_WHITE);
    canvas.setTextSize(2);
    print_centered(canvas, status, SCREEN_HEIGHT - STATUS_HEIGHT + 3);
    canvas.setTextColor(SCREEN_BLACK);
}

void screen_draw_page(GFXcanvas1 &canvas, const char *value, const char *unit, bool show_rider,
                      RiderPose pose, uint8_t frame, int16_t rider_x, const char *status) {
    canvas.fillScreen(SCREEN_WHITE);
    canvas.setTextColor(SCREEN_BLACK);
    canvas.setTextWrap(false);
    draw_status(canvas, status);

    if (!show_rider) {
        // Up to 10x: 70 px tall digits, centered in the space above the unit
        uint8_t size = fit_number(value, 10);
        print_number_centered(canvas, value, 75 - 7 * size / 2, size);
        canvas.setTextSize(UNIT_SIZE);
        print_centered(canvas, unit, 128);
        return;
    }

    if (*status) {
        // Room for the bar: up to 6x (42 px) digits, everything 20 px higher.
        // Only rest poses show here (paused), which don't move.
        uint8_t size = fit_number(value, 6);
        print_number_centered(canvas, value, 25 - 7 * size / 2, size);
        canvas.setTextSize(UNIT_SIZE);
        print_centered(canvas, unit, 52);
        screen_draw_rider(canvas, rider_x, RIDER_Y - STATUS_HEIGHT, pose, frame);
        return;
    }

    // Up to 8x: 56 px tall digits, unit just under, rider below that
    uint8_t size = fit_number(value, 8);
    print_number_centered(canvas, value, 36 - 7 * size / 2, size);
    canvas.setTextSize(UNIT_SIZE);
    print_centered(canvas, unit, 70);
    // Climbing rides up the slope: the art's road rises about 1 px per 7
    // to the left; 1 per 8 keeps to the 2x pixel grid. Stays clear of the
    // unit: the box only rises past RIDER_Y - 9 once it's left of the text.
    int16_t y = RIDER_Y;
    if (pose == RIDER_CLIMBING) y -= (RIDER_X - rider_x) / 8;
    screen_draw_rider(canvas, rider_x, y, pose, frame);
}

// Print text with its top edge at y, left-aligned at x or right-aligned to x
static void print_at(GFXcanvas1 &canvas, const char *text, int16_t x, int16_t y, bool right) {
    int16_t tx, ty;
    uint16_t tw, th;
    canvas.getTextBounds(text, 0, 0, &tx, &ty, &tw, &th);
    canvas.setCursor((right ? x - (int16_t)tw : x) - tx, y - ty);
    canvas.print(text);
}

void screen_draw_dashboard(GFXcanvas1 &canvas, const char *main, const char *main_unit,
                           const char *left, const char *left_unit, const char *right,
                           const char *right_unit, const char *status) {
    canvas.fillScreen(SCREEN_WHITE);
    canvas.setTextColor(SCREEN_BLACK);
    canvas.setTextWrap(false);
    draw_status(canvas, status);

    // Corners: up to 4x numbers (28 px tall), each in its half of the width.
    // "12.4" and "1:07" fit at 4x; "10:05" drops to 3x. A thin divider keeps
    // them from reading as one number. 2x units under them.
    const int16_t margin = 4;
    const int16_t half   = SCREEN_WIDTH / 2 - margin - 8;
    canvas.drawFastVLine(SCREEN_WIDTH / 2, margin, 48, SCREEN_BLACK);
    uint8_t ls = fit_number(left, 4, half);
    uint8_t rs = fit_number(right, 4, half);
    print_number(canvas, left, margin, margin, ls);
    print_number(canvas, right, SCREEN_WIDTH - margin - number_width(right, rs), margin, rs);
    canvas.setTextSize(2);
    print_at(canvas, left_unit, margin, margin + 32, false);
    print_at(canvas, right_unit, SCREEN_WIDTH - margin, margin + 32, true);

    // Middle: as big as fits, up to 9x (63 px), centered below the corners.
    // The unit (descenders included) ends at 174, clear of the status bar.
    uint8_t size = fit_number(main, 9);
    print_number_centered(canvas, main, 100 - 7 * size / 2, size);
    canvas.setTextSize(UNIT_SIZE);
    print_centered(canvas, main_unit, 150);
}

void screen_draw_gps_searching(GFXcanvas1 &canvas, bool above_status) {
    // 2 px ring with four ticks out to the edges, like a map's "locating" icon
    const int16_t s  = GPS_ICON_SIZE;
    const int16_t x  = SCREEN_WIDTH - 4 - s;
    const int16_t y  = SCREEN_HEIGHT - 4 - s - (above_status ? STATUS_HEIGHT : 0);
    const int16_t cx = x + s / 2, cy = y + s / 2;
    canvas.fillRect(x, y, s, s, SCREEN_WHITE);
    canvas.drawCircle(cx, cy, 5, SCREEN_BLACK);
    canvas.drawCircle(cx, cy, 4, SCREEN_BLACK);
    canvas.fillRect(cx - 1, y, 2, 4, SCREEN_BLACK);           // top
    canvas.fillRect(cx - 1, y + s - 4, 2, 4, SCREEN_BLACK);   // bottom
    canvas.fillRect(x, cy - 1, 4, 2, SCREEN_BLACK);           // left
    canvas.fillRect(x + s - 4, cy - 1, 4, 2, SCREEN_BLACK);   // right
}

void screen_draw_scene(GFXcanvas1 &canvas, RiderPose pose, uint8_t frame, const char *caption,
                       const char *corner) {
    canvas.fillScreen(SCREEN_WHITE);
    const int16_t scale = 3;
    screen_draw_rider_scaled(canvas, (SCREEN_WIDTH - 48 * scale) / 2, 8, pose, frame, scale);

    canvas.setTextColor(SCREEN_BLACK);
    canvas.setTextWrap(false);
    canvas.setTextSize(fit_size(caption, 2));
    print_centered(canvas, caption, 172);

    // Small text in the top-right corner, clear of the rider art (battery %)
    canvas.setTextSize(2);
    canvas.setCursor(SCREEN_WIDTH - (int16_t)strlen(corner) * 12 - 2, 2);
    canvas.print(corner);
}

void screen_draw_qr(GFXcanvas1 &canvas, const uint8_t *modules, uint8_t size,
                    const char *caption) {
    canvas.fillScreen(SCREEN_WHITE);
    if (size > 0) {
        // Above the caption, with the 4-module white border scanners need
        const int16_t area  = 166;
        int16_t       scale = area / (size + 8);
        int16_t       x0    = (SCREEN_WIDTH - size * scale) / 2;
        int16_t       y0    = (area - size * scale) / 2 + 2;
        for (int16_t y = 0; y < size; y++) {
            for (int16_t x = 0; x < size; x++) {
                if (modules[y * size + x]) {
                    canvas.fillRect(x0 + x * scale, y0 + y * scale, scale, scale, SCREEN_BLACK);
                }
            }
        }
    }

    canvas.setTextColor(SCREEN_BLACK);
    canvas.setTextWrap(false);
    canvas.setTextSize(fit_size(caption, 2));
    print_centered(canvas, caption, 172);
}
