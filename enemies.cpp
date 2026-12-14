#include "enemies.hpp"

#include <cmath>
#include <utility>

#include "context.hpp"
#include "dialogues.hpp"
#include "levels.hpp"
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
  if (mBossAtlas) mBossAtlas->setState(BOSS_IDLE, mFacingRight);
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
  int choice = randi(0, 1);
  while (choice == mLastAttack && mConsecutiveAttackCount >= 2) {
    choice = randi(0, 1);
  }
  if (choice == mLastAttack) {
    mConsecutiveAttackCount++;
  } else {
    mLastAttack = choice;
    mConsecutiveAttackCount = 1;
  }
  if (choice == 0) {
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

  if (!mActive) {
    mVelocity.x = 0.0f;
    mFacingRight = dx >= 0.0f;
    if (mBossAtlas) mBossAtlas->setState(BOSS_IDLE, mFacingRight);
    const float dist = std::hypot(dx, playerPos.y - mPosition.y);
    if (dist <= AGGRO_RANGE) {
      mActive = true;
      enterIdle();
      ctx.mDialogue.start(Dialogues::BOSS_1_INTRO, ctx, [&ctx]() {
        ctx.switchBGM(&ctx.mBGM, 0.0f);
      });
    }
    return;
  }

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
    mBossAtlas(atlas),
    mCenterX(position.x) {
  mMaxHp = BOSS2_MAX_HP;
  mHp = mMaxHp;
  enterIdle();
}

void Boss2::enterIdle() {
  mBehaviorState = BEHAVIOR_IDLE;
  mStateTimer = IDLE_DURATION;
  mVelocity.x = 0.0f;
  mPosition.x = mCenterX;
  if (mBossAtlas) {
    mBossAtlas->setState(BOSS_IDLE, mFacingRight);
  }
}

void Boss2::enterAttack() {
  mBehaviorState = BEHAVIOR_ATTACK;
  mAttackPhase = ATTACK_DASH_OUT;
  mStateTimer = DASH_ANIM_DURATION;
  mVelocity.x = 0.0f;
  if (mBossAtlas) {
    mBossAtlas->setState(BOSS_DASH, mFacingRight);
    if (mBossAtlas->mSprites[BOSS_DASH]) {
      mBossAtlas->mSprites[BOSS_DASH]->mCurrentFrame = 0;
      mBossAtlas->mSprites[BOSS_DASH]->mElapsedTime = 0.0;
    }
  }
}

void Boss2::startDashAttack(GameContext& ctx) {
  mCurrentAttack = DASH_ATTACK;
  mAttackPhase = ATTACK_ACTIVE;
  mStateTimer = DASH_ATTACK_WINDUP;
  mDashAttackTeleported = false;
  mAttackHitboxSpawned = false;
  mAttacks.clear();

  // Step 1: Teleport to the left edge of the platform and face right
  float leftEdgeX = -144.0f;
  if (auto* level = dynamic_cast<LevelDomainExp2*>(ctx.mCurrentScene)) {
    if (!level->mPlatforms.empty()) {
      const Platform& floor = level->mPlatforms[0];
      leftEdgeX = floor.mPosition.x + floor.mHitbox.mOffset.x -
                  floor.mHitbox.mDim.x / 2.0f + 16.0f;
    }
    // Spawn warning signs in front of the boss within DASH_ATTACK_RANGE
    level->spawnDashAttackSlashes(leftEdgeX, DASH_ATTACK_RANGE);
  }

  mPosition.x = leftEdgeX;
  mFacingRight = true;

  // Hold the first frame of ATTACK1 for 2 seconds while warning signs blink
  if (mBossAtlas) {
    mBossAtlas->setState(BOSS_ATTACK1, mFacingRight);
    if (mBossAtlas->mSprites[BOSS_ATTACK1]) {
      mBossAtlas->mSprites[BOSS_ATTACK1]->mCurrentFrame = 0;
      mBossAtlas->mSprites[BOSS_ATTACK1]->mElapsedTime = 0.0;
    }
  }
}

void Boss2::startShingShingShing(GameContext& ctx) {
  mCurrentAttack = SHING_SHING_SHING;
  mAttackPhase = ATTACK_ACTIVE;
  mStateTimer = SHING_ATTACK_DURATION;
  mAttackElapsed = 0.0f;
  mSlashSpawnTimer = 0.0f;
  mFirstSlashActivated = false;
  mSlashAnimIndex = 0;
  while (!mSlashActivationTimes.empty()) {
    mSlashActivationTimes.pop();
  }

  // Stand on the right edge of the platform facing left
  float rightEdgeX = 144.0f;
  if (auto* level = dynamic_cast<LevelDomainExp2*>(ctx.mCurrentScene)) {
    if (!level->mPlatforms.empty()) {
      const Platform& floor = level->mPlatforms[0];
      rightEdgeX = floor.mPosition.x + floor.mHitbox.mOffset.x +
                   floor.mHitbox.mDim.x / 2.0f - 16.0f;
    }
  }
  mPosition.x = rightEdgeX;
  mFacingRight = false;

  if (mBossAtlas) {
    mBossAtlas->setState(BOSS_ATTACK3, mFacingRight);
    if (mBossAtlas->mSprites[BOSS_ATTACK3]) {
      mBossAtlas->mSprites[BOSS_ATTACK3]->mCurrentFrame = 0;
      mBossAtlas->mSprites[BOSS_ATTACK3]->mElapsedTime = 0.0;
    }
  }
}

void Boss2::onHit(float /*knockbackDir*/, GameContext& ctx) {
  if (mBehaviorState != BEHAVIOR_IDLE) return;
  PlaySound(ctx.mSwordClashSound);
  mBlockVisualTimer = BLOCK_DURATION;
  if (mBossAtlas) {
    mBossAtlas->setState(BOSS_BLOCK, mFacingRight);
    if (mBossAtlas->mSprites[BOSS_BLOCK]) {
      mBossAtlas->mSprites[BOSS_BLOCK]->mCurrentFrame = 0;
      mBossAtlas->mSprites[BOSS_BLOCK]->mElapsedTime = 0.0;
    }
  }
}

void Boss2::updateBehavior(
    float deltaTime, Vector2 playerPos, GameContext& ctx
) {
  mVelocity.x = 0.0f;
  if (mBlockVisualTimer > 0.0f) {
    mBlockVisualTimer -= deltaTime;
  }

  switch (mBehaviorState) {
    case BEHAVIOR_IDLE: {
      mFacingRight = (playerPos.x - mPosition.x) >= 0.0f;
      if (mBossAtlas) {
        mBossAtlas->setState(
            mBlockVisualTimer > 0.0f ? BOSS_BLOCK : BOSS_IDLE, mFacingRight
        );
      }
      mStateTimer -= deltaTime;
      if (mStateTimer <= 0.0f) {
        mBlockVisualTimer = 0.0f;
        enterAttack();
      }
      break;
    }
    case BEHAVIOR_ATTACK: {
      switch (mAttackPhase) {
        case ATTACK_DASH_OUT: {
          // play the first 2 frames of the dash animation, then pick an attack
          mStateTimer -= deltaTime;
          if (mStateTimer <= 0.0f) {
            int choice = randi(0, 1);
            while (choice == mLastAttack && mConsecutiveAttackCount >= 2) {
              choice = randi(0, 1);
            }
            if (choice == mLastAttack) {
              mConsecutiveAttackCount++;
            } else {
              mLastAttack = choice;
              mConsecutiveAttackCount = 1;
            }
            switch (choice) {
              case 0:
                startDashAttack(ctx);
                break;
              case 1:
                startShingShingShing(ctx);
                break;
              default:
                break;
            }
          }
          break;
        }
        case ATTACK_ACTIVE: {
          if (mCurrentAttack == DASH_ATTACK) {
            if (!mDashAttackTeleported) {
              // hold the first frame of ATTACK1 during the 2-second windup
              if (mBossAtlas && mBossAtlas->mSprites[BOSS_ATTACK1]) {
                mBossAtlas->mSprites[BOSS_ATTACK1]->mCurrentFrame = 0;
                mBossAtlas->mSprites[BOSS_ATTACK1]->mElapsedTime = 0.0;
              }
              mStateTimer -= deltaTime;
              if (mStateTimer <= 0.0f) {
                // step 2: teleport forward DASH_ATTACK_RANGE; the warning
                // signs spawned in step 1 transition into active slashes at
                // 2.0s, and the boss finishes playing ATTACK1 before dashing
                // back
                mDashAttackTeleported = true;
                mPosition.x += DASH_ATTACK_RANGE;
                mStateTimer =
                    static_cast<float>(BossAtlas::ATTACK1_FRAMES - 1) / 12.0f;
              }
            } else {
              if (mBossAtlas && mBossAtlas->mSprites[BOSS_ATTACK1]) {
                const int frame =
                    mBossAtlas->mSprites[BOSS_ATTACK1]->mCurrentFrame;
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
                mAttacks.clear();
                mAttackPhase = ATTACK_DASH_RETURN;
                mStateTimer = DASH_ANIM_DURATION;
                if (mBossAtlas) {
                  mBossAtlas->setState(BOSS_DASH, mFacingRight);
                  if (mBossAtlas->mSprites[BOSS_DASH]) {
                    mBossAtlas->mSprites[BOSS_DASH]->mCurrentFrame = 0;
                    mBossAtlas->mSprites[BOSS_DASH]->mElapsedTime = 0.0;
                  }
                }
              }
            }
          } else if (mCurrentAttack == SHING_SHING_SHING) {
            mAttackElapsed += deltaTime;
            if (!mFirstSlashActivated && mBossAtlas &&
                mBossAtlas->mSprites[BOSS_ATTACK3]) {
              mBossAtlas->mSprites[BOSS_ATTACK3]->mCurrentFrame = 0;
              mBossAtlas->mSprites[BOSS_ATTACK3]->mElapsedTime = 0.0;
            }

            if (mStateTimer > 0.0f) {
              mStateTimer -= deltaTime;
              mSlashSpawnTimer -= deltaTime;
              if (mSlashSpawnTimer <= 0.0f) {
                mSlashSpawnTimer += SHING_ATTACK_INTERVAL;
                if (auto* level =
                        dynamic_cast<LevelDomainExp2*>(ctx.mCurrentScene)) {
                  level->spawnSlashAtX(playerPos.x);
                  mSlashActivationTimes.push(
                      mAttackElapsed + 0.5f + DiagonalSlash::WINDUP_DURATION
                  );
                }
              }
            }

            while (!mSlashActivationTimes.empty() &&
                   mAttackElapsed >= mSlashActivationTimes.front()) {
              mSlashActivationTimes.pop();
              mFirstSlashActivated = true;
              if (mBossAtlas) {
                static constexpr std::array<std::pair<BossState, int>, 3>
                    ANIMS = {{
                        {BOSS_ATTACK3, 2},
                        {BOSS_ATTACK2, 3},
                        {BOSS_ATTACK1, 4},
                    }};
                const auto [state, frame] = ANIMS[mSlashAnimIndex];
                mSlashAnimIndex = (mSlashAnimIndex + 1) % 3;
                mBossAtlas->setState(state, mFacingRight);
                if (mBossAtlas->mSprites[state]) {
                  mBossAtlas->mSprites[state]->mCurrentFrame = frame;
                  mBossAtlas->mSprites[state]->mElapsedTime = 0.0;
                }
                mAttacks.clear();
                mAttacks.emplace_back(
                    Vector2{.x = 44.0f, .y = 28.0f},
                    Vector2{.x = mFacingRight ? 18.0f : -22.0f, .y = 6.0f},
                    HitboxType::ENEMY_ATTACK
                );
              }
            }

            if (mBossAtlas && mBossAtlas->mSprites[mBossAtlas->mCurrentState] &&
                mBossAtlas->mSprites[mBossAtlas->mCurrentState]->mCurrentFrame >
                    5) {
              mAttacks.clear();
            }

            if (mStateTimer <= 0.0f && mSlashActivationTimes.empty()) {
              mAttacks.clear();
              mAttackPhase = ATTACK_DASH_RETURN;
              mStateTimer = DASH_ANIM_DURATION;
              if (mBossAtlas) {
                mBossAtlas->setState(BOSS_DASH, mFacingRight);
                if (mBossAtlas->mSprites[BOSS_DASH]) {
                  mBossAtlas->mSprites[BOSS_DASH]->mCurrentFrame = 0;
                  mBossAtlas->mSprites[BOSS_DASH]->mElapsedTime = 0.0;
                }
              }
            }
          }
          break;
        }
        case ATTACK_DASH_RETURN: {
          // play the first 2 frames of the dash animation, then return to idle
          mStateTimer -= deltaTime;
          if (mStateTimer <= 0.0f) {
            enterIdle();
          }
          break;
        }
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

CrowbarAtlas::CrowbarAtlas(
    const Texture2D* idleTexture,
    const Texture2D* runTexture,
    const Texture2D* attackTexture,
    double fps
) :
    Renderable(idleTexture) {
  mSprites[CrowbarState::CROWBAR_IDLE] =
      std::make_unique<AnimatedSprite>(idleTexture, IDLE_FRAMES, fps, true);
  mSprites[CrowbarState::CROWBAR_RUN] =
      std::make_unique<AnimatedSprite>(runTexture, RUN_FRAMES, fps, true);
  mSprites[CrowbarState::CROWBAR_ATTACK] = std::make_unique<AnimatedSprite>(
      attackTexture, ATTACK_FRAMES, fps, false, Vector2{.x = 8.0f, .y = 8.0f}
  );
}

void CrowbarAtlas::setState(CrowbarState state, bool facingRight) {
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

void CrowbarAtlas::tick(double deltaTime) {
  AnimatedSprite* sprite = mSprites[mCurrentState].get();
  if (sprite) {
    sprite->tick(deltaTime);
  }
}

void CrowbarAtlas::render(
    Vector2 renderLocation, Vector2 scale, bool mirror
) const {
  const AnimatedSprite* sprite = mSprites[mCurrentState].get();
  if (!sprite) return;
  sprite->render(renderLocation, scale, mirror || !mFacingRight);
}

CrowbarEnemy::CrowbarEnemy(
    const Texture2D* idleTexture,
    const Texture2D* runTexture,
    const Texture2D* attackTexture,
    Vector2 position
) :
    PhysicsEntity(
        position,
        nullptr,
        std::make_unique<RectangleHitbox>(
            Vector2{.x = 14.0f, .y = 26.0f},
            Vector2{.x = 0.0f, .y = 3.0f},
            HitboxType::ENEMY
        )
    ),
    mCrowbarAtlas(idleTexture, runTexture, attackTexture) {
  mMaxHp = CROWBAR_ENEMY_MAX_HP;
  mHp = mMaxHp;
  enterIdle();
}

void CrowbarEnemy::enterIdle() {
  mBehaviorState = BEHAVIOR_IDLE;
  mVelocity.x = 0.0f;
  mTelegraphTimer = 0.0f;
  mAttackHitboxSpawned = false;
  mAttacks.clear();
  mCrowbarAtlas.setState(CROWBAR_IDLE, mFacingRight);
}

void CrowbarEnemy::enterFollowing() {
  mBehaviorState = BEHAVIOR_FOLLOWING;
  mAttackHitboxSpawned = false;
  mAttacks.clear();
  mCrowbarAtlas.setState(CROWBAR_RUN, mFacingRight);
}

void CrowbarEnemy::enterAttacking() {
  mBehaviorState = BEHAVIOR_ATTACKING;
  mVelocity.x = 0.0f;
  mTelegraphTimer = ATTACK_TELEGRAPH_DURATION;
  mStateTimer = ATTACK_DURATION;
  mAttackHitboxSpawned = false;
  mAttacks.clear();
  mCrowbarAtlas.setState(CROWBAR_ATTACK, mFacingRight);
  if (mCrowbarAtlas.mSprites[CROWBAR_ATTACK]) {
    mCrowbarAtlas.mSprites[CROWBAR_ATTACK]->mCurrentFrame = 0;
    mCrowbarAtlas.mSprites[CROWBAR_ATTACK]->mElapsedTime = 0.0;
  }
}

void CrowbarEnemy::updateBehavior(
    float deltaTime, Vector2 playerPos, GameContext& ctx
) {
  const float dx = playerPos.x - mPosition.x;
  const float dy = playerPos.y - mPosition.y;
  const float dist = std::hypot(dx, dy);

  if (!ctx.mGameState.mEncounteredCrowbar && dist <= FOLLOW_RANGE) {
    ctx.mGameState.mEncounteredCrowbar = true;
    mFacingRight = dx >= 0.0f;
    mCrowbarAtlas.setState(CROWBAR_IDLE, mFacingRight);
    ctx.mDialogue.start(Dialogues::CROWBAR_FIRST_ENCOUNTER, ctx);
    return;
  }

  switch (mBehaviorState) {
    case BEHAVIOR_IDLE: {
      mVelocity.x = 0.0f;
      mCrowbarAtlas.setState(CROWBAR_IDLE, mFacingRight);
      if (dist <= ATTACK_RANGE) {
        mFacingRight = dx >= 0.0f;
        enterAttacking();
      } else if (dist <= FOLLOW_RANGE) {
        mFacingRight = dx >= 0.0f;
        enterFollowing();
      }
      break;
    }
    case BEHAVIOR_FOLLOWING: {
      if (dist <= ATTACK_RANGE) {
        mFacingRight = dx >= 0.0f;
        enterAttacking();
        break;
      }
      if (dist > FOLLOW_RANGE) {
        enterIdle();
        break;
      }
      mFacingRight = dx >= 0.0f;
      if (mIsGrounded && mHasGroundBounds) {
        const RectangleHitbox* hitbox = getHitbox();
        const float halfW = hitbox ? hitbox->mDim.x / 2.0f : 0.0f;
        const float centerX = mPosition.x + (hitbox ? hitbox->mOffset.x : 0.0f);
        if ((mFacingRight && centerX + halfW >= mGroundRight) ||
            (!mFacingRight && centerX - halfW <= mGroundLeft)) {
          mVelocity.x = 0.0f;
          mCrowbarAtlas.setState(CROWBAR_IDLE, mFacingRight);
          break;
        }
      }
      mVelocity.x = (mFacingRight ? 1.0f : -1.0f) * RUN_SPEED;
      mCrowbarAtlas.setState(CROWBAR_RUN, mFacingRight);
      break;
    }
    case BEHAVIOR_ATTACKING: {
      mVelocity.x = 0.0f;
      if (mTelegraphTimer > 0.0f) {
        mTelegraphTimer -= deltaTime;
        break;
      }
      if (mCrowbarAtlas.mSprites[CROWBAR_ATTACK]) {
        const int frame = mCrowbarAtlas.mSprites[CROWBAR_ATTACK]->mCurrentFrame;
        if (!mAttackHitboxSpawned && frame >= 3) {
          mAttackHitboxSpawned = true;
          PlaySound(ctx.mCrowbarSwingSound);
          mAttacks.clear();
          mAttacks.emplace_back(
              Vector2{.x = 34.0f, .y = 26.0f},
              Vector2{.x = mFacingRight ? 15.0f : -15.0f, .y = 3.0f},
              HitboxType::ENEMY_ATTACK
          );
        }
        if (frame > 4) {
          mAttacks.clear();
        }
      }
      mStateTimer -= deltaTime;
      if (mStateTimer <= 0.0f) {
        enterIdle();
      }
      break;
    }
  }
}

void CrowbarEnemy::tick(double deltaTime) {
  if (mTelegraphTimer > 0.0f) return;
  mCrowbarAtlas.tick(deltaTime);
}

void CrowbarEnemy::render(double /*deltaTime*/, const GameContext& ctx) {
  mCrowbarAtlas.render(
      {.x = mPosition.x - 24.0f, .y = mPosition.y - 24.0f},
      {.x = 1.0f, .y = 1.0f}
  );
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

DoorBlockerEntity::DoorBlockerEntity(
    const Texture2D* idleTexture, Vector2 position
) :
    PhysicsEntity(
        position,
        nullptr,
        std::make_unique<RectangleHitbox>(
            Vector2{.x = 10.0f, .y = 26.0f},
            Vector2{.x = 7.0f, .y = 8.0f},
            HitboxType::ENEMY
        )
    ),
    mIdleSprite(idleTexture, PlayerAtlas::IDLE_FRAMES, 10.0, true) {
  mMaxHp = 1;
  mHp = 1;
  mIdleSprite.mTint = NAVY_BLACK;
}

void DoorBlockerEntity::updateBehavior(
    float /*deltaTime*/, Vector2 /*playerPos*/, GameContext& /*ctx*/
) {
  mVelocity.x = 0.0f;
}

void DoorBlockerEntity::tick(double deltaTime) {
  mIdleSprite.tick(deltaTime);
}

void DoorBlockerEntity::render(double /*deltaTime*/, const GameContext& ctx) {
  const RectangleHitbox* hitbox = getHitbox();
  const float halfH = hitbox ? hitbox->mDim.y / 2.0f : 7.0f;
  mIdleSprite.render(
      {.x = mPosition.x - 16.0f, .y = mPosition.y + halfH - 32.0f},
      {.x = 1.0f, .y = 1.0f}
  );
#ifdef DEBUG
  if (mHitbox) {
    mHitbox->render(mPosition, ctx.mPixelTexture);
  }
#else
  (void)ctx;
#endif
}
