#pragma once
#include <vector>

#include "raylib.h"

enum HitboxType : unsigned char {
  NONE,
  PLAYER,
  ENEMY,
  PLAYER_ATTACK,
  ENEMY_ATTACK,
  TRIGGER,
  GROUND
};

struct Entity;
struct RectangleHitbox;
struct RotatedRectangleHitbox;

struct Hitbox {
  Vector2 mOffset;
  HitboxType mType;

  Hitbox(Vector2 offset = {.x = 0.0f, .y = 0.0f}, HitboxType type = NONE);
  virtual ~Hitbox() = default;
  virtual bool isColliding(
      Vector2 pos, const Hitbox& other, Vector2 otherPos
  ) const = 0;
  virtual bool collidesWithShape(
      Vector2 pos, const RectangleHitbox& other, Vector2 otherPos
  ) const = 0;
  virtual bool collidesWithShape(
      Vector2 pos, const RotatedRectangleHitbox& other, Vector2 otherPos
  ) const = 0;
  virtual void render(Vector2 pos, const Texture2D& pixelTexture) const;
};

struct RectangleHitbox : public Hitbox {
  Vector2 mDim;

  RectangleHitbox(
      Vector2 dim,
      Vector2 offset = {.x = 0.0f, .y = 0.0f},
      HitboxType type = NONE
  );

  bool isColliding(
      Vector2 pos, const Hitbox& other, Vector2 otherPos
  ) const override;

  bool collidesWithShape(
      Vector2 pos, const RectangleHitbox& other, Vector2 otherPos
  ) const override;

  bool collidesWithShape(
      Vector2 pos, const RotatedRectangleHitbox& other, Vector2 otherPos
  ) const override;

  void render(Vector2 pos, const Texture2D& pixelTexture) const override;
};

struct RotatedRectangleHitbox : public Hitbox {
  Vector2 mDim;
  float mRotation;

  RotatedRectangleHitbox(
      Vector2 dim,
      float rotation = 0.0f,
      Vector2 offset = {.x = 0.0f, .y = 0.0f},
      HitboxType type = NONE
  );

  bool isColliding(
      Vector2 pos, const Hitbox& other, Vector2 otherPos
  ) const override;

  bool collidesWithShape(
      Vector2 pos, const RectangleHitbox& other, Vector2 otherPos
  ) const override;

  bool collidesWithShape(
      Vector2 pos, const RotatedRectangleHitbox& other, Vector2 otherPos
  ) const override;

  void render(Vector2 pos, const Texture2D& pixelTexture) const override;
};

struct Attack : public RectangleHitbox {
  std::vector<const Entity*> mHitEntities;

  Attack(
      Vector2 dim,
      Vector2 offset = {.x = 0.0f, .y = 0.0f},
      HitboxType type = HitboxType::PLAYER_ATTACK
  );

  bool hasHit(const Entity* entity) const;
  void markHit(const Entity* entity);
};
