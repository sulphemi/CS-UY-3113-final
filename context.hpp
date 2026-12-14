#pragma once
#include <array>
#include <memory>

#include "dialogue.hpp"
#include "enemies.hpp"
#include "levels.hpp"
#include "menus.hpp"
#include "player.hpp"
#include "raylib.h"
#include "scene.hpp"
#include "shaders.hpp"
#include "variables.hpp"

struct GameContext {
  AppStatus mAppStatus = RUNNING;
  GameState mGameState = {.hp = PLAYER_MAX_HP, .maxHp = PLAYER_MAX_HP};
  float mTimeAccumulator = 0.0f;
  float mPreviousTicks = 0.0f;

  Camera2D mCamera = {};
  Scene* mCurrentScene = nullptr;
  Scene* mLastRoom = nullptr;

  Dialogue mDialogue;
  TransitionShader mFadeShader;
  TransitionShader mExplodeShader;
  AuraShader mAuraShader;
  PlasmaShader mPlasmaShader;
  SwordSlashShader mSwordSlashShader;
  WaterShader mWaterShader;
  RoomTransition mTransition;

  Texture2D mEndWinTexture = {};
  Texture2D mEndDeadTexture = {};
  Texture2D mEndFallTexture = {};
  Sound mHitSound = {};
  Sound mAirSwingSound = {};
  Sound mHurtSound = {};
  Sound mSwordSwingSound = {};
  Sound mCrowbarSwingSound = {};
  Sound mSwordClashSound = {};
  Sound mDoorSound = {};
  std::array<Sound, SLASH_SOUND_COUNT> mSlashSounds = {};
  size_t mSlashSoundIndex = 0;

  Texture2D mRoom1BgTexture = {};
  Texture2D mRoom2BgTexture = {};
  Texture2D mRoom3BgTexture = {};
  Texture2D mScaffoldingBgTexture = {};
  Texture2D mScaffoldingFgTexture = {};
  Texture2D mClassroomBgTexture = {};
  Texture2D mHallwayBgTexture = {};
  Texture2D mExteriorBgTexture = {};
  Texture2D mExteriorFgTexture = {};
  Texture2D m8thFloorBgTexture = {};
  Texture2D mExteriorFfgTexture = {};

  Music mMenuBGM = {};
  Music mBGM = {};
  Music mScaffoldingBGM = {};
  Music m8thFloorBGM = {};
  Music mExteriorBGM = {};
  Music mRoom2BGM = {};
  Music mRoom3BGM = {};
  Music* mCurrentBGM = nullptr;

  Texture2D mPlayerIdleTexture = {};
  Texture2D mPlayerRunTexture = {};
  Texture2D mPlayerRisingTexture = {};
  Texture2D mPlayerFallingTexture = {};
  Texture2D mPlayerCrouchIdleTexture = {};
  Texture2D mPlayerCrouchWalkTexture = {};
  Texture2D mPlayerAttackTexture = {};
  Texture2D mPlayerRollTexture = {};
  Texture2D mPlayerHurtTexture = {};
  std::unique_ptr<PlayerAtlas> mCatAtlas;

  Texture2D mBossIdleTexture = {};
  Texture2D mBossWalkTexture = {};
  Texture2D mBossRunTexture = {};
  Texture2D mBossDashTexture = {};
  Texture2D mBossAttack1Texture = {};
  Texture2D mBossAttack2Texture = {};
  Texture2D mBossAttack3Texture = {};
  Texture2D mBossBlockTexture = {};
  Texture2D mBossKneelTexture = {};
  std::unique_ptr<BossAtlas> mBossAtlas;

  Texture2D mCrowbarIdleTexture = {};
  Texture2D mCrowbarRunTexture = {};
  Texture2D mCrowbarAttackTexture = {};

  Texture2D mMenuTexture = {};
  Texture2D mFolderTexture = {};
  Texture2D mFileTexture = {};
  Texture2D mHealthBarTexture = {};
  Texture2D mNumbersTexture = {};
  Texture2D mPixelTexture = {};
  Texture2D mFontTexture = {};
  Texture2D mWarningTexture = {};
  Texture2D mInteractTexture = {};

  std::unique_ptr<MainMenu> mMainMenu;
  std::unique_ptr<EndScreen> mWinMenu;
  std::unique_ptr<EndScreen> mDeadMenu;
  std::unique_ptr<EndScreen> mFallMenu;
  std::unique_ptr<GameLevel> mLevelCrowbarTest;
  std::unique_ptr<GameLevel> mLevelScaffolding;
  std::unique_ptr<GameLevel> mLevelClassroom;
  std::unique_ptr<GameLevel> mLevelHallway;
  std::unique_ptr<GameLevel> mLevelExterior;
  std::unique_ptr<GameLevel> mLevel8thFloor;
  std::unique_ptr<GameLevel> mLevelDomainExp2;
  std::unique_ptr<GameLevel> mLevelDomainExp1;

  void init();
  void shutdown();
  void playSlashSound();
  void switchBGM(Music* nextMusic, float seekSeconds = 0.0f);
  void setupGameCamera(const Scene* scene);
  void updateCameraTarget(const Scene* scene, float deltaTime = 0.0f);
  void startGame();
  void triggerDead();
  void triggerFall();
  void triggerWin();
  void retryLastRoom();
  void resetMenuCamera();
  void reset();
  void processInput(float deltaTime);
  void processInputGameOver(float deltaTime);
  void update(float deltaTime);
  void updateTransition(float deltaTime);
  void render(double deltaTime);
};
