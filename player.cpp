#include "player.hpp"

#include "context.hpp"

PlayerAtlas::PlayerAtlas(
    const Texture2D* idleTexture,
    const Texture2D* runTexture,
    const Texture2D* risingTexture,
    const Texture2D* fallingTexture,
    const Texture2D* crouchIdleTexture,
    const Texture2D* crouchWalkTexture,
    const Texture2D* attackTexture,
    const Texture2D* rollTexture,
    const Texture2D* hurtTexture,
    double fps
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

void PlayerAtlas::setState(PlayerState state, bool facingRight) {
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

void PlayerAtlas::tick(double deltaTime) {
  AnimatedSprite* sprite = mSprites[mCurrentState].get();
  if (sprite) {
    sprite->tick(deltaTime);
  }
}

void PlayerAtlas::render(
    Vector2 renderLocation, Vector2 scale, bool mirror
) const {
  AnimatedSprite* sprite = mSprites[mCurrentState].get();
  if (!sprite) return;
  sprite->mTint = mTint;
  sprite->render(renderLocation, scale, mirror || !mFacingRight);
}

Player::Player() :
    PhysicsEntity(
        {.x = 0.0f, .y = 0.0f},
        nullptr,
        std::make_unique<RectangleHitbox>(
            Vector2{.x = 10.0f, .y = 26.0f},
            Vector2{.x = 7.0f, .y = 8.0f},
            PLAYER
        )
    ) {
  mMaxHp = PLAYER_MAX_HP;
  mHp = mMaxHp;
}

void Player::takeDamage(float knockbackVelocityX) {
  mAttackTimer = 0.0f;
  mAttackHitboxSpawned = false;
  mAttacks.clear();
  mRollTimer = 0.0f;
  mRollDelayFrames = 0;
  mJumpBufferTimer = 0.0f;
  mAttackBufferTimer = 0.0f;
  mRollBufferTimer = 0.0f;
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

void Player::processInput() {
  if (IsKeyPressed(KEY_C)) {
    mRollBufferTimer = ROLL_BUFFER_DURATION;
  }
  if (IsKeyPressed(KEY_Z) && !mInTrigger) {
    mJumpBufferTimer = JUMP_BUFFER_DURATION;
  }
  if (IsKeyPressed(KEY_X)) {
    mAttackBufferTimer = ATTACK_BUFFER_DURATION;
  }

  if (mHurtTimer > 0.0f) {
    mVelocity.x = 0.0f;
    return;
  }

  if (mRollDelayFrames > 0) {
    if (IsKeyDown(KEY_LEFT) && !IsKeyDown(KEY_RIGHT)) {
      mFacingRight = false;
    } else if (IsKeyDown(KEY_RIGHT) && !IsKeyDown(KEY_LEFT)) {
      mFacingRight = true;
    }
    mRollDelayFrames--;
    if (mRollDelayFrames == 0) {
      mRollTimer = mRollDuration;
      mRollCooldown = mRollCooldownDuration;
      mInvunerable = true;
      mAttackTimer = 0.0f;
      mAttackHitboxSpawned = false;
      mAttacks.clear();
    }
  } else if (
      mRollBufferTimer > 0.0f && mRollCooldown <= 0.0f && mRollTimer <= 0.0f &&
      mIsGrounded
  ) {
    mRollDelayFrames = ROLL_DELAY_FRAMES;
    mRollBufferTimer = 0.0f;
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

  if (mJumpBufferTimer > 0.0f && mIsGrounded && !mInTrigger) {
    mVelocity.y = mJumpSpeed;
    mIsGrounded = false;
    mJumpBufferTimer = 0.0f;
  }

  if (mAttackBufferTimer > 0.0f && mAttackCooldown <= 0.0f && mIsGrounded) {
    mAttackTimer = mAttackDuration;
    mAttackCooldown = mAttackCooldownDuration;
    mAttackHitboxSpawned = false;
    mAttackBufferTimer = 0.0f;
    if (mPlayerAtlas && mPlayerAtlas->mSprites[PlayerState::ATTACK]) {
      mPlayerAtlas->mSprites[PlayerState::ATTACK]->mCurrentFrame = 0;
      mPlayerAtlas->mSprites[PlayerState::ATTACK]->mElapsedTime = 0.0;
    }
  }
}

void Player::update(
    float deltaTime, const std::vector<Platform>& platforms, GameContext& ctx
) {
  if (mAttackTimer > 0.0f) {
    mAttackTimer -= deltaTime;
    if (mAttackTimer < 0.0f) mAttackTimer = 0.0f;
    if (mPlayerAtlas && mPlayerAtlas->mSprites[PlayerState::ATTACK]) {
      const int frame =
          mPlayerAtlas->mSprites[PlayerState::ATTACK]->mCurrentFrame;
      if (!mAttackHitboxSpawned && frame >= 3) {
        mAttackHitboxSpawned = true;
        PlaySound(ctx.mAirSwingSound);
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
  if (mJumpBufferTimer > 0.0f) {
    mJumpBufferTimer -= deltaTime;
    if (mJumpBufferTimer < 0.0f) mJumpBufferTimer = 0.0f;
  }
  if (mAttackBufferTimer > 0.0f) {
    mAttackBufferTimer -= deltaTime;
    if (mAttackBufferTimer < 0.0f) mAttackBufferTimer = 0.0f;
  }
  if (mRollBufferTimer > 0.0f) {
    mRollBufferTimer -= deltaTime;
    if (mRollBufferTimer < 0.0f) mRollBufferTimer = 0.0f;
  }

  updatePhysics(deltaTime, platforms);
}

void Player::updateAnimationState() const {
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
