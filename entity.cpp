#include "entity.hpp"

#include "utils.hpp"

Renderable::Renderable(const Texture2D* texture, Vector2 origin) :
    mTexture(texture),
    mOrigin(origin) {}

void Renderable::tick(double deltaTime) {}

Entity::Entity(
    Vector2 position,
    std::unique_ptr<Renderable> sprite,
    std::unique_ptr<Hitbox> hitbox,
    Vector2 scale
) :
    mSprite(std::move(sprite)),
    mHitbox(std::move(hitbox)),
    mPosition(position),
    mScale(scale) {}

void Entity::tick(double deltaTime) {
  if (mSprite) mSprite->tick(deltaTime);
}

void Entity::render(double deltaTime) {
  if (mSprite) mSprite->render(mPosition, mScale);
}

void drawRectangle(Vector2 topRight, Vector2 wh, Color color) {
  DrawTexturePro(
      gPixelTexture,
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
    Vector2 center, Vector2 wh, float rotationDeg, Color color
) {
  DrawTexturePro(
      gPixelTexture,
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
    std::string_view text, Color color, Vector2 position, float scale
) {
  constexpr int COLS = 32;
  constexpr int ROWS = 3;
  const float cellW = static_cast<float>(gFontTexture.width) / COLS;
  const float cellH = static_cast<float>(gFontTexture.height) / ROWS;

  float cursorX = position.x;
  float cursorY = position.y;
  for (char c : text) {
    if (c == '\n') {
      cursorX = position.x;
      cursorY += cellH * scale;
      continue;
    }
    if (c <= 32 || c > 126) {
      cursorX += cellW * scale;
      continue;
    }
    const int idx = c - 32;
    const int col = idx % COLS;
    const int row = idx / COLS;
    DrawTexturePro(
        gFontTexture,
        Rectangle{
            .x = col * cellW,
            .y = row * cellH,
            .width = cellW,
            .height = cellH,
        },
        Rectangle{
            .x = cursorX,
            .y = cursorY,
            .width = cellW * scale,
            .height = cellH * scale,
        },
        Vector2{.x = 0.0f, .y = 0.0f},
        0.0f,
        color
    );
    cursorX += cellW * scale;
  }
}

bool Entity::isCollidingWith(const Entity& other) const {
  return mHitbox && other.mHitbox &&
         mHitbox->isColliding(mPosition, *other.mHitbox, other.mPosition);
}
