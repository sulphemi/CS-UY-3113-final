#pragma once
#include <array>
#include <memory>
#include <queue>

#include "entity.hpp"
#include "raylib.h"
#include "renderable.hpp"
#include "variables.hpp"

struct GameContext;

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
  );

  void setState(BossState state, bool facingRight = false);
  void tick(double deltaTime) override;
  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      bool mirror = false
  ) const override;
};

struct Boss1 : public PhysicsEntity {
  static constexpr float ATTACK_RANGE = 35.0f;
  static constexpr float AGGRO_RANGE = 100.0f;
  static constexpr float DASH_MIN_RANGE = 150.0f;
  static constexpr float WALK_SPEED = 45.0f;
  static constexpr float RUN_SPEED = 175.0f;
  static constexpr float IDLE_MIN_DURATION = 0.3f;
  static constexpr float IDLE_MAX_DURATION = 1.0f;
  static constexpr int DASH_TELEPORT_FRAME = 3;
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
  bool mActive = false;
  bool mFacingRight = false;
  BossBehaviorState mBehaviorState = BEHAVIOR_IDLE;
  float mStateTimer = 0.0f;
  float mTelegraphTimer = 0.0f;
  bool mDashTeleported = false;
  bool mAttackHitboxSpawned = false;
  int mLastAttack = -1;
  int mConsecutiveAttackCount = 0;

  Boss1(BossAtlas* atlas, Vector2 position = {.x = 150.0f, .y = 60.0f});

  void enterIdle();
  void startRandomAttack();
  void updateBehavior(
      float deltaTime, Vector2 playerPos, GameContext& ctx
  ) override;
  void tick(double deltaTime) override;
  void render(double deltaTime, const GameContext& ctx) override;
};

struct Boss2 : public PhysicsEntity {
  static constexpr float BLOCK_DURATION = 6.0f / 12.0f;
  static constexpr float IDLE_DURATION = 5.0f;
  static constexpr float DASH_ANIM_DURATION = 2.0f / 12.0f;
  static constexpr float DASH_ATTACK_WINDUP = 2.0f;
  static constexpr float DASH_ATTACK_RANGE = 200.0f;
  static constexpr float SHING_ATTACK_DURATION = 5.0f;
  static constexpr float SHING_ATTACK_INTERVAL = 0.3f;

  enum BossBehaviorState : unsigned char {
    BEHAVIOR_IDLE,
    BEHAVIOR_ATTACK,
  };

  enum AttackType : unsigned char {
    DASH_ATTACK,
    SHING_SHING_SHING,
  };

  enum AttackPhase : unsigned char {
    ATTACK_DASH_OUT,
    ATTACK_ACTIVE,
    ATTACK_DASH_RETURN,
  };

  BossAtlas* mBossAtlas = nullptr;
  bool mFacingRight = false;
  BossBehaviorState mBehaviorState = BEHAVIOR_IDLE;
  AttackType mCurrentAttack = DASH_ATTACK;
  AttackPhase mAttackPhase = ATTACK_DASH_OUT;
  float mStateTimer = 0.0f;
  float mBlockVisualTimer = 0.0f;
  float mCenterX = 0.0f;
  bool mDashAttackTeleported = false;
  bool mAttackHitboxSpawned = false;
  float mAttackElapsed = 0.0f;
  float mSlashSpawnTimer = 0.0f;
  std::queue<float> mSlashActivationTimes;
  bool mFirstSlashActivated = false;
  int mSlashAnimIndex = 0;
  int mLastAttack = -1;
  int mConsecutiveAttackCount = 0;

  Boss2(BossAtlas* atlas, Vector2 position = {.x = 0.0f, .y = 74.0f});

  void enterIdle();
  void enterAttack();
  void startDashAttack(GameContext& ctx);
  void startShingShingShing(GameContext& ctx);
  void onHit(float knockbackDir, GameContext& ctx) override;
  void updateBehavior(
      float deltaTime, Vector2 playerPos, GameContext& ctx
  ) override;
  void tick(double deltaTime) override;
  void render(double deltaTime, const GameContext& ctx) override;
};

enum CrowbarState : unsigned char {
  CROWBAR_IDLE,
  CROWBAR_RUN,
  CROWBAR_ATTACK,
  CROWBAR_COUNT
};

struct CrowbarAtlas : public Renderable {
  static constexpr int IDLE_FRAMES = 10;
  static constexpr int RUN_FRAMES = 8;
  static constexpr int ATTACK_FRAMES = 6;

  std::array<std::unique_ptr<AnimatedSprite>, CrowbarState::CROWBAR_COUNT>
      mSprites;
  CrowbarState mCurrentState = CrowbarState::CROWBAR_IDLE;
  bool mFacingRight = false;

  CrowbarAtlas(
      const Texture2D* idleTexture,
      const Texture2D* runTexture,
      const Texture2D* attackTexture,
      double fps = 12.0
  );

  void setState(CrowbarState state, bool facingRight = false);
  void tick(double deltaTime) override;
  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      bool mirror = false
  ) const override;
};

struct CrowbarEnemy : public PhysicsEntity {
  static constexpr float FOLLOW_RANGE = 100.0f;
  static constexpr float ATTACK_RANGE = 30.0f;
  static constexpr float RUN_SPEED = 90.0f;
  static constexpr float ATTACK_DURATION = 6.0f / 12.0f;
  static constexpr float ATTACK_TELEGRAPH_DURATION = 0.6f;

  enum CrowbarBehaviorState : unsigned char {
    BEHAVIOR_IDLE,
    BEHAVIOR_FOLLOWING,
    BEHAVIOR_ATTACKING,
  };

  CrowbarAtlas mCrowbarAtlas;
  bool mFacingRight = false;
  CrowbarBehaviorState mBehaviorState = BEHAVIOR_IDLE;
  float mStateTimer = 0.0f;
  float mTelegraphTimer = 0.0f;
  bool mAttackHitboxSpawned = false;

  CrowbarEnemy(
      const Texture2D* idleTexture,
      const Texture2D* runTexture,
      const Texture2D* attackTexture,
      Vector2 position = {.x = 150.0f, .y = 60.0f}
  );

  void enterIdle();
  void enterFollowing();
  void enterAttacking();
  void updateBehavior(
      float deltaTime, Vector2 playerPos, GameContext& ctx
  ) override;
  void tick(double deltaTime) override;
  void render(double deltaTime, const GameContext& ctx) override;
};

struct DoorBlockerEntity : public PhysicsEntity {
  AnimatedSprite mIdleSprite;

  DoorBlockerEntity(
      const Texture2D* idleTexture, Vector2 position = {.x = 0.0f, .y = 0.0f}
  );

  void updateBehavior(
      float deltaTime, Vector2 playerPos, GameContext& ctx
  ) override;
  void tick(double deltaTime) override;
  void render(double deltaTime, const GameContext& ctx) override;
};
