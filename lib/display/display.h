#pragma once

#include <Adafruit_GFX.h>

// Glue between a lib/screen canvas and the Waveshare e-paper panel. The only
// board-specific display code outside lib/epaper_driver; swap this for v1.
//
// The vendor driver always sends the whole 200x200 buffer. A partial refresh
// uses the partial waveform, so only pixels that changed actually move.

// Power the panel and do a first full refresh with the canvas.
void display_begin(GFXcanvas1 &canvas);

// Full refresh (about 2 s, flashes). Clears ghosting.
void display_full(GFXcanvas1 &canvas);

// Full refresh for the last image before power off. Leaves the panel's high
// voltage off; display_full leaves it on for partials, and cutting power then
// fades the image. Partials need display_full first.
void display_last(GFXcanvas1 &canvas);

// Partial refresh. Fast, no flash, but ghosting builds up.
void display_partial(GFXcanvas1 &canvas);
