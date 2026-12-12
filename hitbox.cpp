#include "hitbox.hpp"

#include <cmath>
#include <numbers>

#include "utils.hpp"

namespace {

constexpr float DEG_TO_RAD = std::numbers::pi_v<float> / 180.0f;

float dotVec2(Vector2 a, Vector2 b) {
  return a.x * b.x + a.y * b.y;
}

bool obbCollides(
    Vector2 centerA,
    Vector2 dimA,
    float rotDegA,
    Vector2 centerB,
    Vector2 dimB,
    float rotDegB
) {
  const float radA = rotDegA * DEG_TO_RAD;
  const float radB = rotDegB * DEG_TO_RAD;
  const Vector2 uA0 = {.x = std::cos(radA), .y = std::sin(radA)};
  const Vector2 uA1 = {.x = -std::sin(radA), .y = std::cos(radA)};
  const Vector2 uB0 = {.x = std::cos(radB), .y = std::sin(radB)};
  const Vector2 uB1 = {.x = -std::sin(radB), .y = std::cos(radB)};

  const float hxA = dimA.x / 2.0f;
  const float hyA = dimA.y / 2.0f;
  const float hxB = dimB.x / 2.0f;
  const float hyB = dimB.y / 2.0f;

  const Vector2 delta = {
      .x = centerB.x - centerA.x, .y = centerB.y - centerA.y
  };
  const Vector2 axes[4] = {uA0, uA1, uB0, uB1};

  for (Vector2 axis : axes) {
    const float rA = hxA * std::fabs(dotVec2(uA0, axis)) +
                     hyA * std::fabs(dotVec2(uA1, axis));
    const float rB = hxB * std::fabs(dotVec2(uB0, axis)) +
                     hyB * std::fabs(dotVec2(uB1, axis));
    const float dist = std::fabs(dotVec2(delta, axis));
    if (dist >= rA + rB) {
      return false;
    }
  }
  return true;
}

Color hitboxDebugColor(HitboxType type) {
  if (type == ENEMY || type == ENEMY_ATTACK) {
    return RED;
  }
  if (type == TRIGGER) {
    return GREEN;
  }
  if (type == PLAYER) {
    return BLUE;
  }
  return WHITE;
}

}  // namespace

Hitbox::Hitbox(Vector2 offset, HitboxType type) :
    mOffset(offset),
    mType(type) {}

void Hitbox::render(Vector2, const Texture2D&) const {}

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

bool RectangleHitbox::collidesWithShape(
    Vector2 pos, const RotatedRectangleHitbox& other, Vector2 otherPos
) const {
  const Vector2 myCenter = {.x = pos.x + mOffset.x, .y = pos.y + mOffset.y};
  const Vector2 otherCenter = {
      .x = otherPos.x + other.mOffset.x, .y = otherPos.y + other.mOffset.y
  };
  return obbCollides(
      myCenter, mDim, 0.0f, otherCenter, other.mDim, other.mRotation
  );
}

void RectangleHitbox::render(Vector2 pos, const Texture2D&) const {
  const Color drawColor = hitboxDebugColor(mType);

  DrawRectangleLines(
      static_cast<int>(std::round(pos.x + mOffset.x - mDim.x / 2.0f)),
      static_cast<int>(std::round(pos.y + mOffset.y - mDim.y / 2.0f)),
      static_cast<int>(mDim.x) + 1,
      static_cast<int>(mDim.y) + 1,
      drawColor
  );
}

RotatedRectangleHitbox::RotatedRectangleHitbox(
    Vector2 dim, float rotation, Vector2 offset, HitboxType type
) :
    Hitbox(offset, type),
    mDim(dim),
    mRotation(rotation) {}

bool RotatedRectangleHitbox::isColliding(
    Vector2 pos, const Hitbox& other, Vector2 otherPos
) const {
  return other.collidesWithShape(otherPos, *this, pos);
}

bool RotatedRectangleHitbox::collidesWithShape(
    Vector2 pos, const RectangleHitbox& other, Vector2 otherPos
) const {
  const Vector2 myCenter = {.x = pos.x + mOffset.x, .y = pos.y + mOffset.y};
  const Vector2 otherCenter = {
      .x = otherPos.x + other.mOffset.x, .y = otherPos.y + other.mOffset.y
  };
  return obbCollides(myCenter, mDim, mRotation, otherCenter, other.mDim, 0.0f);
}

bool RotatedRectangleHitbox::collidesWithShape(
    Vector2 pos, const RotatedRectangleHitbox& other, Vector2 otherPos
) const {
  const Vector2 myCenter = {.x = pos.x + mOffset.x, .y = pos.y + mOffset.y};
  const Vector2 otherCenter = {
      .x = otherPos.x + other.mOffset.x, .y = otherPos.y + other.mOffset.y
  };
  return obbCollides(
      myCenter, mDim, mRotation, otherCenter, other.mDim, other.mRotation
  );
}

void RotatedRectangleHitbox::render(
    Vector2 pos, const Texture2D& pixelTexture
) const {
  const Color drawColor = hitboxDebugColor(mType);
  const Vector2 center = {.x = pos.x + mOffset.x, .y = pos.y + mOffset.y};
  const float rad = mRotation * DEG_TO_RAD;
  const Vector2 u0 = {.x = std::cos(rad), .y = std::sin(rad)};
  const Vector2 u1 = {.x = -std::sin(rad), .y = std::cos(rad)};
  const float hx = mDim.x / 2.0f;
  const float hy = mDim.y / 2.0f;

  drawRotatedRectangle(
      pixelTexture,
      {.x = center.x - u1.x * hy, .y = center.y - u1.y * hy},
      {.x = mDim.x, .y = 1.0f},
      mRotation,
      drawColor
  );
  drawRotatedRectangle(
      pixelTexture,
      {.x = center.x + u1.x * hy, .y = center.y + u1.y * hy},
      {.x = mDim.x, .y = 1.0f},
      mRotation,
      drawColor
  );
  drawRotatedRectangle(
      pixelTexture,
      {.x = center.x - u0.x * hx, .y = center.y - u0.y * hx},
      {.x = 1.0f, .y = mDim.y},
      mRotation,
      drawColor
  );
  drawRotatedRectangle(
      pixelTexture,
      {.x = center.x + u0.x * hx, .y = center.y + u0.y * hx},
      {.x = 1.0f, .y = mDim.y},
      mRotation,
      drawColor
  );
}

Attack::Attack(Vector2 dim, Vector2 offset, HitboxType type) :
    RectangleHitbox(dim, offset, type) {}

bool Attack::hasHit(const Entity* entity) const {
  for (const Entity* hit : mHitEntities) {
    if (hit == entity) return true;
  }
  return false;
}

void Attack::markHit(const Entity* entity) {
  mHitEntities.push_back(entity);
}
