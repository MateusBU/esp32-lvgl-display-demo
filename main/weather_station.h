#pragma once
/*
 * weather_station.h
 *
 * Builds and owns all LVGL widgets for the CYD demo screen.
 * Call weather_station_init() once after display_init() to create the UI.
 * Call weather_station_tick(delta_ms) periodically to drive animations.
 */

/**
 * Create all widgets on the active screen.
 * Must be called after display_init() and before display_start().
 */
void weather_station_init(void);

/**
 * Update animated widgets (arc, FPS counter).
 * Call this from the LVGL handler task or any periodic context.
 *
 * @param delta_ms  Milliseconds elapsed since the last call.
 */
void weather_station_tick(uint32_t delta_ms);