#pragma once
#include <functional>
#include <memory>
#include <vector>

#include "hitbox.hpp"
#include "raylib.h"
#include "renderable.hpp"

struct GameContext;
struct Scene;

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
  virtual void render(double deltaTime, const GameContext& ctx);
  virtual bool isCollidingWith(const Entity& other) const;
};

struct Platform {
  Vector2 mPosition;
  RectangleHitbox mHitbox;

  Platform(Vector2 position, Vector2 dim);
};

struct PhysicsEntity : public Entity {
  static constexpr float KNOCKBACK_DECAY = 600.0f;

  Vector2 mVelocity = {.x = 0.0f, .y = 0.0f};
  float mKnockbackVelocityX = 0.0f;
  float mExternalVelocityX = 0.0f;
  bool mIsGrounded = false;
  bool mHasGroundBounds = false;
  float mGroundLeft = 0.0f;
  float mGroundRight = 0.0f;
  float mGravity = 540.0f;
  int mHp = 1;
  int mMaxHp = 1;

  using Entity::Entity;

  virtual bool takeDamage(int amount = 1);
  virtual void onHit(float knockbackDir, GameContext& ctx);
  const RectangleHitbox* getHitbox() const;
  void checkCollisionY(const std::vector<Platform>& platforms);
  void checkCollisionX(const std::vector<Platform>& platforms);
  void applyKnockback(float velocityX);
  void updatePhysics(float deltaTime, const std::vector<Platform>& platforms);
  virtual void updateBehavior(
      float /*deltaTime*/, Vector2 /*playerPos*/, GameContext& /*ctx*/
  ) {}
};

struct Goal : public Entity {
  Scene* mNextScene;
  const Sound* mSound;

  Goal(
      Vector2 position,
      Scene* nextScene,
      std::unique_ptr<Renderable> sprite,
      std::unique_ptr<Hitbox> hitbox = nullptr,
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      const Sound* sound = nullptr
  );

  void trigger(GameContext& ctx) const;
};

struct Interactable : public Entity {
  std::function<void()> mOnInteract;
  bool mPlayerInRange = false;
  bool mEnabled = true;

  Interactable(
      Vector2 position,
      std::unique_ptr<Renderable> sprite,
      std::unique_ptr<Hitbox> hitbox,
      std::function<void()> onInteract
  );

  void checkInteraction(const Entity& player, const GameContext& ctx);
  void render(double deltaTime, const GameContext& ctx) override;
};
