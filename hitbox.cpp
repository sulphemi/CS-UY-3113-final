#include "hitbox.hpp"

#include <cmath>

Hitbox::Hitbox(Vector2 offset, HitboxType type) :
    mOffset(offset),
    mType(type) {}

void Hitbox::render(Vector2) const {}

RectangleHitbox::RectangleHitbox(Vector2 dim, Vector2 offset, HitboxType type) :
    Hitbox(offset, type),
    mDim(dim) {}

bool RectangleHitbox::isColliding(
    Vector2 pos, const Hitbox& other, Vector2 otherPos
) const {
  return other.collidesWithShape(otherPos, *this, pos);
}

bool RectangleHitbox::collidesWithShape(
    Vector2 pos, const RectangleHitbox& other, Vector2 otherPos
) const {
  Vector2 myCenter = {.x = pos.x + mOffset.x, .y = pos.y + mOffset.y};
  Vector2 otherCenter = {
      .x = otherPos.x + other.mOffset.x, .y = otherPos.y + other.mOffset.y
  };

  float xDistance =
      std::fabs(myCenter.x - otherCenter.x) - ((mDim.x + other.mDim.x) / 2.0f);
  float yDistance =
      std::fabs(myCenter.y - otherCenter.y) - ((mDim.y + other.mDim.y) / 2.0f);

  return xDistance < 0.0f && yDistance < 0.0f;
}

void RectangleHitbox::render(Vector2 pos) const {
  Color drawColor = WHITE;
  if (mType == ENEMY) {
    drawColor = RED;
  } else if (mType == TRIGGER) {
    drawColor = GREEN;
  } else if (mType == PLAYER) {
    drawColor = BLUE;
  }

  DrawRectangleLines(
      static_cast<int>(std::round(pos.x + mOffset.x - mDim.x / 2.0f)),
      static_cast<int>(std::round(pos.y + mOffset.y - mDim.y / 2.0f)),
      static_cast<int>(mDim.x) + 1,
      static_cast<int>(mDim.y) + 1,
      drawColor
  );
}
