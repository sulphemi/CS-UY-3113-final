#pragma once
#include <array>
#include <memory>
#include <vector>

#include "entity.hpp"
#include "raylib.h"
#include "renderable.hpp"
#include "variables.hpp"

struct GameContext;

enum PlayerState : unsigned char {
  IDLE,
  RUN,
  RISING,
  FALLING,
  CROUCH_IDLE,
  CROUCH_WALK,
  ATTACK,
  ROLL,
  HURT,
  COUNT
};

struct PlayerAtlas : public Renderable {
  static constexpr int IDLE_FRAMES = 10;
  static constexpr int RUN_FRAMES = 8;
  static constexpr int RISING_FRAMES = 3;
  static constexpr int FALLING_FRAMES = 3;
  static constexpr int CROUCH_IDLE_FRAMES = 10;
  static constexpr int CROUCH_WALK_FRAMES = 10;
  static constexpr int ATTACK_FRAMES = 8;
  static constexpr int ROLL_FRAMES = 7;
  static constexpr int HURT_FRAMES = 4;

  std::array<std::unique_ptr<AnimatedSprite>, PlayerState::COUNT> mSprites;
  PlayerState mCurrentState = PlayerState::IDLE;
  bool mFacingRight = true;
  Color mTint = WHITE;

  PlayerAtlas(
      const Texture2D* idleTexture,
      const Texture2D* runTexture,
      const Texture2D* risingTexture,
      const Texture2D* fallingTexture,
      const Texture2D* crouchIdleTexture,
      const Texture2D* crouchWalkTexture,
      const Texture2D* attackTexture,
      const Texture2D* rollTexture,
      const Texture2D* hurtTexture,
      double fps = 12.0
  );

  void setState(PlayerState state, bool facingRight = true);
  void tick(double deltaTime) override;
  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      bool mirror = false
  ) const override;
};

struct Player : public PhysicsEntity {
  static constexpr float ROLL_SPEED = 100.0f;
  static constexpr float HURT_DURATION = 4.0f / 12.0f;
  static constexpr float HURT_IFRAMES_DURATION = 0.5f;
  static constexpr float JUMP_BUFFER_DURATION = 0.1f;
  static constexpr float ATTACK_BUFFER_DURATION = 0.12f;
  static constexpr float ROLL_BUFFER_DURATION = 0.1f;
  static constexpr int ROLL_DELAY_FRAMES = 2;

  PlayerAtlas* mPlayerAtlas = nullptr;
  bool mFacingRight = true;
  bool mIsSlowWalking = false;
  bool mForceSlowWalk = false;
  bool mInvunerable = false;
  bool mInTrigger = false;

  float mMoveSpeed = 95.0f;
  float mSlowWalkSpeed = 45.0f;
  float mJumpSpeed = -215.0f;
  float mAttackTimer = 0.0f;
  float mAttackDuration = 8.0f / 12.0f;
  float mAttackCooldown = 0.0f;
  float mAttackCooldownDuration = 0.6f;
  bool mAttackHitboxSpawned = false;

  float mRollTimer = 0.0f;
  float mRollDuration = 7.0f / 12.0f;
  float mRollCooldown = 0.0f;
  float mRollCooldownDuration = 0.4f;
  float mJumpBufferTimer = 0.0f;
  float mAttackBufferTimer = 0.0f;
  float mRollBufferTimer = 0.0f;
  int mRollDelayFrames = 0;
  float mHurtTimer = 0.0f;
  float mInvulnerableTimer = 0.0f;

  Player();

  using PhysicsEntity::takeDamage;
  void takeDamage(float knockbackVelocityX);
  void processInput();
  void update(
      float deltaTime, const std::vector<Platform>& platforms, GameContext& ctx
  );
  void updateAnimationState() const;
};

