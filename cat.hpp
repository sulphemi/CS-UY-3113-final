#pragma once

#include <array>
#include <cmath>
#include <functional>
#include <numbers>
#include <print>
#include <unordered_map>
#include <utility>
#include <vector>

#include "entity.hpp"
#include "raylib.h"
#include "scene.hpp"
#include "variables.hpp"

extern const int SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_SCALE;

struct StaticSprite : public Renderable {
  StaticSprite(
      const Texture2D* texture, Vector2 origin = {.x = 0.0f, .y = 0.0f}
  ) :
      Renderable(texture, origin) {}

  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      bool mirror = false
  ) const override {
    float textureWidth = static_cast<float>(mTexture->width);
    float textureHeight = static_cast<float>(mTexture->height);

    DrawTexturePro(
        *mTexture,
        Rectangle{
            .x = 0.0f,
            .y = 0.0f,
            .width = mirror ? -textureWidth : textureWidth,
            .height = textureHeight
        },
        Rectangle{
            .x = renderLocation.x,
            .y = renderLocation.y,
            .width = textureWidth * scale.x * SCREEN_SCALE,
            .height = textureHeight * scale.y * SCREEN_SCALE,
        },
        mOrigin,
        0.0f,
        WHITE
    );
  }
};

struct HealthBar : public Renderable {
  int mMaxLives;
  int mLives;

  HealthBar(
      const Texture2D* texture,
      int maxLives = 3,
      Vector2 origin = {.x = 0.0f, .y = 0.0f}
  ) :
      Renderable(texture, origin),
      mMaxLives(maxLives),
      mLives(maxLives) {}

  void setState(int lives) {
    if (lives < 0) {
      mLives = 0;
    } else if (lives > mMaxLives) {
      mLives = mMaxLives;
    } else {
      mLives = lives;
    }
  }

  void tick(double /*deltaTime*/) override {}

  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      bool mirror = false
  ) const override {
    if (mTexture == nullptr) return;
    const float frameWidth = static_cast<float>(mTexture->width);
    const float frameHeight = static_cast<float>(mTexture->height) /
                              static_cast<float>(mMaxLives + 1);
    const int row = mMaxLives - mLives;

    DrawTexturePro(
        *mTexture,
        Rectangle{
            .x = 0.0f,
            .y = static_cast<float>(row) * frameHeight,
            .width = mirror ? -frameWidth : frameWidth,
            .height = frameHeight
        },
        Rectangle{
            .x = renderLocation.x,
            .y = renderLocation.y,
            .width = frameWidth * scale.x,
            .height = frameHeight * scale.y
        },
        mOrigin,
        0.0f,
        WHITE
    );
  }
};

struct FloatingSprite : public Renderable {
  float mAmplitude;
  float mFrequency;
  double mElapsed = 0.0;

  FloatingSprite(
      const Texture2D* texture,
      float amplitude = 1.0f,
      float frequency = 2.0f,
      Vector2 origin = {.x = 0.0f, .y = 0.0f}
  ) :
      Renderable(texture, origin),
      mAmplitude(amplitude),
      mFrequency(frequency) {}

  void tick(double deltaTime) override { mElapsed += deltaTime; }

  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      bool mirror = false
  ) const override {
    float textureWidth = static_cast<float>(mTexture->width);
    float textureHeight = static_cast<float>(mTexture->height);
    float yOffset =
        mAmplitude * std::sin(mFrequency * static_cast<float>(mElapsed)) - 2.0f;

    DrawTexturePro(
        *mTexture,
        Rectangle{
            .x = 0.0f,
            .y = 0.0f,
            .width = mirror ? -textureWidth : textureWidth,
            .height = textureHeight
        },
        Rectangle{
            .x = renderLocation.x,
            .y = renderLocation.y + yOffset,
            .width = textureWidth * scale.x,
            .height = textureHeight * scale.y,
        },
        mOrigin,
        0.0f,
        WHITE
    );
  }
};

struct AnimatedSprite : public Renderable {
  int mTotalFrames;
  int mCurrentFrame = 0;
  double mFrameDuration;
  double mElapsedTime = 0.0;
  bool mLoop;

  AnimatedSprite(
      const Texture2D* texture,
      int totalFrames,
      double fps = 12.0,
      bool loop = true,
      Vector2 origin = {.x = 0.0f, .y = 0.0f}
  ) :
      Renderable(texture, origin),
      mTotalFrames(totalFrames),
      mFrameDuration(fps > 0.0 ? 1.0 / fps : 0.0),
      mLoop(loop) {}

  void tick(double deltaTime) override {
    if (mTotalFrames <= 1 || mFrameDuration <= 0.0) {
      return;
    }

    mElapsedTime += deltaTime;
    while (mElapsedTime >= mFrameDuration) {
      mElapsedTime -= mFrameDuration;
      if (mCurrentFrame + 1 < mTotalFrames) {
        mCurrentFrame++;
      } else if (mLoop) {
        mCurrentFrame = 0;
      } else {
        // not looping, stay on frame
        mElapsedTime = 0.0;
        break;
      }
    }
  }

  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      bool mirror = false
  ) const override {
    float frameWidth = static_cast<float>(mTexture->width) / mTotalFrames;
    float frameHeight = static_cast<float>(mTexture->height);

    DrawTexturePro(
        *mTexture,
        Rectangle{
            .x = mCurrentFrame * frameWidth,
            .y = 0.0f,
            .width = mirror ? -frameWidth : frameWidth,
            .height = frameHeight,
        },
        Rectangle{
            .x = renderLocation.x,
            .y = renderLocation.y,
            .width = frameWidth * scale.x,
            .height = frameHeight * scale.y,
        },
        mOrigin,
        0.0f,
        WHITE
    );
  }
};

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
  ) :
      Renderable(idleTexture) {
    mSprites[PlayerState::IDLE] =
        std::make_unique<AnimatedSprite>(idleTexture, IDLE_FRAMES, fps);
    mSprites[PlayerState::RUN] =
        std::make_unique<AnimatedSprite>(runTexture, RUN_FRAMES, fps);
    mSprites[PlayerState::RISING] = std::make_unique<AnimatedSprite>(
        risingTexture, RISING_FRAMES, fps, false
    );
    mSprites[PlayerState::FALLING] = std::make_unique<AnimatedSprite>(
        fallingTexture, FALLING_FRAMES, fps, false
    );
    mSprites[PlayerState::CROUCH_IDLE] = std::make_unique<AnimatedSprite>(
        crouchIdleTexture, CROUCH_IDLE_FRAMES, fps
    );
    mSprites[PlayerState::CROUCH_WALK] = std::make_unique<AnimatedSprite>(
        crouchWalkTexture, CROUCH_WALK_FRAMES, fps
    );
    mSprites[PlayerState::ATTACK] = std::make_unique<AnimatedSprite>(
        attackTexture, ATTACK_FRAMES, fps, false, Vector2{.x = 8.0f, .y = 8.0f}
    );
    mSprites[PlayerState::ROLL] =
        std::make_unique<AnimatedSprite>(rollTexture, ROLL_FRAMES, fps, false);
    mSprites[PlayerState::HURT] =
        std::make_unique<AnimatedSprite>(hurtTexture, HURT_FRAMES, fps, false);
  }

  void setState(PlayerState state, bool facingRight = true) {
    mFacingRight = facingRight;
    if (mCurrentState != state) {
      mCurrentState = state;
      AnimatedSprite* sprite = mSprites[state].get();
      if (sprite != nullptr) {
        sprite->mCurrentFrame = 0;
        sprite->mElapsedTime = 0.0;
      }
    }
  }

  void tick(double deltaTime) override {
    AnimatedSprite* sprite = mSprites[mCurrentState].get();
    if (sprite != nullptr) {
      sprite->tick(deltaTime);
    }
  }

  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      bool mirror = false
  ) const override {
    const AnimatedSprite* sprite = mSprites[mCurrentState].get();
    if (sprite == nullptr) return;
    sprite->render(renderLocation, scale, mirror || !mFacingRight);
  }
};

struct Platform {
  Vector2 mPosition;
  RectangleHitbox mHitbox;

  Platform(Vector2 position, Vector2 dim) :
      mPosition(position),
      mHitbox(dim) {}
};

extern Sound gHitSound;
extern Sound gAirSwingSound;
extern Sound gHurtSound;
extern Sound gSwordSwingSound;
extern Sound gSwordClashSound;

struct PhysicsEntity : public Entity {
  static constexpr float KNOCKBACK_DECAY = 600.0f;

  Vector2 mVelocity = {.x = 0.0f, .y = 0.0f};
  float mKnockbackVelocityX = 0.0f;
  float mExternalVelocityX = 0.0f;
  bool mIsGrounded = false;
  float mGravity = 540.0f;
  int mHp = 1;
  int mMaxHp = 1;

  using Entity::Entity;

  virtual bool takeDamage(int amount = 1) {
    mHp -= amount;
    if (mHp < 0) mHp = 0;
    return mHp <= 0;
  }

  virtual void onHit(float knockbackDir) {
    PlaySound(gHitSound);
    applyKnockback(knockbackDir * 120.0f);
  }

  const RectangleHitbox* getHitbox() const {
    return static_cast<const RectangleHitbox*>(mHitbox.get());
  }

  void checkCollisionY(const std::vector<Platform>& platforms) {
    const RectangleHitbox* hitbox = getHitbox();
    if (!hitbox) return;
    const float halfH = hitbox->mDim.y / 2.0f;

    for (const Platform& platform : platforms) {
      if (hitbox->isColliding(
              mPosition, platform.mHitbox, platform.mPosition
          )) {
        if (mVelocity.y > 0.0f) {
          const float platformTop = platform.mPosition.y +
                                    platform.mHitbox.mOffset.y -
                                    platform.mHitbox.mDim.y / 2.0f;
          mPosition.y = platformTop - hitbox->mOffset.y - halfH;
          mVelocity.y = 0.0f;
          mIsGrounded = true;
        } else if (mVelocity.y < 0.0f) {
          const float platformBottom = platform.mPosition.y +
                                       platform.mHitbox.mOffset.y +
                                       platform.mHitbox.mDim.y / 2.0f;
          mPosition.y = platformBottom - hitbox->mOffset.y + halfH;
          mVelocity.y = 0.0f;
        }
      }
    }
  }

  void checkCollisionX(const std::vector<Platform>& platforms) {
    const RectangleHitbox* hitbox = getHitbox();
    if (!hitbox) return;
    const float halfW = hitbox->mDim.x / 2.0f;
    const float totalVelX =
        mVelocity.x + mKnockbackVelocityX + mExternalVelocityX;

    for (const Platform& platform : platforms) {
      if (hitbox->isColliding(
              mPosition, platform.mHitbox, platform.mPosition
          )) {
        if (totalVelX > 0.0f) {
          const float platformLeft = platform.mPosition.x +
                                     platform.mHitbox.mOffset.x -
                                     platform.mHitbox.mDim.x / 2.0f;
          mPosition.x = platformLeft - hitbox->mOffset.x - halfW;
          if (mVelocity.x > 0.0f) mVelocity.x = 0.0f;
          if (mKnockbackVelocityX > 0.0f) mKnockbackVelocityX = 0.0f;
        } else if (totalVelX < 0.0f) {
          const float platformRight = platform.mPosition.x +
                                      platform.mHitbox.mOffset.x +
                                      platform.mHitbox.mDim.x / 2.0f;
          mPosition.x = platformRight - hitbox->mOffset.x + halfW;
          if (mVelocity.x < 0.0f) mVelocity.x = 0.0f;
          if (mKnockbackVelocityX < 0.0f) mKnockbackVelocityX = 0.0f;
        }
      }
    }
  }

  void applyKnockback(float velocityX) { mKnockbackVelocityX = velocityX; }

  void updatePhysics(float deltaTime, const std::vector<Platform>& platforms) {
    mIsGrounded = false;
    mVelocity.y += mGravity * deltaTime;

    mPosition.y += mVelocity.y * deltaTime;
    checkCollisionY(platforms);

    mPosition.x +=
        (mVelocity.x + mKnockbackVelocityX + mExternalVelocityX) * deltaTime;
    checkCollisionX(platforms);

    if (mKnockbackVelocityX > 0.0f) {
      mKnockbackVelocityX -= KNOCKBACK_DECAY * deltaTime;
      if (mKnockbackVelocityX < 0.0f) mKnockbackVelocityX = 0.0f;
    } else if (mKnockbackVelocityX < 0.0f) {
      mKnockbackVelocityX += KNOCKBACK_DECAY * deltaTime;
      if (mKnockbackVelocityX > 0.0f) mKnockbackVelocityX = 0.0f;
    }
  }

  virtual void updateBehavior(float /*deltaTime*/, Vector2 /*playerPos*/) {}
};

struct Player : public PhysicsEntity {
  PlayerAtlas* mPlayerAtlas = nullptr;
  bool mFacingRight = true;
  bool mIsSlowWalking = false;
  bool mForceSlowWalk = false;
  bool mInvunerable = false;
  bool mInTrigger = false;

  static constexpr float ROLL_SPEED = 100.0f;

  float mMoveSpeed = 95.0f;
  float mSlowWalkSpeed = 45.0f;
  float mJumpSpeed = -215.0f;
  float mAttackTimer = 0.0f;
  float mAttackDuration = 8.0f / 12.0f;
  float mAttackCooldown = 0.0f;
  float mAttackCooldownDuration = 0.6f;
  bool mAttackHitboxSpawned = false;
  static constexpr float HURT_DURATION = 4.0f / 12.0f;
  static constexpr float HURT_IFRAMES_DURATION = 0.5f;

  float mRollTimer = 0.0f;
  float mRollDuration = 7.0f / 12.0f;
  float mRollCooldown = 0.0f;
  float mRollCooldownDuration = 0.4f;
  float mHurtTimer = 0.0f;
  float mInvulnerableTimer = 0.0f;

  Player() :
      PhysicsEntity(
          {.x = 0.0f, .y = 0.0f},
          nullptr,
          std::make_unique<RectangleHitbox>(
              Vector2{.x = 10.0f, .y = 22.0f},
              Vector2{.x = 7.0f, .y = 8.0f},
              PLAYER
          )
      ) {
    mMaxHp = PLAYER_MAX_HP;
    mHp = mMaxHp;
  }

  using PhysicsEntity::takeDamage;

  void takeDamage(float knockbackVelocityX) {
    mAttackTimer = 0.0f;
    mAttackHitboxSpawned = false;
    mAttacks.clear();
    mRollTimer = 0.0f;
    mVelocity.x = 0.0f;
    mHurtTimer = HURT_DURATION;
    mInvunerable = true;
    mInvulnerableTimer = HURT_IFRAMES_DURATION;
    applyKnockback(knockbackVelocityX);
    if (mPlayerAtlas && mPlayerAtlas->mSprites[PlayerState::HURT]) {
      mPlayerAtlas->mSprites[PlayerState::HURT]->mCurrentFrame = 0;
      mPlayerAtlas->mSprites[PlayerState::HURT]->mElapsedTime = 0.0;
    }
  }

  void processInput() {
    if (mHurtTimer > 0.0f) {
      mVelocity.x = 0.0f;
      return;
    }
    if (IsKeyPressed(KEY_C) && mRollCooldown <= 0.0f && mRollTimer <= 0.0f &&
        mIsGrounded) {
      if (IsKeyDown(KEY_LEFT) && !IsKeyDown(KEY_RIGHT)) {
        mFacingRight = false;
      } else if (IsKeyDown(KEY_RIGHT) && !IsKeyDown(KEY_LEFT)) {
        mFacingRight = true;
      }
      mRollTimer = mRollDuration;
      mRollCooldown = mRollCooldownDuration;
      mInvunerable = true;
      mAttackTimer = 0.0f;
      mAttackHitboxSpawned = false;
      mAttacks.clear();
    }

    if (mRollTimer > 0.0f) {
      mVelocity.x = (mFacingRight ? 1.0f : -1.0f) * ROLL_SPEED;
      return;
    }

    if (mAttackTimer > 0.0f) {
      mVelocity.x = 0.0f;
      return;
    }

    float moveDir = 0.0f;
    if (IsKeyDown(KEY_LEFT)) {
      moveDir -= 1.0f;
      mFacingRight = false;
    }
    if (IsKeyDown(KEY_RIGHT)) {
      moveDir += 1.0f;
      mFacingRight = true;
    }
    if (mForceSlowWalk) {
      mIsSlowWalking = true;
    }

    const float speed = mIsSlowWalking ? mSlowWalkSpeed : mMoveSpeed;
    mVelocity.x = moveDir * speed;

    if ((IsKeyPressed(KEY_Z) && mIsGrounded && !mInTrigger)) {
      mVelocity.y = mJumpSpeed;
      mIsGrounded = false;
    }

    if (IsKeyPressed(KEY_X) && mAttackCooldown <= 0.0f) {
      mAttackTimer = mAttackDuration;
      mAttackCooldown = mAttackCooldownDuration;
      mAttackHitboxSpawned = false;
      if (mPlayerAtlas && mPlayerAtlas->mSprites[PlayerState::ATTACK]) {
        mPlayerAtlas->mSprites[PlayerState::ATTACK]->mCurrentFrame = 0;
        mPlayerAtlas->mSprites[PlayerState::ATTACK]->mElapsedTime = 0.0;
      }
    }

    // TODO: temporary, remove later
    if (!mForceSlowWalk && IsKeyPressed(KEY_SPACE)) {
      mIsSlowWalking = !mIsSlowWalking;
    }
  }

  void update(float deltaTime, const std::vector<Platform>& platforms) {
    if (mAttackTimer > 0.0f) {
      mAttackTimer -= deltaTime;
      if (mAttackTimer < 0.0f) mAttackTimer = 0.0f;
      if (mPlayerAtlas && mPlayerAtlas->mSprites[PlayerState::ATTACK]) {
        const int frame =
            mPlayerAtlas->mSprites[PlayerState::ATTACK]->mCurrentFrame;
        if (!mAttackHitboxSpawned && frame >= 3) {
          mAttackHitboxSpawned = true;
          PlaySound(gAirSwingSound);
          mAttacks.clear();
          mAttacks.emplace_back(
              Vector2{.x = 36.0f, .y = 20.0f},
              Vector2{.x = mFacingRight ? 20.0f : -6.0f, .y = 6.0f},
              HitboxType::PLAYER_ATTACK
          );
        }
        if (frame > 6 || mAttackTimer <= 0.0f) {
          mAttacks.clear();
        }
      }
    }
    if (mAttackCooldown > 0.0f) {
      mAttackCooldown -= deltaTime;
      if (mAttackCooldown < 0.0f) mAttackCooldown = 0.0f;
    }
    if (mHurtTimer > 0.0f) {
      mHurtTimer -= deltaTime;
      if (mHurtTimer < 0.0f) mHurtTimer = 0.0f;
    }
    if (mInvulnerableTimer > 0.0f) {
      mInvulnerableTimer -= deltaTime;
      if (mInvulnerableTimer <= 0.0f) {
        mInvulnerableTimer = 0.0f;
        if (mRollTimer <= 0.0f) {
          mInvunerable = false;
        }
      }
    }
    if (mRollTimer > 0.0f) {
      mRollTimer -= deltaTime;
      if (mRollTimer <= 0.0f) {
        mRollTimer = 0.0f;
        if (mInvulnerableTimer <= 0.0f) {
          mInvunerable = false;
        }
      }
    }
    if (mRollCooldown > 0.0f) {
      mRollCooldown -= deltaTime;
      if (mRollCooldown < 0.0f) mRollCooldown = 0.0f;
    }

    updatePhysics(deltaTime, platforms);
  }

  void updateAnimationState() const {
    if (!mPlayerAtlas) return;
    if (mHurtTimer > 0.0f) {
      mPlayerAtlas->setState(PlayerState::HURT, mFacingRight);
    } else if (mRollTimer > 0.0f) {
      mPlayerAtlas->setState(PlayerState::ROLL, mFacingRight);
    } else if (mAttackTimer > 0.0f) {
      mPlayerAtlas->setState(PlayerState::ATTACK, mFacingRight);
    } else if (!mIsGrounded) {
      if (mVelocity.y < 0.0f) {
        mPlayerAtlas->setState(PlayerState::RISING, mFacingRight);
      } else {
        mPlayerAtlas->setState(PlayerState::FALLING, mFacingRight);
      }
    } else if (mIsSlowWalking) {
      if (mVelocity.x != 0.0f) {
        mPlayerAtlas->setState(PlayerState::CROUCH_WALK, mFacingRight);
      } else {
        mPlayerAtlas->setState(PlayerState::CROUCH_IDLE, mFacingRight);
      }
    } else if (mVelocity.x != 0.0f) {
      mPlayerAtlas->setState(PlayerState::RUN, mFacingRight);
    } else {
      mPlayerAtlas->setState(PlayerState::IDLE, mFacingRight);
    }
  }
};

extern std::unique_ptr<PlayerAtlas> gCatAtlas;

enum BossState : unsigned char {
  BOSS_IDLE,
  BOSS_WALK,
  BOSS_RUN,
  BOSS_DASH,
  BOSS_ATTACK1,
  BOSS_ATTACK2,
  BOSS_ATTACK3,
  BOSS_BLOCK,
  BOSS_COUNT
};

struct BossAtlas : public Renderable {
  static constexpr int IDLE_FRAMES = 10;
  static constexpr int WALK_FRAMES = 12;
  static constexpr int RUN_FRAMES = 16;
  static constexpr int DASH_FRAMES = 8;
  static constexpr int ATTACK1_FRAMES = 7;
  static constexpr int ATTACK2_FRAMES = 7;
  static constexpr int ATTACK3_FRAMES = 6;
  static constexpr int BLOCK_FRAMES = 6;

  std::array<std::unique_ptr<AnimatedSprite>, BossState::BOSS_COUNT> mSprites;
  BossState mCurrentState = BossState::BOSS_IDLE;
  bool mFacingRight = false;

  BossAtlas(
      const Texture2D* idleTexture,
      const Texture2D* walkTexture,
      const Texture2D* runTexture,
      const Texture2D* dashTexture,
      const Texture2D* attack1Texture,
      const Texture2D* attack2Texture,
      const Texture2D* attack3Texture,
      const Texture2D* blockTexture,
      double fps = 12.0
  ) :
      Renderable(idleTexture) {
    mSprites[BossState::BOSS_IDLE] = std::make_unique<AnimatedSprite>(
        idleTexture, IDLE_FRAMES, fps, true, Vector2{.x = 0.0f, .y = 32.0f}
    );
    mSprites[BossState::BOSS_WALK] = std::make_unique<AnimatedSprite>(
        walkTexture, WALK_FRAMES, fps, true, Vector2{.x = 0.0f, .y = 32.0f}
    );
    mSprites[BossState::BOSS_RUN] = std::make_unique<AnimatedSprite>(
        runTexture, RUN_FRAMES, fps, true, Vector2{.x = 0.0f, .y = 32.0f}
    );
    mSprites[BossState::BOSS_DASH] = std::make_unique<AnimatedSprite>(
        dashTexture, DASH_FRAMES, fps, false, Vector2{.x = 0.0f, .y = 32.0f}
    );
    mSprites[BossState::BOSS_ATTACK1] = std::make_unique<AnimatedSprite>(
        attack1Texture,
        ATTACK1_FRAMES,
        fps,
        false,
        Vector2{.x = 0.0f, .y = 32.0f}
    );
    mSprites[BossState::BOSS_ATTACK2] = std::make_unique<AnimatedSprite>(
        attack2Texture,
        ATTACK2_FRAMES,
        fps,
        false,
        Vector2{.x = 0.0f, .y = 32.0f}
    );
    mSprites[BossState::BOSS_ATTACK3] = std::make_unique<AnimatedSprite>(
        attack3Texture,
        ATTACK3_FRAMES,
        fps,
        false,
        Vector2{.x = 0.0f, .y = 32.0f}
    );
    mSprites[BossState::BOSS_BLOCK] = std::make_unique<AnimatedSprite>(
        blockTexture, BLOCK_FRAMES, fps, false, Vector2{.x = 0.0f, .y = 32.0f}
    );
  }

  void setState(BossState state, bool facingRight = false) {
    mFacingRight = facingRight;
    if (mCurrentState != state) {
      mCurrentState = state;
      AnimatedSprite* sprite = mSprites[state].get();
      if (sprite) {
        sprite->mCurrentFrame = 0;
        sprite->mElapsedTime = 0.0;
      }
    }
  }

  void tick(double deltaTime) override {
    AnimatedSprite* sprite = mSprites[mCurrentState].get();
    if (sprite) {
      sprite->tick(deltaTime);
    }
  }

  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      bool mirror = false
  ) const override {
    const AnimatedSprite* sprite = mSprites[mCurrentState].get();
    if (!sprite) return;
    sprite->render(renderLocation, scale, mirror || !mFacingRight);
  }
};

extern std::unique_ptr<BossAtlas> gBossAtlas;

struct Boss1 : public PhysicsEntity {
  static constexpr float ATTACK_RANGE = 35.0f;
  static constexpr float DASH_MIN_RANGE = 200.0f;
  static constexpr float WALK_SPEED = 45.0f;
  static constexpr float RUN_SPEED = 175.0f;
  static constexpr float IDLE_MIN_DURATION = 0.3f;
  static constexpr float IDLE_MAX_DURATION = 1.0f;
  static constexpr int DASH_TELEPORT_FRAME = 4;
  static constexpr float DASH_DURATION = 8.0f / 12.0f;
  static constexpr float ATTACK1_DURATION = 7.0f / 12.0f;
  static constexpr float ATTACK2_DURATION = 7.0f / 12.0f;
  static constexpr float ATTACK3_DURATION = 6.0f / 12.0f;
  static constexpr float ATTACK_TELEGRAPH_DURATION = 0.3f;

  enum BossBehaviorState : unsigned char {
    BEHAVIOR_IDLE,
    BEHAVIOR_RUN,
    BEHAVIOR_DASH,
    BEHAVIOR_SLASH,
    BEHAVIOR_DOUBLE_SLASH_1,
    BEHAVIOR_DOUBLE_SLASH_2
  };

  BossAtlas* mBossAtlas = nullptr;
  bool mFacingRight = false;
  BossBehaviorState mBehaviorState = BEHAVIOR_IDLE;
  float mStateTimer = 0.0f;
  float mTelegraphTimer = 0.0f;
  bool mDashTeleported = false;
  bool mAttackHitboxSpawned = false;

  Boss1(Vector2 position = {.x = 150.0f, .y = 60.0f}) :
      PhysicsEntity(
          position,
          nullptr,
          std::make_unique<RectangleHitbox>(
              Vector2{.x = 16.0f, .y = 32.0f},
              Vector2{.x = -2.0f, .y = 8.0f},
              HitboxType::ENEMY
          )
      ),
      mBossAtlas(gBossAtlas.get()) {
    mMaxHp = BOSS_MAX_HP;
    mHp = mMaxHp;
    enterIdle();
  }

  void enterIdle() {
    mBehaviorState = BEHAVIOR_IDLE;
    mStateTimer = randf(IDLE_MIN_DURATION, IDLE_MAX_DURATION);
    mAttackHitboxSpawned = false;
    mAttacks.clear();
  }

  void startRandomAttack() {
    mTelegraphTimer = ATTACK_TELEGRAPH_DURATION;
    mAttackHitboxSpawned = false;
    mAttacks.clear();
    if (randi(0, 1) == 0) {
      mBehaviorState = BEHAVIOR_SLASH;
      mStateTimer = ATTACK1_DURATION;
      if (mBossAtlas) mBossAtlas->setState(BOSS_ATTACK1, mFacingRight);
    } else {
      mBehaviorState = BEHAVIOR_DOUBLE_SLASH_1;
      mStateTimer = ATTACK3_DURATION;
      if (mBossAtlas) mBossAtlas->setState(BOSS_ATTACK3, mFacingRight);
    }
  }

  void updateBehavior(float deltaTime, Vector2 playerPos) override {
    const float dx = playerPos.x - mPosition.x;
    const bool inRange = std::fabs(dx) <= ATTACK_RANGE;

    switch (mBehaviorState) {
      case BEHAVIOR_IDLE: {
        mFacingRight = dx >= 0.0f;
        if (!inRange) {
          mVelocity.x = (mFacingRight ? 1.0f : -1.0f) * WALK_SPEED;
          if (mBossAtlas) mBossAtlas->setState(BOSS_WALK, mFacingRight);
        } else {
          mVelocity.x = 0.0f;
          if (mBossAtlas) mBossAtlas->setState(BOSS_IDLE, mFacingRight);
        }
        mStateTimer -= deltaTime;
        if (mStateTimer <= 0.0f) {
          if (!inRange) {
            if (std::fabs(dx) > DASH_MIN_RANGE && randi(0, 1) == 0) {
              mBehaviorState = BEHAVIOR_DASH;
              mStateTimer = DASH_DURATION;
              mDashTeleported = false;
              mVelocity.x = 0.0f;
              if (mBossAtlas) mBossAtlas->setState(BOSS_DASH, mFacingRight);
            } else {
              mBehaviorState = BEHAVIOR_RUN;
              if (mBossAtlas) mBossAtlas->setState(BOSS_RUN, mFacingRight);
            }
          } else {
            startRandomAttack();
          }
        }
        break;
      }
      case BEHAVIOR_RUN: {
        mFacingRight = dx >= 0.0f;
        mVelocity.x = (mFacingRight ? 1.0f : -1.0f) * RUN_SPEED;
        if (mBossAtlas) mBossAtlas->setState(BOSS_RUN, mFacingRight);
        if (inRange) {
          mVelocity.x = 0.0f;
          startRandomAttack();
        }
        break;
      }
      case BEHAVIOR_DASH: {
        mVelocity.x = 0.0f;
        if (!mDashTeleported && mBossAtlas && mBossAtlas->mSprites[BOSS_DASH] &&
            mBossAtlas->mSprites[BOSS_DASH]->mCurrentFrame >=
                DASH_TELEPORT_FRAME) {
          mDashTeleported = true;
          mPosition.x =
              playerPos.x + (mFacingRight ? -ATTACK_RANGE : ATTACK_RANGE);
          mFacingRight = (playerPos.x - mPosition.x) >= 0.0f;
          mBossAtlas->setState(BOSS_DASH, mFacingRight);
        }
        mStateTimer -= deltaTime;
        if (mStateTimer <= 0.0f) {
          startRandomAttack();
        }
        break;
      }
      case BEHAVIOR_SLASH: {
        mVelocity.x = 0.0f;
        if (mTelegraphTimer > 0.0f) {
          mTelegraphTimer -= deltaTime;
          break;
        }
        if (mBossAtlas && mBossAtlas->mSprites[BOSS_ATTACK1]) {
          const int frame = mBossAtlas->mSprites[BOSS_ATTACK1]->mCurrentFrame;
          if (!mAttackHitboxSpawned && frame >= 3) {
            mAttackHitboxSpawned = true;
            PlaySound(gSwordSwingSound);
            mAttacks.clear();
            mAttacks.emplace_back(
                Vector2{.x = 44.0f, .y = 28.0f},
                Vector2{.x = mFacingRight ? 18.0f : -22.0f, .y = 6.0f},
                HitboxType::ENEMY_ATTACK
            );
          }
          if (frame > 5) {
            mAttacks.clear();
          }
        }
        mStateTimer -= deltaTime;
        if (mStateTimer <= 0.0f) {
          enterIdle();
        }
        break;
      }
      case BEHAVIOR_DOUBLE_SLASH_2: {
        mVelocity.x = 0.0f;
        if (mBossAtlas && mBossAtlas->mSprites[BOSS_ATTACK2]) {
          const int frame = mBossAtlas->mSprites[BOSS_ATTACK2]->mCurrentFrame;
          if (!mAttackHitboxSpawned && frame >= 3) {
            mAttackHitboxSpawned = true;
            PlaySound(gSwordSwingSound);
            mAttacks.clear();
            mAttacks.emplace_back(
                Vector2{.x = 50.0f, .y = 28.0f},
                Vector2{.x = mFacingRight ? 12.0f : -16.0f, .y = 6.0f},
                HitboxType::ENEMY_ATTACK
            );
          }
          if (frame > 5) {
            mAttacks.clear();
          }
        }
        mStateTimer -= deltaTime;
        if (mStateTimer <= 0.0f) {
          enterIdle();
        }
        break;
      }
      case BEHAVIOR_DOUBLE_SLASH_1: {
        mVelocity.x = 0.0f;
        if (mTelegraphTimer > 0.0f) {
          mTelegraphTimer -= deltaTime;
          break;
        }
        if (mBossAtlas && mBossAtlas->mSprites[BOSS_ATTACK3]) {
          const int frame = mBossAtlas->mSprites[BOSS_ATTACK3]->mCurrentFrame;
          if (!mAttackHitboxSpawned && frame >= 2) {
            mAttackHitboxSpawned = true;
            PlaySound(gSwordSwingSound);
            mAttacks.clear();
            mAttacks.emplace_back(
                Vector2{.x = 40.0f, .y = 28.0f},
                Vector2{.x = mFacingRight ? 18.0f : -22.0f, .y = 6.0f},
                HitboxType::ENEMY_ATTACK
            );
          }
          if (frame > 4) {
            mAttacks.clear();
          }
        }
        mStateTimer -= deltaTime;
        if (mStateTimer <= 0.0f) {
          mBehaviorState = BEHAVIOR_DOUBLE_SLASH_2;
          mStateTimer = ATTACK2_DURATION;
          mAttackHitboxSpawned = false;
          mAttacks.clear();
          if (mBossAtlas) mBossAtlas->setState(BOSS_ATTACK2, mFacingRight);
        }
        break;
      }
    }
  }

  void tick(double deltaTime) override {
    if (mTelegraphTimer > 0.0f) return;
    if (mBossAtlas) {
      mBossAtlas->tick(deltaTime);
    }
  }

  void render(double /*deltaTime*/) override {
    if (mBossAtlas) {
      mBossAtlas->render(
          {.x = mPosition.x - 48.0f, .y = mPosition.y - 24.0f},
          {.x = 1.0f, .y = 1.0f}
      );
    }
#ifdef DEBUG
    if (mHitbox) {
      mHitbox->render(mPosition);
    }
    for (const Attack& attack : mAttacks) {
      attack.render(mPosition);
    }
#endif
  }
};

struct Boss2 : public PhysicsEntity {
  static constexpr float BLOCK_DURATION = 6.0f / 12.0f;

  enum BossBehaviorState : unsigned char {
    BEHAVIOR_IDLE,
    BEHAVIOR_BLOCK,
  };

  BossAtlas* mBossAtlas = nullptr;
  bool mFacingRight = false;
  BossBehaviorState mBehaviorState = BEHAVIOR_IDLE;
  float mStateTimer = 0.0f;

  Boss2(Vector2 position = {.x = 0.0f, .y = 74.0f}) :
      PhysicsEntity(
          position,
          nullptr,
          std::make_unique<RectangleHitbox>(
              Vector2{.x = 16.0f, .y = 32.0f},
              Vector2{.x = -2.0f, .y = 8.0f},
              HitboxType::ENEMY
          )
      ),
      mBossAtlas(gBossAtlas.get()) {
    mMaxHp = BOSS2_MAX_HP;
    mHp = mMaxHp;
    enterIdle();
  }

  void enterIdle() {
    mBehaviorState = BEHAVIOR_IDLE;
    mStateTimer = 0.0f;
    mVelocity.x = 0.0f;
    if (mBossAtlas) {
      mBossAtlas->setState(BOSS_IDLE, mFacingRight);
    }
  }

  void onHit(float /*knockbackDir*/) override {
    PlaySound(gSwordClashSound);
    mBehaviorState = BEHAVIOR_BLOCK;
    mStateTimer = BLOCK_DURATION;
    if (mBossAtlas) {
      mBossAtlas->setState(BOSS_BLOCK, mFacingRight);
      if (mBossAtlas->mSprites[BOSS_BLOCK]) {
        mBossAtlas->mSprites[BOSS_BLOCK]->mCurrentFrame = 0;
        mBossAtlas->mSprites[BOSS_BLOCK]->mElapsedTime = 0.0;
      }
    }
  }

  void updateBehavior(float deltaTime, Vector2 playerPos) override {
    mFacingRight = (playerPos.x - mPosition.x) >= 0.0f;
    mVelocity.x = 0.0f;

    switch (mBehaviorState) {
      case BEHAVIOR_IDLE: {
        if (mBossAtlas) {
          mBossAtlas->setState(BOSS_IDLE, mFacingRight);
        }
        break;
      }
      case BEHAVIOR_BLOCK: {
        mStateTimer -= deltaTime;
        if (mStateTimer <= 0.0f) {
          enterIdle();
        }
        break;
      }
    }
  }

  void tick(double deltaTime) override {
    if (mBossAtlas) {
      mBossAtlas->tick(deltaTime);
    }
  }

  void render(double /*deltaTime*/) override {
    if (mBossAtlas) {
      mBossAtlas->render(
          {.x = mPosition.x - 48.0f, .y = mPosition.y - 24.0f},
          {.x = 1.0f, .y = 1.0f}
      );
    }
#ifdef DEBUG
    if (mHitbox) {
      mHitbox->render(mPosition);
    }
    for (const Attack& attack : mAttacks) {
      attack.render(mPosition);
    }
#endif
  }
};

extern Scene* gCurrentScene;
extern Texture2D gFolderTexture;
extern Texture2D gFileTexture;
extern Texture2D gHealthBarTexture;
extern GameState gGameState;
extern Sound gErrorSound;
extern Sound gFolderSound;
extern Sound gHitSound;
extern Sound gHitSound;
extern Sound gAirSwingSound;
extern Sound gHurtSound;
extern Sound gSwordSwingSound;
extern Sound gSwordClashSound;
void triggerDead();
void triggerFall();
void triggerWin();
void retryLastRoom();

struct Goal : public Entity {
  Scene* mNextScene;

  Goal(
      Vector2 position,
      Scene* nextScene,
      std::unique_ptr<Renderable> sprite,
      std::unique_ptr<Hitbox> hitbox = nullptr,
      Vector2 scale = {.x = 1.0f, .y = 1.0f}
  ) :
      Entity(position, std::move(sprite), std::move(hitbox), scale),
      mNextScene(nextScene) {}

  void trigger() const {
    PlaySound(gFolderSound);
    if (mNextScene != nullptr) {
      gCurrentScene = mNextScene;
      gCurrentScene->initialise();
    }
  }
};

extern AppStatus gAppStatus;
extern Camera2D gCamera;

inline Vector2 worldToScreenUV(
    Vector2 worldPos, const Camera2D& camera, int screenWidth, int screenHeight
) {
  const float relX = (worldPos.x - camera.target.x) * camera.zoom;
  const float relY = (worldPos.y - camera.target.y) * camera.zoom;
  const float rad = camera.rotation * (PI / 180.0f);
  const float cosR = std::cos(rad);
  const float sinR = std::sin(rad);
  const float screenX = relX * cosR - relY * sinR + camera.offset.x;
  const float screenY = relX * sinR + relY * cosR + camera.offset.y;
  return Vector2{
      .x = screenX / static_cast<float>(screenWidth),
      .y = screenY / static_cast<float>(screenHeight),
  };
}

struct TransitionShader {
  Shader mShader = {};
  int mProgressLoc = -1;
  int mColorLoc = -1;
  int mCenterLoc = -1;
  int mAspectLoc = -1;
  bool mLoaded = false;

  void load(const char* fragmentPath) {
    mShader = LoadShader(nullptr, fragmentPath);
    mProgressLoc = GetShaderLocation(mShader, "u_progress");
    mColorLoc = GetShaderLocation(mShader, "u_color");
    mCenterLoc = GetShaderLocation(mShader, "u_center");
    mAspectLoc = GetShaderLocation(mShader, "u_aspect");
    mLoaded = true;
  }

  void unload() {
    if (mLoaded) {
      UnloadShader(mShader);
      mLoaded = false;
    }
  }

  void render(
      float progress,
      Color color,
      Vector2 center,
      int screenWidth,
      int screenHeight
  ) const {
    if (!mLoaded) return;

    // TODO: can we avoid c arrays here?
    const float colorVec[3] = {
        static_cast<float>(color.r) / 255.0f,
        static_cast<float>(color.g) / 255.0f,
        static_cast<float>(color.b) / 255.0f,
    };
    const float centerVec[2] = {center.x, center.y};
    const float aspect =
        static_cast<float>(screenWidth) / static_cast<float>(screenHeight);

    if (mProgressLoc >= 0) {
      SetShaderValue(mShader, mProgressLoc, &progress, SHADER_UNIFORM_FLOAT);
    }
    if (mColorLoc >= 0) {
      SetShaderValue(mShader, mColorLoc, colorVec, SHADER_UNIFORM_VEC3);
    }
    if (mCenterLoc >= 0) {
      SetShaderValue(mShader, mCenterLoc, centerVec, SHADER_UNIFORM_VEC2);
    }
    if (mAspectLoc >= 0) {
      SetShaderValue(mShader, mAspectLoc, &aspect, SHADER_UNIFORM_FLOAT);
    }

    BeginShaderMode(mShader);
    DrawTexturePro(
        gPixelTexture,
        Rectangle{.x = 0.0f, .y = 0.0f, .width = 1.0f, .height = 1.0f},
        Rectangle{
            .x = 0.0f,
            .y = 0.0f,
            .width = static_cast<float>(screenWidth),
            .height = static_cast<float>(screenHeight),
        },
        Vector2{.x = 0.0f, .y = 0.0f},
        0.0f,
        WHITE
    );
    EndShaderMode();
  }
};

extern TransitionShader gFadeShader;
extern TransitionShader gExplodeShader;

struct AuraShader {
  Shader mShader = {};
  int mCenterLoc = -1;
  int mAspectLoc = -1;
  int mTimeLoc = -1;
  int mStartupLoc = -1;
  int mScaleLoc = -1;
  bool mLoaded = false;

  void load(const char* fragmentPath) {
    mShader = LoadShader(nullptr, fragmentPath);
    mCenterLoc = GetShaderLocation(mShader, "u_center");
    mAspectLoc = GetShaderLocation(mShader, "u_aspect");
    mTimeLoc = GetShaderLocation(mShader, "u_time");
    mStartupLoc = GetShaderLocation(mShader, "u_startup");
    mScaleLoc = GetShaderLocation(mShader, "u_scale");
    mLoaded = true;
  }

  void unload() {
    if (mLoaded) {
      UnloadShader(mShader);
      mLoaded = false;
    }
  }

  void begin(
      Vector2 center, float aspect, float time, float startup, float scale
  ) const {
    if (!mLoaded) return;

    const float centerVec[2] = {center.x, center.y};
    if (mCenterLoc >= 0) {
      SetShaderValue(mShader, mCenterLoc, centerVec, SHADER_UNIFORM_VEC2);
    }
    if (mAspectLoc >= 0) {
      SetShaderValue(mShader, mAspectLoc, &aspect, SHADER_UNIFORM_FLOAT);
    }
    if (mTimeLoc >= 0) {
      SetShaderValue(mShader, mTimeLoc, &time, SHADER_UNIFORM_FLOAT);
    }
    if (mStartupLoc >= 0) {
      SetShaderValue(mShader, mStartupLoc, &startup, SHADER_UNIFORM_FLOAT);
    }
    if (mScaleLoc >= 0) {
      SetShaderValue(mShader, mScaleLoc, &scale, SHADER_UNIFORM_FLOAT);
    }
    BeginShaderMode(mShader);
  }

  void end() const {
    if (mLoaded) {
      EndShaderMode();
    }
  }
};

extern AuraShader gAuraShader;
extern Texture2D gBossIdleTexture;

struct PlasmaShader {
  Shader mShader = {};
  int mAspectLoc = -1;
  int mTimeLoc = -1;
  bool mLoaded = false;

  void load(const char* fragmentPath) {
    mShader = LoadShader(nullptr, fragmentPath);
    mAspectLoc = GetShaderLocation(mShader, "u_aspect");
    mTimeLoc = GetShaderLocation(mShader, "u_time");
    mLoaded = true;
  }

  void unload() {
    if (mLoaded) {
      UnloadShader(mShader);
      mLoaded = false;
    }
  }

  void begin(float aspect, float time) const {
    if (!mLoaded) return;
    if (mAspectLoc >= 0) {
      SetShaderValue(mShader, mAspectLoc, &aspect, SHADER_UNIFORM_FLOAT);
    }
    if (mTimeLoc >= 0) {
      SetShaderValue(mShader, mTimeLoc, &time, SHADER_UNIFORM_FLOAT);
    }
    BeginShaderMode(mShader);
  }

  void end() const {
    if (mLoaded) {
      EndShaderMode();
    }
  }
};

extern PlasmaShader gPlasmaShader;
extern Texture2D gWarningTexture;
void playSlashSound();

struct TransitionOptions {
  const TransitionShader* mOutShader = &gFadeShader;
  const TransitionShader* mInShader = &gFadeShader;
  float mOutDuration = 0.15f;
  float mInDuration = 0.15f;
  Color mColor = BLACK;
  Vector2 mCenter = {.x = 0.5f, .y = 0.5f};
};

struct RoomTransition {
  enum Phase : unsigned char { IDLE, TRANSITION_OUT, TRANSITION_IN };

  Phase mPhase = IDLE;
  Scene* mTargetScene = nullptr;
  TransitionOptions mOptions = {};
  float mElapsed = 0.0f;
  float mProgress = 0.0f;

  void start(Scene* targetScene, TransitionOptions options = {}) {
    if (!targetScene) return;
    mTargetScene = targetScene;
    mOptions = options;
    if (!mOptions.mOutShader) mOptions.mOutShader = &gFadeShader;
    if (!mOptions.mInShader) mOptions.mInShader = &gFadeShader;
    mPhase = TRANSITION_OUT;
    mElapsed = 0.0f;
    mProgress = 0.0f;
    gAppStatus = TRANSITION;
  }

  void reset() {
    mPhase = IDLE;
    mTargetScene = nullptr;
    mElapsed = 0.0f;
    mProgress = 0.0f;
  }

  bool update(float deltaTime) {
    if (mPhase == IDLE) return false;

    mElapsed += deltaTime;
    if (mPhase == TRANSITION_OUT) {
      if (mOptions.mOutDuration <= 0.0f || mElapsed >= mOptions.mOutDuration) {
        mProgress = 1.0f;
        mElapsed = 0.0f;
        mPhase = TRANSITION_IN;

        if (mTargetScene) {
          gCurrentScene = mTargetScene;
          gCurrentScene->initialise();
          if (const Vector2* target = gCurrentScene->getCameraTarget()) {
            gCamera.target = *target;
          }
        }
      } else {
        mProgress = clamp(mElapsed / mOptions.mOutDuration, 0.0f, 1.0f);
      }
    } else if (mPhase == TRANSITION_IN) {
      if (mOptions.mInDuration <= 0.0f || mElapsed >= mOptions.mInDuration) {
        reset();
        gAppStatus = RUNNING;
        return true;
      } else {
        mProgress = 1.0f - clamp(mElapsed / mOptions.mInDuration, 0.0f, 1.0f);
      }
    }
    return false;
  }

  void render(int screenWidth, int screenHeight) const {
    if (mPhase == IDLE) return;

    const TransitionShader* shader =
        (mPhase == TRANSITION_OUT) ? mOptions.mOutShader : mOptions.mInShader;
    if (shader) {
      shader->render(
          mProgress,
          mOptions.mColor,
          mOptions.mCenter,
          screenWidth,
          screenHeight
      );
    }
  }
};

extern RoomTransition gTransition;

struct GameLevel;
extern std::unique_ptr<GameLevel> gRoom;
extern std::unique_ptr<GameLevel> gRoom2;

struct Dialogue {
  std::vector<std::pair<std::string_view, std::string_view>> mLines;
  std::function<void()> mOnComplete;
  size_t mCurrentIndex = 0;
  bool mJustClosed = false;

  void start(
      std::vector<std::pair<std::string_view, std::string_view>> lines,
      std::function<void()> onComplete = nullptr
  ) {
    if (lines.empty()) return;
    mLines = std::move(lines);
    mOnComplete = std::move(onComplete);
    mCurrentIndex = 0;
    mJustClosed = false;
    gAppStatus = DIALOGUE;
  }

  void processInput() {
    if (IsKeyPressed(KEY_Z) || IsKeyPressed(KEY_X)) {
      mCurrentIndex++;
      if (mCurrentIndex >= mLines.size()) {
        mLines.clear();
        mCurrentIndex = 0;
        mJustClosed = true;
        gAppStatus = RUNNING;
        std::function<void()> callback = std::move(mOnComplete);
        mOnComplete = nullptr;
        if (callback) {
          callback();
        }
      }
    }
  }

  void render(int screenWidth, int screenHeight) const {
    if (mCurrentIndex >= mLines.size()) return;
    const float margin = 40.0f;
    const float boxH = 180.0f;
    const float boxW = static_cast<float>(screenWidth) - margin * 2.0f;
    const float boxY = static_cast<float>(screenHeight) - boxH - margin;
    drawRectangle(
        Vector2{.x = static_cast<float>(screenWidth) - margin, .y = boxY},
        Vector2{.x = boxW, .y = boxH},
        Color{.r = 16, .g = 16, .b = 24, .a = 220}
    );
    if (!mLines[mCurrentIndex].first.empty()) {
      drawText(
          mLines[mCurrentIndex].first,
          YELLOW,
          Vector2{.x = margin + 24.0f, .y = boxY + 18.0f},
          2.0f
      );
    }
    drawText(
        mLines[mCurrentIndex].second,
        WHITE,
        Vector2{.x = margin + 24.0f, .y = boxY + 60.0f},
        2.0f
    );
  }
};

extern Dialogue gDialogue;
extern Texture2D gBossKneelTexture;

struct Interactable : public Entity {
  std::function<void()> mOnInteract;
  bool mPlayerInRange = false;

  Interactable(
      Vector2 position,
      std::unique_ptr<Renderable> sprite,
      std::unique_ptr<Hitbox> hitbox,
      std::function<void()> onInteract
  ) :
      Entity(position, std::move(sprite), std::move(hitbox)),
      mOnInteract(std::move(onInteract)) {}

  void checkInteraction(const Entity& player) {
    mPlayerInRange = isCollidingWith(player);
    if (mPlayerInRange && !gDialogue.mJustClosed && IsKeyPressed(KEY_Z) &&
        mOnInteract) {
      mOnInteract();
    }
  }

  void render(double /*deltaTime*/) override {
    if (mSprite) {
      mSprite->render(
          {.x = mPosition.x - 48.0f, .y = mPosition.y - 24.0f},
          {.x = 1.0f, .y = 1.0f}
      );
    }
    if (mPlayerInRange) {
      drawText(
          "Z", WHITE, {.x = mPosition.x - 4.0f, .y = mPosition.y - 36.0f}, 0.5f
      );
    }
#ifdef DEBUG
    if (mHitbox) {
      mHitbox->render(mPosition);
    }
#endif
  }
};

struct GameLevel : Scene {
  std::vector<Platform> mPlatforms;
  Player mPlayer;
  std::vector<std::unique_ptr<PhysicsEntity>> mEnemies;
  std::vector<std::unique_ptr<Interactable>> mInteractables;
  Vector2 mSpawnPosition;
  float mFallBoundary;
  const Texture2D* mBgTexture;
  std::function<void(GameLevel&)> mOnInit;

  GameLevel(
      std::vector<Platform> platforms,
      Vector2 spawnPosition,
      float fallBoundary = 400.0f,
      const Texture2D* bgTexture = nullptr,
      std::function<void(GameLevel&)> onInit = nullptr
  ) :
      mPlatforms(std::move(platforms)),
      mSpawnPosition(spawnPosition),
      mFallBoundary(fallBoundary),
      mBgTexture(bgTexture),
      mOnInit(std::move(onInit)) {
    mPlayer.mPlayerAtlas = gCatAtlas.get();
  }

  virtual void defeatEnemy(size_t index) {
    if (index >= mEnemies.size()) return;
    const Vector2 interactablePos = mEnemies[index]->mPosition;
    mInteractables.push_back(
        std::make_unique<Interactable>(
            interactablePos,
            std::make_unique<AnimatedSprite>(
                &gBossKneelTexture,
                1,
                1.0,
                false,
                Vector2{.x = 0.0f, .y = 32.0f}
            ),
            std::make_unique<RectangleHitbox>(
                Vector2{.x = 40.0f, .y = 40.0f},
                Vector2{.x = 0.0f, .y = 0.0f},
                HitboxType::TRIGGER
            ),
            [interactablePos]() {
              gDialogue.start(
                  {
                      // clang-format off
                      {"swordsman", "gg"},
                      {"you", "ggez"},
                      {"swordsman", "oh yeah?"},
                      {"swordsman", "say that again i dare you"},
                      {"you", "i said ggez"},
                      {"swordsman", "i'll make you regret that..."},
                      {"swordsman", "Domain Expansion: Flight of the Jabberwocky"},
                      // clang-format on
                  },
                  [interactablePos]() {
                    gTransition.start(
                        gRoom2.get(),
                        TransitionOptions{
                            .mOutShader = &gExplodeShader,
                            .mInShader = &gFadeShader,
                            .mOutDuration = 1.2f,
                            .mInDuration = 0.15f,
                            .mColor = BLACK,
                            .mCenter = worldToScreenUV(
                                interactablePos,
                                gCamera,
                                SCREEN_WIDTH,
                                SCREEN_HEIGHT
                            ),
                        }
                    );
                  }
              );
            }
        )
    );
    mEnemies.erase(mEnemies.begin() + static_cast<ptrdiff_t>(index));
  }

  void initialise() override {
    mPlayer.mPlayerAtlas = gCatAtlas.get();
    mPlayer.mPosition = mSpawnPosition;
    mPlayer.mVelocity = {.x = 0.0f, .y = 0.0f};
    mPlayer.mKnockbackVelocityX = 0.0f;
    mPlayer.mExternalVelocityX = 0.0f;
    mPlayer.mIsGrounded = false;
    mPlayer.mIsSlowWalking = false;
    mPlayer.mForceSlowWalk = false;
    mPlayer.mInTrigger = false;
    mPlayer.mAttackTimer = 0.0f;
    mPlayer.mAttackCooldown = 0.0f;
    mPlayer.mAttackHitboxSpawned = false;
    mPlayer.mRollTimer = 0.0f;
    mPlayer.mRollCooldown = 0.0f;
    mPlayer.mHurtTimer = 0.0f;
    mPlayer.mInvulnerableTimer = 0.0f;
    mPlayer.mInvunerable = false;
    mPlayer.mAttacks.clear();
    if (mPlayer.mPlayerAtlas) {
      mPlayer.mPlayerAtlas->setState(PlayerState::IDLE, mPlayer.mFacingRight);
    }
    mEnemies.clear();
    mInteractables.clear();
    if (mOnInit) {
      mOnInit(*this);
    }
  }

  void processInput(float /*deltaTime*/) override {
    mPlayer.processInput();
    // temporary debug feature, remove later
    if (this == gRoom.get() && IsKeyPressed(KEY_END)) {
      while (!mEnemies.empty()) {
        mEnemies[0]->mHp = 0;
        defeatEnemy(0);
      }
    }
  }

  void updateTransition(float deltaTime) override {
    for (std::unique_ptr<PhysicsEntity>& enemy : mEnemies) {
      enemy->updateBehavior(deltaTime, mPlayer.mPosition);
      enemy->updatePhysics(deltaTime, mPlatforms);
      enemy->tick(deltaTime);
    }
    for (std::unique_ptr<Interactable>& interactable : mInteractables) {
      interactable->tick(deltaTime);
    }
  }

  void update(float deltaTime) override {
    mPlayer.update(deltaTime, mPlatforms);
    if (mPlayer.mPosition.y > mFallBoundary) {
      triggerFall();
      return;
    }
    mPlayer.updateAnimationState();
    if (mPlayer.mPlayerAtlas) {
      mPlayer.mPlayerAtlas->tick(deltaTime);
    }
    for (std::unique_ptr<PhysicsEntity>& enemy : mEnemies) {
      enemy->updateBehavior(deltaTime, mPlayer.mPosition);
      enemy->updatePhysics(deltaTime, mPlatforms);
      enemy->tick(deltaTime);
      for (Attack& attack : enemy->mAttacks) {
        if (!mPlayer.mInvunerable && !attack.hasHit(&mPlayer) &&
            mPlayer.mHitbox &&
            attack.isColliding(
                enemy->mPosition, *mPlayer.mHitbox, mPlayer.mPosition
            )) {
          attack.markHit(&mPlayer);
          PlaySound(gHurtSound);
          const float dir =
              (mPlayer.mPosition.x >= enemy->mPosition.x) ? 1.0f : -1.0f;
          mPlayer.takeDamage(dir * 120.0f);
          gGameState.hp--;
          if (gGameState.hp <= 0) {
            gGameState.hp = 0;
            triggerDead();
            return;
          }
        }
      }
    }
    for (Attack& attack : mPlayer.mAttacks) {
      for (size_t i = 0; i < mEnemies.size();) {
        PhysicsEntity* enemy = mEnemies[i].get();
        if (!attack.hasHit(enemy) && enemy->mHitbox &&
            attack.isColliding(
                mPlayer.mPosition, *enemy->mHitbox, enemy->mPosition
            )) {
          attack.markHit(enemy);
          const float dir =
              (enemy->mPosition.x >= mPlayer.mPosition.x) ? 1.0f : -1.0f;
          enemy->onHit(dir);
#ifdef DEBUG
          std::println("hit {}", static_cast<const void*>(enemy));
#endif
          if (enemy->takeDamage(1)) {
            defeatEnemy(i);
            if (gCurrentScene != this) return;
            continue;
          }
        }
        i++;
      }
    }
    mPlayer.mInTrigger = false;
    for (std::unique_ptr<Interactable>& interactable : mInteractables) {
      interactable->tick(deltaTime);
      interactable->checkInteraction(mPlayer);
      if (interactable->mPlayerInRange) {
        mPlayer.mInTrigger = true;
      }
    }
    gDialogue.mJustClosed = false;
  }

  virtual void renderBackground() const {
    if (mBgTexture) {
      DrawTexturePro(
          *mBgTexture,
          Rectangle{
              .x = 0.0f,
              .y = 0.0f,
              .width = static_cast<float>(mBgTexture->width),
              .height = static_cast<float>(mBgTexture->height),
          },
          Rectangle{
              .x = -static_cast<float>(mBgTexture->width) / 2.0f,
              .y = -static_cast<float>(mBgTexture->height) / 2.0f,
              .width = static_cast<float>(mBgTexture->width),
              .height = static_cast<float>(mBgTexture->height),
          },
          Vector2{.x = 0.0f, .y = 0.0f},
          0.0f,
          WHITE
      );
    }
  }

  virtual void renderRoomExtras() const {}

  void render() override {
    ClearBackground(mBackgroundColor);
    renderBackground();
    for (const Platform& platform : mPlatforms) {
      drawRectangle(
          {.x = platform.mPosition.x + platform.mHitbox.mOffset.x +
                platform.mHitbox.mDim.x / 2.0f,
           .y = platform.mPosition.y + platform.mHitbox.mOffset.y -
                platform.mHitbox.mDim.y / 2.0f},
          platform.mHitbox.mDim,
          WHITE
      );
    }
    for (const std::unique_ptr<PhysicsEntity>& enemy : mEnemies) {
      enemy->render(0.0);
    }
    for (const std::unique_ptr<Interactable>& interactable : mInteractables) {
      interactable->render(0.0);
    }
    renderRoomExtras();
    const RectangleHitbox* hitbox = mPlayer.getHitbox();
    if (mPlayer.mPlayerAtlas) {
      const float halfH = hitbox ? hitbox->mDim.y / 2.0f : 7.0f;
      mPlayer.mPlayerAtlas->render(
          {.x = mPlayer.mPosition.x - 16.0f,
           .y = mPlayer.mPosition.y + halfH - 32.0f},
          {.x = 1.0f, .y = 1.0f}
      );
    }
#ifdef DEBUG
    if (mPlayer.mHitbox) {
      mPlayer.mHitbox->render(mPlayer.mPosition);
    }
    for (const Attack& attack : mPlayer.mAttacks) {
      attack.render(mPlayer.mPosition);
    }
    for (const Platform& platform : mPlatforms) {
      platform.mHitbox.render(platform.mPosition);
    }
#endif
  }

  void renderUI() override {
    // player hp bar in top right
    const float playerBarW = 360.0f;
    const float playerBarH = 24.0f;
    const float playerMargin = 32.0f;
    const float playerBarRight =
        static_cast<float>(SCREEN_WIDTH) - playerMargin;
    const float playerBarLeft = playerBarRight - playerBarW;
    const float playerHpRatio =
        (gGameState.maxHp > 0) ? clamp(
                                     static_cast<float>(gGameState.hp) /
                                         static_cast<float>(gGameState.maxHp),
                                     0.0f,
                                     1.0f
                                 )
                               : 0.0f;
    drawRectangle(
        Vector2{.x = playerBarRight + 1.0f, .y = playerMargin - 1.0f},
        Vector2{.x = playerBarW + 2.0f, .y = playerBarH + 2.0f},
        WHITE
    );
    drawRectangle(
        Vector2{.x = playerBarRight, .y = playerMargin},
        Vector2{.x = playerBarW, .y = playerBarH},
        GRAY
    );
    if (playerHpRatio > 0.0f) {
      const float fillW = playerBarW * playerHpRatio;
      drawRectangle(
          Vector2{.x = playerBarLeft + fillW, .y = playerMargin},
          Vector2{.x = fillW, .y = playerBarH},
          RED
      );
    }

    // boss hp bar across bottom
    if (!mEnemies.empty() && mEnemies[0]) {
      const PhysicsEntity* boss = mEnemies[0].get();
      const float bossMarginX = 120.0f;
      const float bossMarginBottom = 40.0f;
      const float bossBarW =
          static_cast<float>(SCREEN_WIDTH) - bossMarginX * 2.0f;
      const float bossBarH = 28.0f;
      const float bossBarY =
          static_cast<float>(SCREEN_HEIGHT) - bossMarginBottom - bossBarH;
      const float bossHpRatio = (boss->mMaxHp > 0)
                                    ? clamp(
                                          static_cast<float>(boss->mHp) /
                                              static_cast<float>(boss->mMaxHp),
                                          0.0f,
                                          1.0f
                                      )
                                    : 0.0f;
      drawRectangle(
          Vector2{
              .x = static_cast<float>(SCREEN_WIDTH) - bossMarginX + 1.0f,
              .y = bossBarY - 1.0f
          },
          Vector2{.x = bossBarW + 2.0f, .y = bossBarH + 2.0f},
          WHITE
      );
      drawRectangle(
          Vector2{
              .x = static_cast<float>(SCREEN_WIDTH) - bossMarginX, .y = bossBarY
          },
          Vector2{.x = bossBarW, .y = bossBarH},
          GRAY
      );
      if (bossHpRatio > 0.0f) {
        const float fillW = bossBarW * bossHpRatio;
        drawRectangle(
            Vector2{.x = bossMarginX + fillW, .y = bossBarY},
            Vector2{.x = fillW, .y = bossBarH},
            RED
        );
      }
    }
  }

  void shutdown() override {}

  const Vector2* getCameraTarget() const override { return &mPlayer.mPosition; }
};

struct TimedGameLevel : public GameLevel {
  Scene* mNextScene = nullptr;
  float mDuration = 0.0f;
  TransitionOptions mTransitionOptions = {};
  float mElapsed = 0.0f;
  bool mTransitionTriggered = false;

  TimedGameLevel(
      std::vector<Platform> platforms,
      Vector2 spawnPosition,
      float duration,
      Scene* nextScene,
      TransitionOptions transitionOptions = {},
      float fallBoundary = 400.0f,
      const Texture2D* bgTexture = nullptr,
      std::function<void(GameLevel&)> onInit = nullptr
  ) :
      GameLevel(
          std::move(platforms),
          spawnPosition,
          fallBoundary,
          bgTexture,
          std::move(onInit)
      ),
      mNextScene(nextScene),
      mDuration(duration),
      mTransitionOptions(transitionOptions) {}

  void initialise() override {
    GameLevel::initialise();
    mElapsed = 0.0f;
    mTransitionTriggered = false;
  }

  void triggerTransition() {
    if (mTransitionTriggered || !mNextScene) return;
    mTransitionTriggered = true;
    gTransition.start(mNextScene, mTransitionOptions);
  }

  void tickTimer(float deltaTime) {
    if (mTransitionTriggered) return;
    mElapsed += deltaTime;
    const float triggerTime = mDuration - mTransitionOptions.mOutDuration;
    if (mElapsed >= triggerTime) {
      triggerTransition();
    }
  }

  void processInput(float deltaTime) override {
    GameLevel::processInput(deltaTime);
    // temporary debug feature, remove later
    if (IsKeyPressed(KEY_END)) {
      triggerTransition();
    }
  }

  void update(float deltaTime) override {
    GameLevel::update(deltaTime);
    if (gCurrentScene == this && gAppStatus == RUNNING) {
      tickTimer(deltaTime);
    }
  }

  void updateTransition(float deltaTime) override {
    GameLevel::updateTransition(deltaTime);
    // keep timer synced with bgm while fading into this room
    tickTimer(deltaTime);
  }
};

struct DiagonalSlash {
  enum Stage : unsigned char { WARNING, WINDUP, ACTIVE, DONE };

  static constexpr float WARNING_DURATION = 2.0f;
  static constexpr float WINDUP_DURATION = 0.35f;
  static constexpr float ACTIVE_DURATION = 1.0f;
  static constexpr float WINDUP_WIDTH = 1.0f;
  static constexpr float MAX_ACTIVE_WIDTH = 10.0f;
  static constexpr float MIN_HURTBOX_WIDTH = 2.0f;
  static constexpr float SLASH_LENGTH = 400.0f;

  Vector2 mPosition;
  float mRotationDeg;
  Stage mStage = WARNING;
  float mStageTimer = 0.0f;
  bool mHasHitPlayer = false;
  AnimatedSprite mWarningSprite;

  DiagonalSlash(Vector2 position, float rotationDeg) :
      mPosition(position),
      mRotationDeg(rotationDeg),
      mWarningSprite(
          &gWarningTexture, 2, 8.0, true, Vector2{.x = 4.5f, .y = 7.0f}
      ) {}

  float currentWidth() const {
    if (mStage == WINDUP) {
      return WINDUP_WIDTH;
    }
    if (mStage == ACTIVE) {
      return MAX_ACTIVE_WIDTH *
             (1.0f - clamp(mStageTimer / ACTIVE_DURATION, 0.0f, 1.0f));
    }
    return 0.0f;
  }

  bool hasActiveHurtbox() const {
    return mStage == ACTIVE && currentWidth() >= MIN_HURTBOX_WIDTH;
  }

  RotatedRectangleHitbox getHurtbox() const {
    return RotatedRectangleHitbox(
        Vector2{.x = currentWidth(), .y = SLASH_LENGTH},
        mRotationDeg,
        Vector2{.x = 0.0f, .y = 0.0f},
        HitboxType::ENEMY_ATTACK
    );
  }

  void update(float deltaTime) {
    if (mStage == DONE) return;
    mStageTimer += deltaTime;

    if (mStage == WARNING) {
      mWarningSprite.tick(deltaTime);
      if (mStageTimer >= WARNING_DURATION) {
        mStageTimer -= WARNING_DURATION;
        mStage = WINDUP;
        playSlashSound();
      }
    }
    if (mStage == WINDUP) {
      mWarningSprite.tick(deltaTime);
      if (mStageTimer >= WINDUP_DURATION) {
        mStageTimer -= WINDUP_DURATION;
        mStage = ACTIVE;
      }
    }
    if (mStage == ACTIVE) {
      if (mStageTimer >= ACTIVE_DURATION) {
        mStage = DONE;
      }
    }
  }

  void render() const {
    if (mStage == WARNING || mStage == WINDUP) {
      mWarningSprite.render(
          {.x = mPosition.x, .y = mPosition.y - 1.0f}, {.x = 1.0f, .y = 1.0f}
      );
    }
    if (mStage == WINDUP || mStage == ACTIVE) {
      const float width = currentWidth();
      if (width > 0.0f) {
        drawRotatedRectangle(
            mPosition,
            Vector2{.x = width, .y = SLASH_LENGTH},
            mRotationDeg,
            WHITE
        );
      }
    }
#ifdef DEBUG
    if (hasActiveHurtbox()) {
      getHurtbox().render(mPosition);
    }
#endif
  }
};

struct Room2Level : public TimedGameLevel {
  enum Phase : unsigned char { PHASE_1, PHASE_2 };

  static constexpr float PHASE_2_START_TIME = 31.0f;
  static constexpr float INITIAL_SLASH_COOLDOWN = 2.0f;
  static constexpr float SLASH_COOLDOWN = 3.0f;
  static constexpr float TRIPLET_INTERVAL = 0.1f;
  static constexpr int MIN_SLASH_BURST = 3;
  static constexpr int MAX_SLASH_BURST = 6;
  static constexpr float SLASH_MIN_ANGLE = 12.0f;
  static constexpr float SLASH_MAX_ANGLE = 24.0f;
  static constexpr float SLASH_MIN_SPACING = 40.0f;
  static constexpr float SLASH_CUTOFF_MARGIN = 3.0f;
  static constexpr float AURA_MAX_STARTUP = 3.2f;
  static constexpr float AURA_STARTUP_SPEED = 2.4f;
  static constexpr float AURA_MAX_DIST = 320.0f;
  static constexpr float AURA_MAX_PUSH = 65.0f;
  static constexpr float AURA_MIN_PUSH = 15.0f;

  Phase mPhase = PHASE_1;
  Vector2 mBossPosition = {.x = 0.0f, .y = 74.0f};
  std::unique_ptr<AnimatedSprite> mBossIdleSprite;
  float mAuraTime = 0.0f;
  float mAuraStartup = -0.15f;
  std::vector<DiagonalSlash> mSlashes;
  float mNextTripletTime = INITIAL_SLASH_COOLDOWN;
  int mTripletRemaining = 0;
  float mTripletTimer = 0.0f;
  std::vector<float> mTripletUsedX;

  using TimedGameLevel::TimedGameLevel;

  void initialise() override {
    TimedGameLevel::initialise();
    mPhase = PHASE_1;
    mAuraTime = 0.0f;
    mAuraStartup = -0.15f;
    mSlashes.clear();
    mNextTripletTime = INITIAL_SLASH_COOLDOWN;
    mTripletRemaining = 0;
    mTripletTimer = 0.0f;
    mTripletUsedX.clear();
    mBossIdleSprite = std::make_unique<AnimatedSprite>(
        &gBossIdleTexture,
        BossAtlas::IDLE_FRAMES,
        12.0,
        true,
        Vector2{.x = 0.0f, .y = 32.0f}
    );
  }

  void enterPhase2() {
    mPhase = PHASE_2;
    mAuraTime = 0.0f;
    mAuraStartup = -0.15f;
    mTripletRemaining = 0;
    mTripletTimer = 0.0f;
    mTripletUsedX.clear();
    mPlayer.mForceSlowWalk = true;
    mPlayer.mIsSlowWalking = true;
    if (mBossIdleSprite) {
      mBossIdleSprite->mCurrentFrame = 0;
      mBossIdleSprite->mElapsedTime = 0.0;
    }
  }

  void spawnSlashInTriplet() {
    if (mPlatforms.empty()) return;
    const Platform& floor = mPlatforms[0];
    const float platLeft = floor.mPosition.x + floor.mHitbox.mOffset.x -
                           floor.mHitbox.mDim.x / 2.0f;
    const float platRight = floor.mPosition.x + floor.mHitbox.mOffset.x +
                            floor.mHitbox.mDim.x / 2.0f;
    const float platTop = floor.mPosition.y + floor.mHitbox.mOffset.y -
                          floor.mHitbox.mDim.y / 2.0f;

    const float edgeMargin = 16.0f;
    const float minX = platLeft + edgeMargin;
    const float maxX = platRight - edgeMargin;

    float spawnX = 0.0f;
    if (mTripletUsedX.empty()) {
      spawnX = clamp(mPlayer.mPosition.x + randf(-20.0f, 20.0f), minX, maxX);
    } else {
      for (int attempt = 0; attempt < 10; attempt++) {
        spawnX = randf(minX, maxX);
        bool spaced = true;
        for (float usedX : mTripletUsedX) {
          if (std::fabs(spawnX - usedX) < SLASH_MIN_SPACING) {
            spaced = false;
            break;
          }
        }
        if (spaced) break;
      }
    }

    mTripletUsedX.push_back(spawnX);
    const float sign = (randi(0, 1) == 0) ? -1.0f : 1.0f;
    const float rotationDeg = sign * randf(SLASH_MIN_ANGLE, SLASH_MAX_ANGLE);
    mSlashes.emplace_back(Vector2{.x = spawnX, .y = platTop}, rotationDeg);
  }

  void updatePhase1Slashes(float deltaTime, bool checkPlayerHit) {
    if (mPhase == PHASE_1) {
      if (mElapsed >= mNextTripletTime &&
          mElapsed < PHASE_2_START_TIME - SLASH_CUTOFF_MARGIN) {
        mNextTripletTime += SLASH_COOLDOWN;
        mTripletRemaining = randi(MIN_SLASH_BURST, MAX_SLASH_BURST);
        mTripletTimer = 0.0f;
        mTripletUsedX.clear();
      }
      if (mTripletRemaining > 0) {
        mTripletTimer -= deltaTime;
        if (mTripletTimer <= 0.0f) {
          spawnSlashInTriplet();
          mTripletRemaining--;
          mTripletTimer = TRIPLET_INTERVAL;
        }
      }
    }

    for (size_t i = 0; i < mSlashes.size();) {
      mSlashes[i].update(deltaTime);
      if (checkPlayerHit && !mSlashes[i].mHasHitPlayer &&
          mSlashes[i].hasActiveHurtbox() && !mPlayer.mInvunerable &&
          mPlayer.mHitbox) {
        const RotatedRectangleHitbox hurtbox = mSlashes[i].getHurtbox();
        if (hurtbox.isColliding(
                mSlashes[i].mPosition, *mPlayer.mHitbox, mPlayer.mPosition
            )) {
          mSlashes[i].mHasHitPlayer = true;
          PlaySound(gHurtSound);
          const float dir =
              (mPlayer.mPosition.x >= mSlashes[i].mPosition.x) ? 1.0f : -1.0f;
          mPlayer.takeDamage(dir * 120.0f);
          gGameState.hp--;
          if (gGameState.hp <= 0) {
            gGameState.hp = 0;
            triggerDead();
            return;
          }
        }
      }
      if (mSlashes[i].mStage == DiagonalSlash::DONE) {
        mSlashes.erase(mSlashes.begin() + static_cast<ptrdiff_t>(i));
        continue;
      }
      i++;
    }
  }

  void updatePhase2Effects(float deltaTime) {
    mAuraTime += deltaTime;
    if (mAuraStartup < AURA_MAX_STARTUP) {
      mAuraStartup = std::fmin(
          AURA_MAX_STARTUP, mAuraStartup + deltaTime * AURA_STARTUP_SPEED
      );
    }
    if (mBossIdleSprite) {
      mBossIdleSprite->tick(deltaTime);
    }
  }

  void applyAuraPush() {
    const float dx = mPlayer.mPosition.x - mBossPosition.x;
    const float dist = std::fabs(dx);
    const float pushDir = (dist > 0.001f)
                              ? (dx > 0.0f ? 1.0f : -1.0f)
                              : (mPlayer.mFacingRight ? -1.0f : 1.0f);
    const float t = clamp(dist / AURA_MAX_DIST, 0.0f, 1.0f);
    const float pushSpeed = AURA_MAX_PUSH + (AURA_MIN_PUSH - AURA_MAX_PUSH) * t;
    mPlayer.mExternalVelocityX = pushDir * pushSpeed;
  }

  void update(float deltaTime) override {
    if (mPhase == PHASE_1 && mElapsed >= PHASE_2_START_TIME) {
      enterPhase2();
    }

    if (mPhase == PHASE_2) {
      mPlayer.mForceSlowWalk = true;
      mPlayer.mIsSlowWalking = true;
      applyAuraPush();
    } else {
      mPlayer.mExternalVelocityX = 0.0f;
    }

    TimedGameLevel::update(deltaTime);

    if (gCurrentScene != this) return;

    if (mPhase == PHASE_1 && mElapsed >= PHASE_2_START_TIME) {
      enterPhase2();
    }

    updatePhase1Slashes(deltaTime, true);
    if (gCurrentScene != this) return;

    if (mPhase == PHASE_2) {
      updatePhase2Effects(deltaTime);
    }
  }

  void updateTransition(float deltaTime) override {
    TimedGameLevel::updateTransition(deltaTime);
    updatePhase1Slashes(deltaTime, false);
    if (mPhase == PHASE_2) {
      updatePhase2Effects(deltaTime);
    }
  }

  void renderBackground() const override {
    if (mPhase == PHASE_2 && mBgTexture) {
      const float bgW = static_cast<float>(mBgTexture->width);
      const float bgH = static_cast<float>(mBgTexture->height);
      const Vector2 auraOrigin = {
          .x = mBossPosition.x, .y = mBossPosition.y + 8.0f
      };
      const Vector2 center = {
          .x = (auraOrigin.x + bgW / 2.0f) / bgW,
          .y = (auraOrigin.y + bgH / 2.0f) / bgH,
      };
      const float aspect = bgW / bgH;
      const float viewH =
          (gCamera.zoom > 0.0f)
              ? (static_cast<float>(SCREEN_HEIGHT) / gCamera.zoom)
              : bgH;
      const float scale = bgH / viewH;

      gAuraShader.begin(center, aspect, mAuraTime, mAuraStartup, scale);
      GameLevel::renderBackground();
      gAuraShader.end();
      return;
    }
    GameLevel::renderBackground();
  }

  void renderRoomExtras() const override {
    for (const DiagonalSlash& slash : mSlashes) {
      slash.render();
    }
    if (mPhase == PHASE_2 && mBossIdleSprite) {
      const bool facingRight = mPlayer.mPosition.x >= mBossPosition.x;
      mBossIdleSprite->render(
          {.x = mBossPosition.x - 48.0f, .y = mBossPosition.y - 24.0f},
          {.x = 1.0f, .y = 1.0f},
          !facingRight
      );
    }
  }
};

struct Room3Level : public GameLevel {
  float mPlasmaTime = 0.0f;

  using GameLevel::GameLevel;

  void initialise() override {
    GameLevel::initialise();
    mPlasmaTime = 0.0f;
  }

  void defeatEnemy(size_t index) override {
    if (index >= mEnemies.size()) return;
    mEnemies.erase(mEnemies.begin() + static_cast<ptrdiff_t>(index));
    triggerWin();
  }

  void update(float deltaTime) override {
    mPlasmaTime += deltaTime;
    GameLevel::update(deltaTime);
  }

  void updateTransition(float deltaTime) override {
    mPlasmaTime += deltaTime;
    GameLevel::updateTransition(deltaTime);
  }

  void renderBackground() const override {
    const float zoom = (gCamera.zoom > 0.0f) ? gCamera.zoom : 1.0f;
    const float viewW = static_cast<float>(SCREEN_WIDTH) / zoom;
    const float viewH = static_cast<float>(SCREEN_HEIGHT) / zoom;
    const float aspect =
        static_cast<float>(SCREEN_WIDTH) / static_cast<float>(SCREEN_HEIGHT);
    const float left = gCamera.target.x - gCamera.offset.x / zoom;
    const float top = gCamera.target.y - gCamera.offset.y / zoom;

    gPlasmaShader.begin(aspect, mPlasmaTime);
    DrawTexturePro(
        gPixelTexture,
        Rectangle{.x = 0.0f, .y = 0.0f, .width = 1.0f, .height = 1.0f},
        Rectangle{.x = left, .y = top, .width = viewW, .height = viewH},
        Vector2{.x = 0.0f, .y = 0.0f},
        0.0f,
        WHITE
    );
    gPlasmaShader.end();
  }
};

extern AppStatus gAppStatus;
extern Texture2D gMenuTexture;
extern Texture2D gSelectPlayTexture;
extern Texture2D gSelectExitTexture;
void startGame();
void reset();
void resetMenuCamera();

struct MainMenu : public Scene {
  enum class Option : unsigned char { PLAY, EXIT };

  Option mSelectedOption = Option::PLAY;

  MainMenu() = default;
  ~MainMenu() override = default;

  void initialise() override { mSelectedOption = Option::PLAY; }

  void processInput(float /*deltaTime*/) override {
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
      mSelectedOption = Option::PLAY;
    } else if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
      mSelectedOption = Option::EXIT;
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
      if (mSelectedOption == Option::PLAY) {
        startGame();
      } else if (mSelectedOption == Option::EXIT) {
        gAppStatus = TERMINATED;
      }
    }
  }

  void update(float /*deltaTime*/) override {}

  void render() override {
    ClearBackground(mBackgroundColor);

    const float x = mOrigin.x;
    const float y = mOrigin.y;

    DrawTexturePro(
        gMenuTexture,
        {.x = 0.0f,
         .y = 0.0f,
         .width = static_cast<float>(gMenuTexture.width),
         .height = static_cast<float>(gMenuTexture.height)},
        {.x = x,
         .y = y,
         .width = static_cast<float>(gMenuTexture.width),
         .height = static_cast<float>(gMenuTexture.height)},
        {.x = 0.0f, .y = 0.0f},
        0.0f,
        WHITE
    );

    const Texture2D& selector = (mSelectedOption == Option::PLAY)
                                    ? gSelectPlayTexture
                                    : gSelectExitTexture;
    DrawTexturePro(
        selector,
        {.x = 0.0f,
         .y = 0.0f,
         .width = static_cast<float>(selector.width),
         .height = static_cast<float>(selector.height)},
        {.x = x,
         .y = y,
         .width = static_cast<float>(selector.width),
         .height = static_cast<float>(selector.height)},
        {.x = 0.0f, .y = 0.0f},
        0.0f,
        WHITE
    );
  }

  void renderUI() override {}

  void shutdown() override {}
};

struct EndScreen : public Scene {
  const Texture2D* mTexture;
  const Sound* mSound;
  bool mRetryRoom;

  EndScreen(
      const Texture2D* texture,
      const Sound* sound = nullptr,
      bool retryRoom = false
  ) :
      mTexture(texture),
      mSound(sound),
      mRetryRoom(retryRoom) {}
  ~EndScreen() override = default;

  void initialise() override {
    resetMenuCamera();
    if (mSound) {
      PlaySound(*mSound);
    }
  }

  void processInput(float /*deltaTime*/) override {
    if (IsKeyPressed(KEY_ENTER)) {
      if (mRetryRoom) {
        retryLastRoom();
      } else {
        reset();
      }
    }
  }

  void update(float /*deltaTime*/) override {}

  void render() override {
    ClearBackground(mBackgroundColor);
    if (mTexture) {
      const float width = static_cast<float>(mTexture->width);
      const float height = static_cast<float>(mTexture->height);
      DrawTexturePro(
          *mTexture,
          {.x = 0.0f, .y = 0.0f, .width = width, .height = height},
          {.x = mOrigin.x, .y = mOrigin.y, .width = width, .height = height},
          {.x = 0.0f, .y = 0.0f},
          0.0f,
          WHITE
      );
    }
  }

  void renderUI() override {}

  void shutdown() override {}
};