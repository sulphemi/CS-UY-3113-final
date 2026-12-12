#pragma once
#include <string_view>

#include "raylib.h"

/* @brief linearly interpolate between two colors
 * @param a first color
 * @param b second color
 * @param t interpolation factor (0.0 -> a, 1.0 -> b)
 * @return the interpolated color
 */
Color lerpColor(Color a, Color b, float t);

/* @brief clamp a value to a range
 * @param x value to clamp
 * @param min minimum value
 * @param max maximum value
 * @return clamped value
 */
float clamp(float x, float min, float max);

/* @brief generate a random float in range [min, max]
 * @param min lower bound
 * @param max upper bound
 * @return a random float in range [min, max]
 */
float randf(float min, float max);

// ditto, for int in [min, max]
int randi(int min, int max);

void drawRectangle(
    const Texture2D& pixelTexture, Vector2 topRight, Vector2 wh, Color color
);
void drawRotatedRectangle(
    const Texture2D& pixelTexture,
    Vector2 center,
    Vector2 wh,
    float rotationDeg,
    Color color
);
void drawText(
    const Texture2D& fontTexture,
    std::string_view text,
    Color color,
    Vector2 position = {.x = 0.0f, .y = 0.0f},
    float scale = 1.0f
);
