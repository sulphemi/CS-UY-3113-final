#pragma once
#include <functional>
#include <memory>
#include <vector>

#include "entity.hpp"
#include "player.hpp"
#include "raylib.h"
#include "renderable.hpp"
#include "scene.hpp"
#include "shaders.hpp"
#include "variables.hpp"

struct GameLevel : Scene {
  std::vector<Platform> mPlatforms;
  Player mPlayer;
  std::vector<std::unique_ptr<PhysicsEntity>> mEnemies;
  std::vector<std::unique_ptr<Interactable>> mInteractables;
  Vector2 mSpawnPosition;
  float mFallBoundary;
  const Texture2D* mBgTexture;
  const Texture2D* mFgTexture;
  std::function<void(GameLevel&)> mOnInit;
  mutable Vector2 mCameraTarget = {};

  GameLevel(
      GameContext& ctx,
      std::vector<Platform> platforms,
      Vector2 spawnPosition,
      float fallBoundary = 400.0f,
      const Texture2D* bgTexture = nullptr,
      const Texture2D* fgTexture = nullptr,
      std::function<void(GameLevel&)> onInit = nullptr,
      Color backgroundColor = EIGENGRAU
  );

  virtual void defeatEnemy(size_t index);
  virtual void onFall();
  void initialise() override;
  void processInput(float deltaTime) override;
  void updateTransition(float deltaTime) override;
  void update(float deltaTime) override;
  virtual void renderBackground() const;
  virtual void renderForeground() const;
  virtual void renderRoomExtras() const {}
  void render() override;
  void renderUI() override;
  void shutdown() override {}
  const Vector2* getCameraTarget() const override;
  bool getCameraBounds(Rectangle& outBounds) const override;
};

struct Level8thFloor : public GameLevel {
  using GameLevel::GameLevel;

  void defeatEnemy(size_t index) override;
  void processInput(float deltaTime) override;
};

struct LevelScaffolding : public GameLevel {
  using GameLevel::GameLevel;

  float getCameraZoom() const override { return SCREEN_SCALE; }
  void processInput(float deltaTime) override;
  void onFall() override;
};

struct LevelClassroom : public GameLevel {
  using GameLevel::GameLevel;

  float mRollTutTimer = -1.0f;
  float mEndTutTimer = -1.0f;

  void initialise() override;
  void processInput(float deltaTime) override;
  void update(float deltaTime) override;
};

struct LevelHallway : public GameLevel {
  using GameLevel::GameLevel;

  void defeatEnemy(size_t index) override;
  void processInput(float deltaTime) override;
};

struct LevelExterior : public GameLevel {
  using GameLevel::GameLevel;

  float getCameraZoom() const override { return SCREEN_SCALE; }
  void processInput(float deltaTime) override;
  void renderForeground() const override;
};

struct TimedGameLevel : public GameLevel {
  Scene* mNextScene = nullptr;
  float mDuration = 0.0f;
  TransitionOptions mTransitionOptions = {};
  float mElapsed = 0.0f;
  bool mTransitionTriggered = false;

  TimedGameLevel(
      GameContext& ctx,
      std::vector<Platform> platforms,
      Vector2 spawnPosition,
      float duration,
      Scene* nextScene,
      TransitionOptions transitionOptions = {},
      float fallBoundary = 400.0f,
      const Texture2D* bgTexture = nullptr,
      std::function<void(GameLevel&)> onInit = nullptr
  );

  void initialise() override;
  void triggerTransition();
  void tickTimer(float deltaTime);
  void processInput(float deltaTime) override;
  void update(float deltaTime) override;
  void updateTransition(float deltaTime) override;
};

struct DiagonalSlash {
  enum Stage : unsigned char { WARNING, WINDUP, ACTIVE, DONE };

  static constexpr float WARNING_DURATION = 2.0f;
  static constexpr float WINDUP_DURATION = 0.35f;
  static constexpr float ACTIVE_DURATION = 0.4f;
  static constexpr float MAX_ACTIVE_WIDTH = 3.0f;
  static constexpr int HITBOX_ACTIVE_FRAMES = 3;
  static constexpr float SLASH_LENGTH = 900.0f;

  Vector2 mPosition;
  float mRotationDeg;
  Stage mStage = WARNING;
  float mStageTimer = 0.0f;
  float mWarningDuration = WARNING_DURATION;
  int mActiveFrames = 0;
  bool mHasHitPlayer = false;
  AnimatedSprite mWarningSprite;

  DiagonalSlash(
      Vector2 position,
      float rotationDeg,
      const Texture2D* warningTexture,
      float warningDuration = WARNING_DURATION
  );

  float currentWidth() const;
  bool hasActiveHurtbox() const;
  RotatedRectangleHitbox getHurtbox() const;
  void update(float deltaTime, GameContext& ctx);
  void render(const Texture2D& pixelTexture) const;
};

struct LevelDomainExp1 : public TimedGameLevel {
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
  mutable bool mSkipSlashes = false;

  using TimedGameLevel::TimedGameLevel;

  void initialise() override;
  void enterPhase2();
  void spawnSlashInTriplet();
  void updatePhase1Slashes(float deltaTime, bool checkPlayerHit);
  void updatePhase2Effects(float deltaTime);
  void applyAuraPush();
  void update(float deltaTime) override;
  void updateTransition(float deltaTime) override;
  void renderBackground() const override;
  float getCameraZoom() const override { return SCREEN_SCALE * 2.0f; }
  void renderRoomExtras() const override;
  void renderSlashes() const;
};

struct LevelDomainExp2 : public GameLevel {
  static constexpr int DASH_ATTACK_SLASH_COUNT = 8;
  static constexpr float SLASH_MIN_ANGLE = 15.0f;
  static constexpr float SLASH_MAX_ANGLE = 45.0f;

  float mPlasmaTime = 0.0f;
  std::vector<DiagonalSlash> mSlashes;
  mutable bool mSkipSlashes = false;

  using GameLevel::GameLevel;

  void initialise() override;
  void defeatEnemy(size_t index) override;
  void spawnDashAttackSlashes(float startX, float range);
  void spawnSlashAtX(float x, float warningDuration = 0.5f);
  void update(float deltaTime) override;
  void updateTransition(float deltaTime) override;
  void renderBackground() const override;
  void renderRoomExtras() const override;
  void renderSlashes() const;
  float getCameraZoom() const override { return SCREEN_SCALE; }
  bool getCameraBounds(Rectangle& outBounds) const override {
    outBounds = {.x = -320.0f, .y = -180.0f, .width = 640.0f, .height = 360.0f};
    return true;
  }
};
