#include "levels.hpp"

#include <cmath>
#include <print>

#include "context.hpp"
#include "dialogues.hpp"
#include "enemies.hpp"
#include "utils.hpp"
#include "variables.hpp"

GameLevel::GameLevel(
    GameContext& ctx,
    std::vector<Platform> platforms,
    Vector2 spawnPosition,
    float fallBoundary,
    const Texture2D* bgTexture,
    const Texture2D* fgTexture,
    std::function<void(GameLevel&)> onInit,
    Color backgroundColor
) :
    Scene(ctx),
    mPlatforms(std::move(platforms)),
    mSpawnPosition(spawnPosition),
    mFallBoundary(fallBoundary),
    mBgTexture(bgTexture),
    mFgTexture(fgTexture),
    mOnInit(std::move(onInit)) {
  mBackgroundColor = backgroundColor;
  mPlayer.mPlayerAtlas = mCtx.mCatAtlas.get();
}

void GameLevel::defeatEnemy(size_t index) {
  if (index >= mEnemies.size()) return;
  mEnemies.erase(mEnemies.begin() + static_cast<ptrdiff_t>(index));
}

void LevelExterior::renderForeground() const {
  GameLevel::renderForeground();
  const Texture2D& ffg = mCtx.mExteriorFfgTexture;
  if (ffg.width <= 0 || ffg.height <= 0) return;

  constexpr float PARALLAX_FACTOR = 0.25f;
  const float w = static_cast<float>(ffg.width);
  const float h = static_cast<float>(ffg.height);
  const float offsetX = -mCtx.mCamera.target.x * PARALLAX_FACTOR;
  const float offsetY = -mCtx.mCamera.target.y * PARALLAX_FACTOR;

  DrawTexturePro(
      ffg,
      Rectangle{.x = 0.0f, .y = 0.0f, .width = w, .height = h},
      Rectangle{
          .x = -w / 2.0f + offsetX,
          .y = -h / 2.0f + offsetY,
          .width = w,
          .height = h,
      },
      Vector2{.x = 0.0f, .y = 0.0f},
      0.0f,
      WHITE
  );
}

void Level8thFloor::defeatEnemy(size_t index) {
  if (index >= mEnemies.size()) return;
  const Vector2 interactablePos = mEnemies[index]->mPosition;
  GameContext& ctx = mCtx;
  auto interactable = std::make_unique<Interactable>(
      interactablePos,
      std::make_unique<AnimatedSprite>(
          &mCtx.mBossKneelTexture,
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
      nullptr
  );
  Interactable* interactablePtr = interactable.get();
  interactable->mOnInteract = [&ctx, interactablePos, interactablePtr]() {
    interactablePtr->mEnabled = false;
    interactablePtr->mPlayerInRange = false;
    ctx.mDialogue.start(
        Dialogues::BOSS_1_DEFEAT, ctx, [&ctx, interactablePos]() {
          ctx.mTransition.start(
              ctx.mLevelDomainExp1.get(),
              ctx,
              TransitionOptions{
                  .mOutShader = &ctx.mExplodeShader,
                  .mInShader = &ctx.mFadeShader,
                  .mOutDuration = 1.2f,
                  .mInDuration = 0.15f,
                  .mColor = BLACK,
                  .mCenter = worldToScreenUV(
                      interactablePos,
                      ctx.mCamera,
                      SCREEN_WIDTH,
                      SCREEN_HEIGHT
                  ),
              }
          );
        }
    );
  };
  mInteractables.push_back(std::move(interactable));
  mEnemies.erase(mEnemies.begin() + static_cast<ptrdiff_t>(index));
}

void GameLevel::initialise() {
  mPlayer.mPlayerAtlas = mCtx.mCatAtlas.get();
  if (mPlayer.mPlayerAtlas) {
    mPlayer.mPlayerAtlas->mTint = NAVY_BLACK;
  }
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

void GameLevel::processInput(float /*deltaTime*/) {
  mPlayer.processInput();
}

void Level8thFloor::processInput(float deltaTime) {
  GameLevel::processInput(deltaTime);
  // temporary debug feature, remove later
  if (IsKeyPressed(KEY_END)) {
    while (!mEnemies.empty()) {
      mEnemies[0]->mHp = 0;
      defeatEnemy(0);
    }
  }
}

void LevelScaffolding::processInput(float deltaTime) {
  GameLevel::processInput(deltaTime);
  // temporary debug feature, remove later
  if (IsKeyPressed(KEY_END)) {
    mPlayer.mPosition = Vector2{.x = 1567.0f, .y = -341.5f};
    mPlayer.mVelocity = Vector2{.x = 0.0f, .y = 0.0f};
  }
}

void LevelClassroom::initialise() {
  mRollTutTimer = -1.0f;
  mEndTutTimer = -1.0f;
  GameLevel::initialise();
}

void LevelClassroom::processInput(float deltaTime) {
  GameLevel::processInput(deltaTime);
  // temporary debug feature, remove later
  if (IsKeyPressed(KEY_END)) {
    mCtx.mCurrentScene = mCtx.mLevelHallway.get();
    mCtx.mCurrentScene->initialise();
    mCtx.setupGameCamera(mCtx.mCurrentScene);
  }
}

void LevelClassroom::update(float deltaTime) {
  GameLevel::update(deltaTime);
  if (mCtx.mCurrentScene != this || mCtx.mAppStatus != RUNNING) return;
  if (mRollTutTimer >= 0.0f) {
    mRollTutTimer -= deltaTime;
    if (mRollTutTimer <= 0.0f) {
      mRollTutTimer = -1.0f;
      mCtx.mDialogue.start(Dialogues::CLASSROOM_TUT_ROLL, mCtx, [this]() {
        mEndTutTimer = 2.0f;
      });
    }
  } else if (mEndTutTimer >= 0.0f) {
    mEndTutTimer -= deltaTime;
    if (mEndTutTimer <= 0.0f) {
      mEndTutTimer = -1.0f;
      mCtx.mDialogue.start(Dialogues::CLASSROOM_TUT_END, mCtx);
    }
  }
}

void LevelHallway::defeatEnemy(size_t index) {
  if (index < mEnemies.size() &&
      dynamic_cast<const DoorBlockerEntity*>(mEnemies[index].get())) {
    mCtx.mGameState.mDoorBlockerAlive = false;
  }
  GameLevel::defeatEnemy(index);
}

void LevelHallway::processInput(float deltaTime) {
  GameLevel::processInput(deltaTime);
  // temporary debug feature, remove later
  if (IsKeyPressed(KEY_END)) {
    mCtx.mCurrentScene = mCtx.mLevelExterior.get();
    mCtx.mCurrentScene->initialise();
    mCtx.setupGameCamera(mCtx.mCurrentScene);
  }
}

void LevelExterior::processInput(float deltaTime) {
  GameLevel::processInput(deltaTime);
  // temporary debug feature, remove later
  if (IsKeyPressed(KEY_END)) {
    mCtx.mCurrentScene = mCtx.mLevelScaffolding.get();
    mCtx.mCurrentScene->initialise();
    mCtx.setupGameCamera(mCtx.mCurrentScene);
  }
}

void GameLevel::updateTransition(float deltaTime) {
  for (std::unique_ptr<PhysicsEntity>& enemy : mEnemies) {
    enemy->updateBehavior(deltaTime, mPlayer.mPosition, mCtx);
    enemy->updatePhysics(deltaTime, mPlatforms);
    enemy->tick(deltaTime);
  }
  for (std::unique_ptr<Interactable>& interactable : mInteractables) {
    interactable->tick(deltaTime);
  }
}

void GameLevel::onFall() {
  mCtx.triggerFall();
}

void LevelScaffolding::onFall() {
  if (mCtx.mAppStatus == TRANSITION) return;
  GameContext& ctx = mCtx;
  ctx.mTransition.start(
      ctx.mLevelExterior.get(),
      ctx,
      TransitionOptions{
          .mOnSceneInit =
              [&ctx]() {
                ctx.mLevelExterior->mPlayer.mPosition =
                    Vector2{.x = -160.0f, .y = 191.0f};
              },
          .mOnComplete =
              [&ctx]() {
                ctx.mDialogue.start(Dialogues::SCAFFOLDING_FALL, ctx);
              },
      }
  );
}

void GameLevel::update(float deltaTime) {
  mPlayer.update(deltaTime, mPlatforms, mCtx);
  if (mPlayer.mPosition.y > mFallBoundary) {
    onFall();
    return;
  }
  mPlayer.updateAnimationState();
  if (mPlayer.mPlayerAtlas) {
    mPlayer.mPlayerAtlas->tick(deltaTime);
  }
  for (std::unique_ptr<PhysicsEntity>& enemy : mEnemies) {
    enemy->updateBehavior(deltaTime, mPlayer.mPosition, mCtx);
    enemy->updatePhysics(deltaTime, mPlatforms);
    enemy->tick(deltaTime);
    for (Attack& attack : enemy->mAttacks) {
      if (!mPlayer.mInvunerable && !attack.hasHit(&mPlayer) &&
          mPlayer.mHitbox &&
          attack.isColliding(
              enemy->mPosition, *mPlayer.mHitbox, mPlayer.mPosition
          )) {
        attack.markHit(&mPlayer);
        PlaySound(mCtx.mHurtSound);
        const float dir =
            (mPlayer.mPosition.x >= enemy->mPosition.x) ? 1.0f : -1.0f;
        mPlayer.takeDamage(dir * 120.0f);
        mCtx.mGameState.hp--;
        if (mCtx.mGameState.hp <= 0) {
          mCtx.mGameState.hp = 0;
          mCtx.triggerDead();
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
        enemy->onHit(dir, mCtx);
#ifdef DEBUG
        std::println("hit {}", static_cast<const void*>(enemy));
#endif
        if (enemy->takeDamage(1)) {
          defeatEnemy(i);
          if (mCtx.mCurrentScene != this) return;
          continue;
        }
      }
      i++;
    }
  }
  mPlayer.mInTrigger = false;
  for (std::unique_ptr<Interactable>& interactable : mInteractables) {
    interactable->tick(deltaTime);
    interactable->checkInteraction(mPlayer, mCtx);
    if (interactable->mPlayerInRange) {
      mPlayer.mInTrigger = true;
    }
  }
  mCtx.mDialogue.mJustClosed = false;
}

void GameLevel::renderBackground() const {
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

void GameLevel::renderForeground() const {
  if (mFgTexture) {
    DrawTexturePro(
        *mFgTexture,
        Rectangle{
            .x = 0.0f,
            .y = 0.0f,
            .width = static_cast<float>(mFgTexture->width),
            .height = static_cast<float>(mFgTexture->height),
        },
        Rectangle{
            .x = -static_cast<float>(mFgTexture->width) / 2.0f,
            .y = -static_cast<float>(mFgTexture->height) / 2.0f,
            .width = static_cast<float>(mFgTexture->width),
            .height = static_cast<float>(mFgTexture->height),
        },
        Vector2{.x = 0.0f, .y = 0.0f},
        0.0f,
        WHITE
    );
  }
}

void GameLevel::render() {
  ClearBackground(mBackgroundColor);
  renderBackground();
  /*
  for (const Platform& platform : mPlatforms) {
    drawRectangle(
        mCtx.mPixelTexture,
        {.x = platform.mPosition.x + platform.mHitbox.mOffset.x +
              platform.mHitbox.mDim.x / 2.0f,
         .y = platform.mPosition.y + platform.mHitbox.mOffset.y -
              platform.mHitbox.mDim.y / 2.0f},
        platform.mHitbox.mDim,
        WHITE
    );
  }
    */
  for (const std::unique_ptr<PhysicsEntity>& enemy : mEnemies) {
    enemy->render(0.0, mCtx);
  }
  for (const std::unique_ptr<Interactable>& interactable : mInteractables) {
    interactable->render(0.0, mCtx);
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
  renderForeground();
#ifdef DEBUG
  if (mPlayer.mHitbox) {
    mPlayer.mHitbox->render(mPlayer.mPosition, mCtx.mPixelTexture);
  }
  for (const Attack& attack : mPlayer.mAttacks) {
    attack.render(mPlayer.mPosition, mCtx.mPixelTexture);
  }
  for (const Platform& platform : mPlatforms) {
    platform.mHitbox.render(platform.mPosition, mCtx.mPixelTexture);
  }
#endif
}

void drawHpBar(
    const Texture2D& pixelTexture,
    float right,
    float top,
    float width,
    float height,
    float ratio
) {
  constexpr float BORDER = 4.0f;
  drawRectangle(
      pixelTexture,
      Vector2{.x = right + BORDER, .y = top - BORDER},
      Vector2{.x = width + BORDER * 2.0f, .y = height + BORDER * 2.0f},
      NAVY_BLACK
  );
  drawRectangle(
      pixelTexture,
      Vector2{.x = right, .y = top},
      Vector2{.x = width, .y = height},
      CREAM_WHITE
  );
  if (ratio > 0.0f) {
    const float innerW = width - BORDER * 2.0f;
    const float innerH = height - BORDER * 2.0f;
    const float fillW = innerW * ratio;
    const float innerLeft = right - width + BORDER;
    drawRectangle(
        pixelTexture,
        Vector2{.x = innerLeft + fillW, .y = top + BORDER},
        Vector2{.x = fillW, .y = innerH},
        NAVY_BLACK
    );
  }
}

void GameLevel::renderUI() {
  // player hp bar in top right
  const float playerBarW = 360.0f;
  const float playerBarH = 24.0f;
  const float playerMargin = 32.0f;
  const float playerBarRight = static_cast<float>(SCREEN_WIDTH) - playerMargin;
  const float playerHpRatio =
      (mCtx.mGameState.maxHp > 0)
          ? clamp(
                static_cast<float>(mCtx.mGameState.hp) /
                    static_cast<float>(mCtx.mGameState.maxHp),
                0.0f,
                1.0f
            )
          : 0.0f;
  drawHpBar(
      mCtx.mPixelTexture,
      playerBarRight,
      playerMargin,
      playerBarW,
      playerBarH,
      playerHpRatio
  );

  // boss hp bar across bottom
  if (!mEnemies.empty() && mEnemies[0] &&
      !dynamic_cast<const CrowbarEnemy*>(mEnemies[0].get()) &&
      !dynamic_cast<const DoorBlockerEntity*>(mEnemies[0].get())) {
    const PhysicsEntity* boss = mEnemies[0].get();
    const float bossMarginX = 120.0f;
    const float bossMarginBottom = 40.0f;
    const float bossBarW =
        static_cast<float>(SCREEN_WIDTH) - bossMarginX * 2.0f;
    const float bossBarH = 28.0f;
    const float bossBarY =
        static_cast<float>(SCREEN_HEIGHT) - bossMarginBottom - bossBarH;
    const float bossBarRight = static_cast<float>(SCREEN_WIDTH) - bossMarginX;
    const float bossHpRatio = (boss->mMaxHp > 0)
                                  ? clamp(
                                        static_cast<float>(boss->mHp) /
                                            static_cast<float>(boss->mMaxHp),
                                        0.0f,
                                        1.0f
                                    )
                                  : 0.0f;
    drawHpBar(
        mCtx.mPixelTexture,
        bossBarRight,
        bossBarY,
        bossBarW,
        bossBarH,
        bossHpRatio
    );
  }

  for (const std::unique_ptr<Interactable>& interactable : mInteractables) {
    if (interactable && interactable->mPlayerInRange) {
      float worldX = interactable->mPosition.x;
      float worldY = interactable->mPosition.y;
      if (const auto* rect = dynamic_cast<const RectangleHitbox*>(
              interactable->mHitbox.get()
          )) {
        worldX += rect->mOffset.x;
        worldY += rect->mOffset.y - rect->mDim.y / 2.0f;
      }
      const Vector2 uv = worldToScreenUV(
          {.x = worldX, .y = worldY}, mCtx.mCamera, SCREEN_WIDTH, SCREEN_HEIGHT
      );
      const float w = static_cast<float>(mCtx.mInteractTexture.width);
      const float h = static_cast<float>(mCtx.mInteractTexture.height);
      const float screenX = uv.x * static_cast<float>(SCREEN_WIDTH);
      const float screenY = uv.y * static_cast<float>(SCREEN_HEIGHT);
      DrawTexturePro(
          mCtx.mInteractTexture,
          Rectangle{.x = 0.0f, .y = 0.0f, .width = w, .height = h},
          Rectangle{
              .x = screenX - w / 2.0f,
              .y = screenY - h,
              .width = w,
              .height = h,
          },
          Vector2{.x = 0.0f, .y = 0.0f},
          0.0f,
          WHITE
      );
    }
  }
}

const Vector2* GameLevel::getCameraTarget() const {
  mCameraTarget = mPlayer.mPosition;
  if (const RectangleHitbox* hitbox = mPlayer.getHitbox()) {
    mCameraTarget.x += hitbox->mOffset.x;
    mCameraTarget.y += hitbox->mOffset.y;
  }
  return &mCameraTarget;
}

bool GameLevel::getCameraBounds(Rectangle& outBounds) const {
  if (!mBgTexture || mBgTexture->width <= 0 || mBgTexture->height <= 0) {
    return false;
  }
  const float w = static_cast<float>(mBgTexture->width);
  const float h = static_cast<float>(mBgTexture->height);
  outBounds = {
      .x = -w / 2.0f,
      .y = -h / 2.0f,
      .width = w,
      .height = h,
  };
  return true;
}

TimedGameLevel::TimedGameLevel(
    GameContext& ctx,
    std::vector<Platform> platforms,
    Vector2 spawnPosition,
    float duration,
    Scene* nextScene,
    TransitionOptions transitionOptions,
    float fallBoundary,
    const Texture2D* bgTexture,
    std::function<void(GameLevel&)> onInit
) :
    GameLevel(
        ctx,
        std::move(platforms),
        spawnPosition,
        fallBoundary,
        bgTexture,
        nullptr,
        std::move(onInit)
    ),
    mNextScene(nextScene),
    mDuration(duration),
    mTransitionOptions(transitionOptions) {}

void TimedGameLevel::initialise() {
  GameLevel::initialise();
  mElapsed = 0.0f;
  mTransitionTriggered = false;
}

void TimedGameLevel::triggerTransition() {
  if (mTransitionTriggered || !mNextScene) return;
  mTransitionTriggered = true;
  mCtx.mTransition.start(mNextScene, mCtx, mTransitionOptions);
}

void TimedGameLevel::tickTimer(float deltaTime) {
  if (mTransitionTriggered) return;
  mElapsed += deltaTime;
  const float triggerTime = mDuration - mTransitionOptions.mOutDuration;
  if (mElapsed >= triggerTime) {
    triggerTransition();
  }
}

void TimedGameLevel::processInput(float deltaTime) {
  GameLevel::processInput(deltaTime);
  // temporary debug feature, remove later
  if (IsKeyPressed(KEY_END)) {
    triggerTransition();
  }
}

void TimedGameLevel::update(float deltaTime) {
  GameLevel::update(deltaTime);
  if (mCtx.mCurrentScene == this && mCtx.mAppStatus == RUNNING) {
    tickTimer(deltaTime);
  }
}

void TimedGameLevel::updateTransition(float deltaTime) {
  GameLevel::updateTransition(deltaTime);
  // keep timer synced with bgm while fading into this room
  tickTimer(deltaTime);
}

DiagonalSlash::DiagonalSlash(
    Vector2 position,
    float rotationDeg,
    const Texture2D* warningTexture,
    float warningDuration
) :
    mPosition(position),
    mRotationDeg(rotationDeg),
    mWarningDuration(warningDuration),
    mWarningSprite(
        warningTexture, 2, 8.0, true, Vector2{.x = 4.5f, .y = 7.0f}
    ) {}

float DiagonalSlash::currentWidth() const {
  if (mStage == ACTIVE) {
    return MAX_ACTIVE_WIDTH *
           (1.0f - clamp(mStageTimer / ACTIVE_DURATION, 0.0f, 1.0f));
  }
  return 0.0f;
}

bool DiagonalSlash::hasActiveHurtbox() const {
  return mStage == ACTIVE && mActiveFrames <= HITBOX_ACTIVE_FRAMES;
}

RotatedRectangleHitbox DiagonalSlash::getHurtbox() const {
  return RotatedRectangleHitbox(
      Vector2{.x = currentWidth(), .y = SLASH_LENGTH},
      mRotationDeg,
      Vector2{.x = 0.0f, .y = 0.0f},
      HitboxType::ENEMY_ATTACK
  );
}

void DiagonalSlash::update(float deltaTime, GameContext& ctx) {
  if (mStage == DONE) return;
  mStageTimer += deltaTime;

  if (mStage == WARNING) {
    mWarningSprite.tick(deltaTime);
    if (mStageTimer >= mWarningDuration) {
      mStageTimer -= mWarningDuration;
      mStage = WINDUP;
      ctx.playSlashSound();
    }
  }
  if (mStage == WINDUP) {
    mWarningSprite.tick(deltaTime);
    if (mStageTimer >= WINDUP_DURATION) {
      mStageTimer -= WINDUP_DURATION;
      mStage = ACTIVE;
      mActiveFrames = 0;
    }
  }
  if (mStage == ACTIVE) {
    mActiveFrames++;
    if (mStageTimer >= ACTIVE_DURATION) {
      mStage = DONE;
    }
  }
}

void DiagonalSlash::render(const Texture2D& pixelTexture) const {
  if (mStage == WARNING || mStage == WINDUP) {
    mWarningSprite.render(
        {.x = mPosition.x, .y = mPosition.y - 1.0f}, {.x = 1.0f, .y = 1.0f}
    );
  }
  if (mStage == ACTIVE) {
    const float width = currentWidth();
    if (width > 0.0f) {
      drawRotatedRectangle(
          pixelTexture,
          mPosition,
          Vector2{.x = width, .y = SLASH_LENGTH},
          mRotationDeg,
          WHITE
      );
    }
  }
#ifdef DEBUG
  if (hasActiveHurtbox()) {
    getHurtbox().render(mPosition, pixelTexture);
  }
#endif
}

void LevelDomainExp1::initialise() {
  TimedGameLevel::initialise();
  if (mPlayer.mPlayerAtlas) {
    mPlayer.mPlayerAtlas->mTint = WHITE;
  }
  mPhase = PHASE_1;
  mAuraTime = 0.0f;
  mAuraStartup = -0.15f;
  mSlashes.clear();
  mNextTripletTime = INITIAL_SLASH_COOLDOWN;
  mTripletRemaining = 0;
  mTripletTimer = 0.0f;
  mTripletUsedX.clear();
  mBossIdleSprite = std::make_unique<AnimatedSprite>(
      &mCtx.mBossIdleTexture,
      BossAtlas::IDLE_FRAMES,
      12.0,
      true,
      Vector2{.x = 0.0f, .y = 32.0f}
  );
}

void LevelDomainExp1::enterPhase2() {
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

void LevelDomainExp1::spawnSlashInTriplet() {
  if (mPlatforms.empty()) return;
  const Platform& floor = mPlatforms[0];
  const float platLeft =
      floor.mPosition.x + floor.mHitbox.mOffset.x - floor.mHitbox.mDim.x / 2.0f;
  const float platRight =
      floor.mPosition.x + floor.mHitbox.mOffset.x + floor.mHitbox.mDim.x / 2.0f;
  const float platTop =
      floor.mPosition.y + floor.mHitbox.mOffset.y - floor.mHitbox.mDim.y / 2.0f;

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
  mSlashes.emplace_back(
      Vector2{.x = spawnX, .y = platTop}, rotationDeg, &mCtx.mWarningTexture
  );
}

void LevelDomainExp1::updatePhase1Slashes(
    float deltaTime, bool checkPlayerHit
) {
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
    mSlashes[i].update(deltaTime, mCtx);
    if (checkPlayerHit && !mSlashes[i].mHasHitPlayer &&
        mSlashes[i].hasActiveHurtbox() && !mPlayer.mInvunerable &&
        mPlayer.mHitbox) {
      const RotatedRectangleHitbox hurtbox = mSlashes[i].getHurtbox();
      if (hurtbox.isColliding(
              mSlashes[i].mPosition, *mPlayer.mHitbox, mPlayer.mPosition
          )) {
        mSlashes[i].mHasHitPlayer = true;
        PlaySound(mCtx.mHurtSound);
        const float dir =
            (mPlayer.mPosition.x >= mSlashes[i].mPosition.x) ? 1.0f : -1.0f;
        mPlayer.takeDamage(dir * 120.0f);
        mCtx.mGameState.hp--;
        if (mCtx.mGameState.hp <= 0) {
          mCtx.mGameState.hp = 0;
          mCtx.triggerDead();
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

void LevelDomainExp1::updatePhase2Effects(float deltaTime) {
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

void LevelDomainExp1::applyAuraPush() {
  const float dx = mPlayer.mPosition.x - mBossPosition.x;
  const float dist = std::fabs(dx);
  const float pushDir = (dist > 0.001f) ? (dx > 0.0f ? 1.0f : -1.0f)
                                        : (mPlayer.mFacingRight ? -1.0f : 1.0f);
  const float t = clamp(dist / AURA_MAX_DIST, 0.0f, 1.0f);
  const float pushSpeed = AURA_MAX_PUSH + (AURA_MIN_PUSH - AURA_MAX_PUSH) * t;
  mPlayer.mExternalVelocityX = pushDir * pushSpeed;
}

void LevelDomainExp1::update(float deltaTime) {
  if (mCtx.mCurrentBGM == &mCtx.mRoom2BGM &&
      IsMusicStreamPlaying(mCtx.mRoom2BGM)) {
    const float musicTime = GetMusicTimePlayed(mCtx.mRoom2BGM);
    if (musicTime > mElapsed) {
      mElapsed = musicTime;
    }
  }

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

  if (mCtx.mCurrentScene != this) return;

  if (mPhase == PHASE_1 && mElapsed >= PHASE_2_START_TIME) {
    enterPhase2();
  }

  updatePhase1Slashes(deltaTime, true);
  if (mCtx.mCurrentScene != this) return;

  if (mPhase == PHASE_2) {
    updatePhase2Effects(deltaTime);
  }
}

void LevelDomainExp1::updateTransition(float deltaTime) {
  TimedGameLevel::updateTransition(deltaTime);
  updatePhase1Slashes(deltaTime, false);
  if (mPhase == PHASE_2) {
    updatePhase2Effects(deltaTime);
  }
}

void LevelDomainExp1::renderBackground() const {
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
        (mCtx.mCamera.zoom > 0.0f)
            ? (static_cast<float>(SCREEN_HEIGHT) / mCtx.mCamera.zoom)
            : bgH;
    const float scale = bgH / viewH;

    mCtx.mAuraShader.begin(center, aspect, mAuraTime, mAuraStartup, scale);
    GameLevel::renderBackground();
    mCtx.mAuraShader.end();
    return;
  }
  GameLevel::renderBackground();
}

void LevelDomainExp1::renderSlashes() const {
  for (const DiagonalSlash& slash : mSlashes) {
    slash.render(mCtx.mPixelTexture);
  }
}

void LevelDomainExp1::renderRoomExtras() const {
  if (!mSkipSlashes) {
    renderSlashes();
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

void LevelDomainExp2::initialise() {
  GameLevel::initialise();
  if (mPlayer.mPlayerAtlas) {
    mPlayer.mPlayerAtlas->mTint = WHITE;
  }
  mPlasmaTime = 0.0f;
  mSlashes.clear();
}

void LevelDomainExp2::defeatEnemy(size_t index) {
  if (index >= mEnemies.size()) return;
  mEnemies.erase(mEnemies.begin() + static_cast<ptrdiff_t>(index));
  mCtx.triggerWin();
}

void LevelDomainExp2::spawnDashAttackSlashes(float startX, float range) {
  if (mPlatforms.empty()) return;
  const Platform& floor = mPlatforms[0];
  const float platTop =
      floor.mPosition.y + floor.mHitbox.mOffset.y - floor.mHitbox.mDim.y / 2.0f;

  // Spawn warning signs evenly in front of the boss across DASH_ATTACK_RANGE
  const float step = range / static_cast<float>(DASH_ATTACK_SLASH_COUNT);
  for (int i = 0; i < DASH_ATTACK_SLASH_COUNT; i++) {
    const float spawnX = startX + step * (static_cast<float>(i) + 0.5f);
    const float sign = (randi(0, 1) == 0) ? -1.0f : 1.0f;
    const float rotationDeg = sign * randf(SLASH_MIN_ANGLE, SLASH_MAX_ANGLE);
    mSlashes.emplace_back(
        Vector2{.x = spawnX, .y = platTop}, rotationDeg, &mCtx.mWarningTexture
    );
  }
}

void LevelDomainExp2::spawnSlashAtX(float x, float warningDuration) {
  if (mPlatforms.empty()) return;
  const Platform& floor = mPlatforms[0];
  const float platTop =
      floor.mPosition.y + floor.mHitbox.mOffset.y - floor.mHitbox.mDim.y / 2.0f;
  const float sign = (randi(0, 1) == 0) ? -1.0f : 1.0f;
  const float rotationDeg = sign * randf(SLASH_MIN_ANGLE, SLASH_MAX_ANGLE);
  mSlashes.emplace_back(
      Vector2{.x = x, .y = platTop},
      rotationDeg,
      &mCtx.mWarningTexture,
      warningDuration
  );
}

void LevelDomainExp2::update(float deltaTime) {
  mPlasmaTime += deltaTime;
  GameLevel::update(deltaTime);

  for (size_t i = 0; i < mSlashes.size();) {
    mSlashes[i].update(deltaTime, mCtx);
    if (!mSlashes[i].mHasHitPlayer && mSlashes[i].hasActiveHurtbox() &&
        !mPlayer.mInvunerable && mPlayer.mHitbox) {
      const RotatedRectangleHitbox hurtbox = mSlashes[i].getHurtbox();
      if (hurtbox.isColliding(
              mSlashes[i].mPosition, *mPlayer.mHitbox, mPlayer.mPosition
          )) {
        mSlashes[i].mHasHitPlayer = true;
        PlaySound(mCtx.mHurtSound);
        const float dir =
            (mPlayer.mPosition.x >= mSlashes[i].mPosition.x) ? 1.0f : -1.0f;
        mPlayer.takeDamage(dir * 120.0f);
        mCtx.mGameState.hp--;
        if (mCtx.mGameState.hp <= 0) {
          mCtx.mGameState.hp = 0;
          mCtx.triggerDead();
          return;
        }
      }
    }
    if (mSlashes[i].mStage == DiagonalSlash::DONE) {
      mSlashes.erase(mSlashes.begin() + static_cast<ptrdiff_t>(i));
    } else {
      i++;
    }
  }
}

void LevelDomainExp2::updateTransition(float deltaTime) {
  mPlasmaTime += deltaTime;
  GameLevel::updateTransition(deltaTime);
}

void LevelDomainExp2::renderBackground() const {
  const float zoom = (mCtx.mCamera.zoom > 0.0f) ? mCtx.mCamera.zoom : 1.0f;
  const float viewW = static_cast<float>(SCREEN_WIDTH) / zoom;
  const float viewH = static_cast<float>(SCREEN_HEIGHT) / zoom;
  const float aspect =
      static_cast<float>(SCREEN_WIDTH) / static_cast<float>(SCREEN_HEIGHT);
  const float left = mCtx.mCamera.target.x - mCtx.mCamera.offset.x / zoom;
  const float top = mCtx.mCamera.target.y - mCtx.mCamera.offset.y / zoom;

  const Vector2 offset = {
      .x = (left + viewW * 0.5f) / viewH,
      .y = (top + viewH * 0.5f) / viewH,
  };
  mCtx.mPlasmaShader.begin(aspect, mPlasmaTime, offset);
  DrawTexturePro(
      mCtx.mPixelTexture,
      Rectangle{.x = 0.0f, .y = 0.0f, .width = 1.0f, .height = 1.0f},
      Rectangle{.x = left, .y = top, .width = viewW, .height = viewH},
      Vector2{.x = 0.0f, .y = 0.0f},
      0.0f,
      WHITE
  );
  mCtx.mPlasmaShader.end();
}

void LevelDomainExp2::renderSlashes() const {
  for (const DiagonalSlash& slash : mSlashes) {
    slash.render(mCtx.mPixelTexture);
  }
}

void LevelDomainExp2::renderRoomExtras() const {
  if (!mSkipSlashes) {
    renderSlashes();
  }
}
