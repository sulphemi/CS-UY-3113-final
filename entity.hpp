#pragma once
#include <memory>
#include <string_view>
#include <vector>

#include "hitbox.hpp"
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

extern Texture2D gPixelTexture;
extern Texture2D gFontTexture;
void drawRectangle(Vector2 topRight, Vector2 wh, Color color);
void drawRotatedRectangle(
    Vector2 center, Vector2 wh, float rotationDeg, Color color
);
void drawText(
    std::string_view text,
    Color color,
    Vector2 position = {.x = 0.0f, .y = 0.0f},
    float scale = 1.0f
);

struct Renderable {
  const Texture2D* mTexture;
  Vector2 mOrigin;
  Renderable(const Texture2D* texture, Vector2 origin = {.x = 0, .y = 0});
  virtual ~Renderable() = default;
  virtual void render(
      Vector2 renderLocation, Vector2 scale, bool mirror = false
  ) const = 0;
  virtual void tick(double deltaTime);
};

struct Entity;

struct Attack : public RectangleHitbox {
  std::vector<const Entity*> mHitEntities;

  Attack(
      Vector2 dim,
      Vector2 offset = {.x = 0.0f, .y = 0.0f},
      HitboxType type = HitboxType::PLAYER_ATTACK
  ) :
      RectangleHitbox(dim, offset, type) {}

  bool hasHit(const Entity* entity) const {
    for (const Entity* hit : mHitEntities) {
      if (hit == entity) return true;
    }
    return false;
  }

  void markHit(const Entity* entity) { mHitEntities.push_back(entity); }
};

struct Entity {
  std::unique_ptr<Renderable> mSprite;
  std::unique_ptr<Hitbox> mHitbox;
  std::vector<Attack> mAttacks;
  Vector2 mPosition;
  Vector2 mScale;

  Entity(
      Vector2 screenCoords,
      std::unique_ptr<Renderable> sprite = nullptr,
      std::unique_ptr<Hitbox> hitbox = nullptr,
      Vector2 scale = {.x = 1.0f, .y = 1.0f}
  );

  virtual ~Entity() = default;

  virtual void tick(double deltaTime);

  virtual void render(double deltaTime);

  virtual bool isCollidingWith(const Entity& other) const;
};
