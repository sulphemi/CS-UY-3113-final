#include "utils.hpp"

#include <cmath>
#include <cstdlib>

#include "variables.hpp"

Color lerpColor(Color a, Color b, float t) {
  return Color{
      .r = static_cast<unsigned char>(a.r + (b.r - a.r) * t),
      .g = static_cast<unsigned char>(a.g + (b.g - a.g) * t),
      .b = static_cast<unsigned char>(a.b + (b.b - a.b) * t),
      .a = static_cast<unsigned char>(a.a + (b.a - a.a) * t),
  };
}

float clamp(float x, float min, float max) {
  return std::fmax(min, std::fmin(max, x));
}

float randf(float min, float max) {
  float rand01 = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
  return rand01 * (max - min) + min;
}

int randi(int min, int max) {
  return std::rand() % (max - min + 1) + min;
}

void drawRectangle(
    const Texture2D& pixelTexture, Vector2 topRight, Vector2 wh, Color color
) {
  DrawTexturePro(
      pixelTexture,
      Rectangle{.x = 0.0f, .y = 0.0f, .width = 1.0f, .height = 1.0f},
      Rectangle{
          .x = topRight.x - wh.x,
          .y = topRight.y,
          .width = wh.x,
          .height = wh.y,
      },
      Vector2{.x = 0.0f, .y = 0.0f},
      0.0f,
      color
  );
}

void drawRotatedRectangle(
    const Texture2D& pixelTexture,
    Vector2 center,
    Vector2 wh,
    float rotationDeg,
    Color color
) {
  DrawTexturePro(
      pixelTexture,
      Rectangle{.x = 0.0f, .y = 0.0f, .width = 1.0f, .height = 1.0f},
      Rectangle{
          .x = center.x,
          .y = center.y,
          .width = wh.x,
          .height = wh.y,
      },
      Vector2{.x = wh.x / 2.0f, .y = wh.y / 2.0f},
      rotationDeg,
      color
  );
}

void drawText(
    const Texture2D& fontTexture,
    std::string_view text,
    Color color,
    Vector2 position,
    float scale
) {
  constexpr int COLS = 32;
  constexpr int ROWS = 3;
  const float effectiveScale = scale * SCREEN_SCALE;
  const float cellW = static_cast<float>(fontTexture.width) / COLS;
  const float cellH = static_cast<float>(fontTexture.height) / ROWS;

  float cursorX = position.x;
  float cursorY = position.y;
  for (char c : text) {
    if (c == '\n') {
      cursorX = position.x;
      cursorY += cellH * effectiveScale;
      continue;
    }
    if (c <= 32 || c > 126) {
      cursorX += cellW * effectiveScale;
      continue;
    }
    const int idx = c - 32;
    const int col = idx % COLS;
    const int row = idx / COLS;
    DrawTexturePro(
        fontTexture,
        Rectangle{
            .x = col * cellW,
            .y = row * cellH,
            .width = cellW,
            .height = cellH,
        },
        Rectangle{
            .x = cursorX,
            .y = cursorY,
            .width = cellW * effectiveScale,
            .height = cellH * effectiveScale,
        },
        Vector2{.x = 0.0f, .y = 0.0f},
        0.0f,
        color
    );
    cursorX += cellW * effectiveScale;
  }
}
