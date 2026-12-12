#include "enemies.hpp"

#include <cmath>

#include "context.hpp"
#include "utils.hpp"

BossAtlas::BossAtlas(
    const Texture2D* idleTexture,
    const Texture2D* walkTexture,
    const Texture2D* runTexture,
    const Texture2D* dashTexture,
    const Texture2D* attack1Texture,
    const Texture2D* attack2Texture,
    const Texture2D* attack3Texture,
    const Texture2D* blockTexture,
    double fps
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
      attack1Texture, ATTACK1_FRAMES, fps, false, Vector2{.x = 0.0f, .y = 32.0f}
  );
  mSprites[BossState::BOSS_ATTACK2] = std::make_unique<AnimatedSprite>(
      attack2Texture, ATTACK2_FRAMES, fps, false, Vector2{.x = 0.0f, .y = 32.0f}
  );
  mSprites[BossState::BOSS_ATTACK3] = std::make_unique<AnimatedSprite>(
      attack3Texture, ATTACK3_FRAMES, fps, false, Vector2{.x = 0.0f, .y = 32.0f}
  );
  mSprites[BossState::BOSS_BLOCK] = std::make_unique<AnimatedSprite>(
      blockTexture, BLOCK_FRAMES, fps, false, Vector2{.x = 0.0f, .y = 32.0f}
  );
}

void BossAtlas::setState(BossState state, bool facingRight) {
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

void BossAtlas::tick(double deltaTime) {
  AnimatedSprite* sprite = mSprites[mCurrentState].get();
  if (sprite) {
    sprite->tick(deltaTime);
  }
}

void BossAtlas::render(
    Vector2 renderLocation, Vector2 scale, bool mirror
) const {
  const AnimatedSprite* sprite = mSprites[mCurrentState].get();
  if (!sprite) return;
  sprite->render(renderLocation, scale, mirror || !mFacingRight);
}

Boss1::Boss1(BossAtlas* atlas, Vector2 position) :
    PhysicsEntity(
        position,
        nullptr,
        std::make_unique<RectangleHitbox>(
            Vector2{.x = 16.0f, .y = 32.0f},
            Vector2{.x = -2.0f, .y = 8.0f},
            HitboxType::ENEMY
        )
    ),
    mBossAtlas(atlas) {
  mMaxHp = BOSS_MAX_HP;
  mHp = mMaxHp;
  enterIdle();
}

void Boss1::enterIdle() {
  mBehaviorState = BEHAVIOR_IDLE;
  mStateTimer = randf(IDLE_MIN_DURATION, IDLE_MAX_DURATION);
  mAttackHitboxSpawned = false;
  mAttacks.clear();
}

void Boss1::startRandomAttack() {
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

void Boss1::updateBehavior(
    float deltaTime, Vector2 playerPos, GameContext& ctx
) {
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
          if (std::fabs(dx) > DASH_MIN_RANGE) {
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
          PlaySound(ctx.mSwordSwingSound);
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
          PlaySound(ctx.mSwordSwingSound);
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
          PlaySound(ctx.mSwordSwingSound);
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

void Boss1::tick(double deltaTime) {
  if (mTelegraphTimer > 0.0f) return;
  if (mBossAtlas) {
    mBossAtlas->tick(deltaTime);
  }
}

void Boss1::render(double /*deltaTime*/, const GameContext& ctx) {
  if (mBossAtlas) {
    mBossAtlas->render(
        {.x = mPosition.x - 48.0f, .y = mPosition.y - 24.0f},
        {.x = 1.0f, .y = 1.0f}
    );
  }
#ifdef DEBUG
  if (mHitbox) {
    mHitbox->render(mPosition, ctx.mPixelTexture);
  }
  for (const Attack& attack : mAttacks) {
    attack.render(mPosition, ctx.mPixelTexture);
  }
#else
  (void)ctx;
#endif
}

Boss2::Boss2(BossAtlas* atlas, Vector2 position) :
    PhysicsEntity(
        position,
        nullptr,
        std::make_unique<RectangleHitbox>(
            Vector2{.x = 16.0f, .y = 32.0f},
            Vector2{.x = -2.0f, .y = 8.0f},
            HitboxType::ENEMY
        )
    ),
    mBossAtlas(atlas) {
  mMaxHp = BOSS2_MAX_HP;
  mHp = mMaxHp;
  enterIdle();
}

void Boss2::enterIdle() {
  mBehaviorState = BEHAVIOR_IDLE;
  mStateTimer = 0.0f;
  mVelocity.x = 0.0f;
  if (mBossAtlas) {
    mBossAtlas->setState(BOSS_IDLE, mFacingRight);
  }
}

void Boss2::onHit(float /*knockbackDir*/, GameContext& ctx) {
  PlaySound(ctx.mSwordClashSound);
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

void Boss2::updateBehavior(
    float deltaTime, Vector2 playerPos, GameContext& /*ctx*/
) {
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

void Boss2::tick(double deltaTime) {
  if (mBossAtlas) {
    mBossAtlas->tick(deltaTime);
  }
}

void Boss2::render(double /*deltaTime*/, const GameContext& ctx) {
  if (mBossAtlas) {
    mBossAtlas->render(
        {.x = mPosition.x - 48.0f, .y = mPosition.y - 24.0f},
        {.x = 1.0f, .y = 1.0f}
    );
  }
#ifdef DEBUG
  if (mHitbox) {
    mHitbox->render(mPosition, ctx.mPixelTexture);
  }
  for (const Attack& attack : mAttacks) {
    attack.render(mPosition, ctx.mPixelTexture);
  }
#else
  (void)ctx;
#endif
}

