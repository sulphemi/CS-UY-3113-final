#include "context.hpp"

#include <raylib.h>

#include <cmath>
#include <vector>

#include "dialogues.hpp"
#include "levels.hpp"
#include "scene.hpp"
#include "utils.hpp"

const char* const TITLE = "oops";

void GameContext::playSlashSound() {
  constexpr float BASE_SLASH_SOUND_VOLUME = 0.15f;
  int activeCount = 0;
  for (const Sound& s : mSlashSounds) {
    if (IsSoundPlaying(s)) {
      activeCount++;
    }
  }
  const float volume = BASE_SLASH_SOUND_VOLUME / std::sqrt(activeCount + 1);
  Sound& sound = mSlashSounds[mSlashSoundIndex];
  SetSoundVolume(sound, volume);
  PlaySound(sound);
  mSlashSoundIndex = (mSlashSoundIndex + 1) % mSlashSounds.size();
}

void GameContext::switchBGM(Music* nextMusic, float seekSeconds) {
  if (!nextMusic) return;
  if (mCurrentBGM) {
    SetMusicVolume(*mCurrentBGM, 0.0f);
  }
  mCurrentBGM = nextMusic;
  SetMusicVolume(*mCurrentBGM, BGM_VOLUME);
  PlayMusicStream(*mCurrentBGM);
  if (seekSeconds >= 0.0f) {
    SeekMusicStream(*mCurrentBGM, seekSeconds);
  }
  UpdateMusicStream(*mCurrentBGM);
}

void GameContext::updateCameraTarget(const Scene* scene, float deltaTime) {
  if (!scene) return;
  const Vector2* target = scene->getCameraTarget();
  if (!target) return;

  const float zoom = mCamera.zoom > 0.0f ? mCamera.zoom : 1.0f;
  const float quarterViewH = (SCREEN_HEIGHT / 4.0f) / zoom;
  Vector2 clamped = {.x = target->x, .y = target->y - quarterViewH};

  Rectangle bounds = {};
  if (scene->getCameraBounds(bounds) && mCamera.zoom > 0.0f) {
    const float halfViewW = (SCREEN_WIDTH / 2.0f) / mCamera.zoom;
    const float halfViewH = (SCREEN_HEIGHT / 2.0f) / mCamera.zoom;
    const float minX = bounds.x + halfViewW;
    const float maxX = bounds.x + bounds.width - halfViewW;
    const float minY = bounds.y + halfViewH;
    const float maxY = bounds.y + bounds.height - halfViewH;

    clamped.x = (minX <= maxX) ? clamp(clamped.x, minX, maxX)
                               : (bounds.x + bounds.width / 2.0f);
    clamped.y = (minY <= maxY) ? clamp(clamped.y, minY, maxY)
                               : (bounds.y + bounds.height / 2.0f);
  }

  if (deltaTime > 0.0f) {
    const float alpha = 1.0f - std::exp(-CAMERA_SMOOTH_SPEED * deltaTime);
    mCamera.target.x += (clamped.x - mCamera.target.x) * alpha;
    mCamera.target.y += (clamped.y - mCamera.target.y) * alpha;
  } else {
    mCamera.target = clamped;
  }
}

void GameContext::setupGameCamera(const Scene* scene) {
  mCamera.offset = {
      .x = SCREEN_WIDTH / 2.0f,
      .y = SCREEN_HEIGHT / 2.0f,
  };
  mCamera.rotation = 0.0f;
  mCamera.zoom = scene->getCameraZoom();
  if (const Vector2* target = scene->getCameraTarget()) {
    mCamera.target = *target;
  }
  updateCameraTarget(scene);
}

void GameContext::startGame() {
  GameLevel* startingLevel = mLevelClassroom.get();

  mGameState.hp = mGameState.maxHp;
  startingLevel->initialise();
  setupGameCamera(startingLevel);
  mCurrentScene = startingLevel;
}

void GameContext::triggerDead() {
  mLastRoom = mCurrentScene;
  mCurrentScene = mDeadMenu.get();
  mCurrentScene->initialise();
}

void GameContext::triggerFall() {
  mLastRoom = mCurrentScene;
  mCurrentScene = mFallMenu.get();
  mCurrentScene->initialise();
}

void GameContext::triggerWin() {
  mCurrentScene = mWinMenu.get();
  mCurrentScene->initialise();
}

void GameContext::retryLastRoom() {
  mAppStatus = RUNNING;
  mGameState.hp = mGameState.maxHp;
  mTransition.reset();
  mDialogue.mLines.clear();
  mDialogue.mOnComplete = nullptr;
  mDialogue.mCurrentIndex = 0;
  mDialogue.mJustClosed = false;

  Scene* targetRoom = mLastRoom ? mLastRoom : mLevel8thFloor.get();
  mCurrentScene = targetRoom;
  mCurrentScene->initialise();
  setupGameCamera(mCurrentScene);

  mTimeAccumulator = 0.0f;
  mPreviousTicks = static_cast<float>(GetTime());
}

void GameContext::resetMenuCamera() {
  mCamera.offset = {.x = 0.0f, .y = 0.0f};
  mCamera.rotation = 0.0f;
  mCamera.zoom = static_cast<float>(SCREEN_SCALE);
  mCamera.target = {.x = 0.0f, .y = 0.0f};
}

void GameContext::reset() {
  mAppStatus = RUNNING;
  mGameState.hp = mGameState.maxHp;
  mLastRoom = nullptr;
  mTransition.reset();
  mDialogue.mLines.clear();
  mDialogue.mOnComplete = nullptr;
  mDialogue.mCurrentIndex = 0;
  mDialogue.mJustClosed = false;
  mMainMenu = std::make_unique<MainMenu>(*this);
  mMainMenu->initialise();
  mLevel8thFloor->initialise();
  mLevelCrowbarTest->initialise();
  mCurrentScene = mMainMenu.get();
  if (mCurrentBGM != &mMenuBGM) {
    switchBGM(&mMenuBGM, 0.0f);
  }

  resetMenuCamera();

  mPreviousTicks = static_cast<float>(GetTime());
}

void GameContext::init() {
  InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, TITLE);
  InitAudioDevice();
  SetTargetFPS(FPS);

  mMenuBGM = LoadMusicStream("assets/sounds/sorekara-gokagetsu.mp3");
  mMenuBGM.looping = true;
  mBGM = LoadMusicStream("assets/sounds/hakujo-rensa.mp3");
  mScaffoldingBGM = LoadMusicStream("assets/sounds/celluloid.mp3");
  mScaffoldingBGM.looping = true;
  m8thFloorBGM = LoadMusicStream("assets/sounds/celluloid-muffled.ogg");
  m8thFloorBGM.looping = true;
  mExteriorBGM = LoadMusicStream("assets/sounds/street-ambience.mp3");
  mExteriorBGM.looping = true;
  mRoom2BGM = LoadMusicStream("assets/sounds/Sky Over Tokyo - pt1.ogg");
  mRoom2BGM.looping = false;
  mRoom3BGM = LoadMusicStream("assets/sounds/Sky Over Tokyo - loop.ogg");
  mRoom3BGM.looping = true;
  SetMusicVolume(mMenuBGM, BGM_VOLUME);
  SetMusicVolume(mBGM, 0.0f);
  SetMusicVolume(mScaffoldingBGM, 0.0f);
  SetMusicVolume(m8thFloorBGM, 0.0f);
  SetMusicVolume(mExteriorBGM, 0.0f);
  SetMusicVolume(mRoom2BGM, 0.0f);
  SetMusicVolume(mRoom3BGM, 0.0f);
  SeekMusicStream(mRoom3BGM, ROOM3_BGM_START_TIME);
  mCurrentBGM = &mMenuBGM;
  PlayMusicStream(*mCurrentBGM);

  mHitSound = LoadSound("assets/sounds/hit.mp3");
  mAirSwingSound = LoadSound("assets/sounds/air-swing.ogg");
  mHurtSound = LoadSound("assets/sounds/hurt.mp3");
  mSwordSwingSound = LoadSound("assets/sounds/sword-swing.mp3");
  mCrowbarSwingSound = LoadSound("assets/sounds/crowbar-swing.mp3");
  mSwordClashSound = LoadSound("assets/sounds/sword-clash.mp3");
  mDoorSound = LoadSound("assets/sounds/door.ogg");

  for (Sound& slashSound : mSlashSounds) {
    slashSound = LoadSound("assets/sounds/slash.ogg");
    SetSoundVolume(slashSound, 0.15f);
  }

  mPlayerIdleTexture = LoadTexture("assets/sprites/player/player-idle.png");
  mPlayerRunTexture = LoadTexture("assets/sprites/player/player-run.png");
  mPlayerRisingTexture = LoadTexture("assets/sprites/player/player-rising.png");
  mPlayerFallingTexture =
      LoadTexture("assets/sprites/player/player-falling.png");
  mPlayerCrouchIdleTexture =
      LoadTexture("assets/sprites/player/player-crouch-idle.png");
  mPlayerCrouchWalkTexture =
      LoadTexture("assets/sprites/player/player-crouch-walk.png");
  mPlayerAttackTexture = LoadTexture("assets/sprites/player/player-attack.png");
  mPlayerRollTexture = LoadTexture("assets/sprites/player/player-roll.png");
  mPlayerHurtTexture = LoadTexture("assets/sprites/player/player-hurt.png");
  mCatAtlas = std::make_unique<PlayerAtlas>(
      &mPlayerIdleTexture,
      &mPlayerRunTexture,
      &mPlayerRisingTexture,
      &mPlayerFallingTexture,
      &mPlayerCrouchIdleTexture,
      &mPlayerCrouchWalkTexture,
      &mPlayerAttackTexture,
      &mPlayerRollTexture,
      &mPlayerHurtTexture,
      12.0
  );
  mBossIdleTexture = LoadTexture("assets/sprites/samurai/idle.png");
  mBossWalkTexture = LoadTexture("assets/sprites/samurai/walk.png");
  mBossRunTexture = LoadTexture("assets/sprites/samurai/run.png");
  mBossDashTexture = LoadTexture("assets/sprites/samurai/dash.png");
  mBossAttack1Texture = LoadTexture("assets/sprites/samurai/attack1.png");
  mBossAttack2Texture = LoadTexture("assets/sprites/samurai/attack2.png");
  mBossAttack3Texture = LoadTexture("assets/sprites/samurai/attack3.png");
  mBossBlockTexture = LoadTexture("assets/sprites/samurai/block.png");
  mBossKneelTexture = LoadTexture("assets/sprites/samurai/kneel.png");
  mBossAtlas = std::make_unique<BossAtlas>(
      &mBossIdleTexture,
      &mBossWalkTexture,
      &mBossRunTexture,
      &mBossDashTexture,
      &mBossAttack1Texture,
      &mBossAttack2Texture,
      &mBossAttack3Texture,
      &mBossBlockTexture,
      12.0
  );
  mCrowbarIdleTexture = LoadTexture("assets/sprites/crowbar/idle.png");
  mCrowbarRunTexture = LoadTexture("assets/sprites/crowbar/run.png");
  mCrowbarAttackTexture = LoadTexture("assets/sprites/crowbar/attack.png");
  mMenuTexture = LoadTexture("assets/sprites/main-menu.png");
  mFolderTexture = LoadTexture("assets/sprites/folder.png");
  mFileTexture = LoadTexture("assets/sprites/file.png");
  mHealthBarTexture = LoadTexture("assets/sprites/health-bar.png");
  mEndWinTexture = LoadTexture("assets/sprites/endscreen/end-win.png");
  mEndDeadTexture = LoadTexture("assets/sprites/endscreen/end-dead.png");
  mEndFallTexture = LoadTexture("assets/sprites/endscreen/end-fall.png");
  mNumbersTexture = LoadTexture("assets/sprites/numbers.png");
  mPixelTexture = LoadTexture("assets/sprites/pixel.png");
  mFontTexture = LoadTexture("assets/sprites/vt323.png");
  mWarningTexture = LoadTexture("assets/sprites/warning.png");
  mInteractTexture = LoadTexture("assets/sprites/interact.png");
  mRoom1BgTexture = LoadTexture("assets/sprites/bg/room1bg.png");
  mRoom2BgTexture = LoadTexture("assets/sprites/bg/room2bg.png");
  mRoom3BgTexture = LoadTexture("assets/sprites/bg/room3bg.png");
  mScaffoldingBgTexture =
      LoadTexture("assets/sprites/levels/scaffolding/bg.png");
  mScaffoldingFgTexture =
      LoadTexture("assets/sprites/levels/scaffolding/fg.png");
  mClassroomBgTexture = LoadTexture("assets/sprites/levels/classroom/bg.png");
  mHallwayBgTexture = LoadTexture("assets/sprites/levels/hallway/bg.png");
  mExteriorBgTexture = LoadTexture("assets/sprites/levels/exterior/bg.png");
  mExteriorFgTexture = LoadTexture("assets/sprites/levels/exterior/fg.png");
  m8thFloorBgTexture = LoadTexture("assets/sprites/levels/floor8/bg.png");
  mExteriorFfgTexture = LoadTexture("assets/sprites/levels/exterior/ffg.png");

  mFadeShader.load("assets/shaders/fade.glsl");
  mExplodeShader.load("assets/shaders/explode.glsl");
  mAuraShader.load("assets/shaders/aura.glsl");
  mPlasmaShader.load("assets/shaders/taiji.glsl");
  mSwordSlashShader.load(
      "assets/shaders/slash.glsl", SCREEN_WIDTH, SCREEN_HEIGHT
  );
  mWaterShader.load("assets/shaders/water.glsl", SCREEN_WIDTH, SCREEN_HEIGHT);

  mWinMenu =
      std::make_unique<EndScreen>(*this, &mEndWinTexture, nullptr, false);
  mDeadMenu =
      std::make_unique<EndScreen>(*this, &mEndDeadTexture, nullptr, true);
  mFallMenu =
      std::make_unique<EndScreen>(*this, &mEndFallTexture, nullptr, true);

  mLevelCrowbarTest = std::make_unique<GameLevel>(
      *this,
      std::vector<Platform>{
          Platform({.x = -150.0f, .y = 100.0f}, {.x = 120.0f, .y = 32.0f}),
          Platform({.x = 0.0f, .y = 100.0f}, {.x = 120.0f, .y = 32.0f}),
          Platform({.x = 150.0f, .y = 100.0f}, {.x = 120.0f, .y = 32.0f}),
          Platform({.x = -416.0f, .y = 0.0f}, {.x = 32.0f, .y = 400.0f}),
          Platform({.x = 416.0f, .y = 0.0f}, {.x = 32.0f, .y = 400.0f}),
      },
      Vector2{.x = 0.0f, .y = 0.0f},
      400.0f,
      &mRoom1BgTexture,
      nullptr,
      [this](GameLevel& level) {
        level.mEnemies.push_back(
            std::make_unique<CrowbarEnemy>(
                &mCrowbarIdleTexture,
                &mCrowbarRunTexture,
                &mCrowbarAttackTexture,
                Vector2{.x = 150.0f, .y = 60.0f}
            )
        );
        level.mEnemies.push_back(
            std::make_unique<CrowbarEnemy>(
                &mCrowbarIdleTexture,
                &mCrowbarRunTexture,
                &mCrowbarAttackTexture,
                Vector2{.x = -150.0f, .y = 60.0f}
            )
        );
      }
  );

  mLevelScaffolding = std::make_unique<LevelScaffolding>(
      *this,
      std::vector<Platform>{
          Platform({.x = -1521.0f, .y = 270.0f}, {.x = 320.0f, .y = 8.0f}),
          Platform({.x = -1153.0f, .y = 254.0f}, {.x = 352.0f, .y = 8.0f}),
          Platform({.x = -913.0f, .y = 246.0f}, {.x = 80.0f, .y = 16.0f}),
          Platform({.x = -817.0f, .y = 262.0f}, {.x = 64.0f, .y = 16.0f}),
          Platform({.x = -517.0f, .y = 234.0f}, {.x = 472.0f, .y = 24.0f}),
          Platform({.x = -449.0f, .y = 158.0f}, {.x = 224.0f, .y = 8.0f}),
          Platform({.x = -313.0f, .y = 206.0f}, {.x = 32.0f, .y = 32.0f}),
          Platform({.x = -593.0f, .y = 126.0f}, {.x = 48.0f, .y = 8.0f}),
          Platform({.x = -649.0f, .y = 102.0f}, {.x = 48.0f, .y = 8.0f}),
          Platform({.x = -585.0f, .y = 70.0f}, {.x = 32.0f, .y = 8.0f}),
          Platform({.x = -449.0f, .y = 46.0f}, {.x = 224.0f, .y = 8.0f}),
          Platform({.x = 7.0f, .y = 30.0f}, {.x = 472.0f, .y = 24.0f}),
          Platform({.x = -281.0f, .y = 30.0f}, {.x = 32.0f, .y = 8.0f}),
          Platform({.x = -25.0f, .y = -12.0f}, {.x = 8.0f, .y = 60.0f}),
          Platform({.x = -45.0f, .y = 2.0f}, {.x = 32.0f, .y = 32.0f}),
          Platform({.x = -98.75f, .y = 14.0f}, {.x = 14.0f, .y = 8.0f}),
          Platform({.x = 507.0f, .y = 27.0f}, {.x = 472.0f, .y = 4.0f}),
          Platform({.x = 799.0f, .y = 3.0f}, {.x = 62.0f, .y = 8.0f}),
          Platform({.x = 878.0f, .y = -23.0f}, {.x = 62.0f, .y = 8.0f}),
          Platform({.x = 951.0f, .y = -50.0f}, {.x = 62.0f, .y = 8.0f}),
          Platform({.x = 1107.5f, .y = -74.0f}, {.x = 231.0f, .y = 8.0f}),
          Platform({.x = 1239.0f, .y = -106.0f}, {.x = 24.0f, .y = 8.0f}),
          Platform({.x = 1263.0f, .y = -138.0f}, {.x = 24.0f, .y = 8.0f}),
          Platform({.x = 1287.0f, .y = -170.0f}, {.x = 24.0f, .y = 8.0f}),
          Platform({.x = 1113.0f, .y = -186.0f}, {.x = 260.0f, .y = 4.0f}),
          Platform({.x = 959.0f, .y = -202.0f}, {.x = 34.0f, .y = 2.0f}),
          Platform({.x = 927.0f, .y = -226.0f}, {.x = 34.0f, .y = 2.0f}),
          Platform({.x = 983.0f, .y = -250.0f}, {.x = 34.0f, .y = 2.0f}),
          Platform({.x = 1242.5f, .y = -266.0f}, {.x = 457.0f, .y = 2.0f}),
          Platform({.x = 1535.0f, .y = -274.0f}, {.x = 76.5f, .y = 2.0f}),
          Platform({.x = -1671.5f, .y = 257.0f}, {.x = 11.0f, .y = 18.0f}),
      },
      Vector2{.x = -1618.0f, .y = 264.0f},
      1000.0f,
      &mScaffoldingBgTexture,
      &mScaffoldingFgTexture,
      [this](GameLevel& level) {
        if (mCurrentBGM != &mScaffoldingBGM) {
          switchBGM(&mScaffoldingBGM, 0.0f);
        }
        static constexpr std::array<Vector2, 6> CROWBAR_SPAWNS = {{
            {.x = -1000.0f, .y = 244.0f},
            {.x = -510.0f, .y = 217.0f},
            {.x = 104.0f, .y = 4.0f},
            {.x = 429.0f, .y = 16.0f},
            {.x = 612.0f, .y = 15.0f},
            {.x = 1088.0f, .y = -88.0f},
        }};
        for (const Vector2& pos : CROWBAR_SPAWNS) {
          level.mEnemies.push_back(
              std::make_unique<CrowbarEnemy>(
                  &mCrowbarIdleTexture,
                  &mCrowbarRunTexture,
                  &mCrowbarAttackTexture,
                  pos
              )
          );
        }
        level.mInteractables.push_back(
            std::make_unique<Interactable>(
                Vector2{.x = 1567.0f, .y = -341.5f},
                nullptr,
                std::make_unique<RectangleHitbox>(
                    Vector2{.x = 80.0f, .y = 90.0f},
                    Vector2{.x = 0.0f, .y = 0.0f},
                    HitboxType::TRIGGER
                ),
                [this]() { mTransition.start(mLevel8thFloor.get(), *this); }
            )
        );
      },
      CREAM_WHITE
  );

  mLevelClassroom = std::make_unique<LevelClassroom>(
      *this,
      std::vector<Platform>{
          Platform({.x = -125.0f, .y = 7.0f}, {.x = 32.0f, .y = 400.0f}),
          Platform({.x = 132.0f, .y = 11.0f}, {.x = 32.0f, .y = 400.0f}),
          Platform({.x = 2.0f, .y = 71.0f}, {.x = 701.0f, .y = 39.0f}),
      },
      Vector2{.x = 0.0f, .y = 30.0f},
      400.0f,
      &mClassroomBgTexture,
      nullptr,
      [this](GameLevel& level) {
        if (mCurrentBGM != &mMenuBGM) {
          switchBGM(&mMenuBGM, 0.0f);
        }
        if (!mGameState.mSeenClassroomIntro) {
          mGameState.mSeenClassroomIntro = true;
          auto* classroom = static_cast<LevelClassroom*>(&level);
          mDialogue.start(Dialogues::CLASSROOM_INTRO, *this, [classroom]() {
            classroom->mRollTutTimer = 2.0f;
          });
        }
        level.mInteractables.push_back(
            std::make_unique<Interactable>(
                Vector2{.x = 85.5f, .y = 28.5f},
                nullptr,
                std::make_unique<RectangleHitbox>(
                    Vector2{.x = 21.0f, .y = 45.0f},
                    Vector2{.x = 0.0f, .y = 0.0f},
                    HitboxType::TRIGGER
                ),
                [this]() {
                  PlaySound(mDoorSound);
                  mTransition.start(mLevelHallway.get(), *this);
                }
            )
        );
      }
  );

  mLevelHallway = std::make_unique<LevelHallway>(
      *this,
      std::vector<Platform>{
          Platform({.x = -362.0f, .y = -1.0f}, {.x = 32.0f, .y = 400.0f}),
          Platform({.x = 362.0f, .y = -1.0f}, {.x = 32.0f, .y = 400.0f}),
          Platform({.x = 4.0f, .y = 73.0f}, {.x = 701.0f, .y = 43.0f}),
      },
      Vector2{.x = 318.0f, .y = 48.0f},
      400.0f,
      &mHallwayBgTexture,
      nullptr,
      [this](GameLevel& level) {
        if (mCurrentBGM != &mMenuBGM) {
          switchBGM(&mMenuBGM, 0.0f);
        }
        if (mGameState.mDoorBlockerAlive) {
          level.mEnemies.push_back(
              std::make_unique<DoorBlockerEntity>(
                  &mPlayerIdleTexture, Vector2{.x = -180.0f, .y = 29.0f}
              )
          );
        }
        level.mInteractables.push_back(
            std::make_unique<Interactable>(
                Vector2{.x = -177.0f, .y = 29.0f},
                nullptr,
                std::make_unique<RectangleHitbox>(
                    Vector2{.x = 21.0f, .y = 45.0f},
                    Vector2{.x = 0.0f, .y = 0.0f},
                    HitboxType::TRIGGER
                ),
                [this]() {
                  if (mGameState.mDoorBlockerAlive) {
                    mDialogue.start(Dialogues::HALLWAY_DOOR_BLOCKED, *this);
                  } else {
                    PlaySound(mDoorSound);
                    mTransition.start(mLevelExterior.get(), *this);
                  }
                }
            )
        );
        for (const float elevatorX : {-243.0f, -304.0f}) {
          level.mInteractables.push_back(
              std::make_unique<Interactable>(
                  Vector2{.x = elevatorX, .y = 29.0f},
                  nullptr,
                  std::make_unique<RectangleHitbox>(
                      Vector2{.x = 34.5f, .y = 45.0f},
                      Vector2{.x = 0.0f, .y = 0.0f},
                      HitboxType::TRIGGER
                  ),
                  [this]() { mDialogue.start(Dialogues::ELEVATOR, *this); }
              )
          );
        }
        level.mInteractables.push_back(
            std::make_unique<Interactable>(
                Vector2{.x = 318.0f, .y = 28.0f},
                nullptr,
                std::make_unique<RectangleHitbox>(
                    Vector2{.x = 21.0f, .y = 45.0f},
                    Vector2{.x = 0.0f, .y = 0.0f},
                    HitboxType::TRIGGER
                ),
                [this]() {
                  PlaySound(mDoorSound);
                  mTransition.start(
                      mLevelClassroom.get(),
                      *this,
                      TransitionOptions{
                          .mOnSceneInit = [this]() {
                            mLevelClassroom->mPlayer.mPosition =
                                Vector2{.x = 85.5f, .y = 48.0f};
                          },
                      }
                  );
                }
            )
        );
      }
  );

  mLevelExterior = std::make_unique<LevelExterior>(
      *this,
      std::vector<Platform>{
          Platform({.x = -365.0f, .y = -4.0f}, {.x = 32.0f, .y = 400.0f}),
          Platform({.x = 400.0f, .y = -2.0f}, {.x = 32.0f, .y = 396.0f}),
          Platform({.x = 15.0f, .y = 219.5f}, {.x = 808.0f, .y = 47.0f}),
      },
      Vector2{.x = 325.0f, .y = 192.0f},
      400.0f,
      &mExteriorBgTexture,
      &mExteriorFgTexture,
      [this](GameLevel& level) {
        if (mCurrentBGM != &mExteriorBGM) {
          switchBGM(&mExteriorBGM, 0.0f);
        }
        level.mInteractables.push_back(
            std::make_unique<Interactable>(
                Vector2{.x = -208.0f, .y = 180.0f},
                std::make_unique<AnimatedSprite>(
                    &mCrowbarIdleTexture, CrowbarAtlas::IDLE_FRAMES, 10.0, true
                ),
                std::make_unique<RectangleHitbox>(
                    Vector2{.x = 40.0f, .y = 40.0f},
                    Vector2{.x = -20.0f, .y = 0.0f},
                    HitboxType::TRIGGER
                ),
                [this]() {
                  if (!mGameState.mTalkedToEngineer) {
                    mGameState.mTalkedToEngineer = true;
                    mDialogue.start(Dialogues::ENGINEER_FIRST_TALK, *this);
                  } else {
                    mDialogue.start(Dialogues::ENGINEER_REPEAT_TALK, *this);
                  }
                }
            )
        );
        level.mInteractables.push_back(
            std::make_unique<Interactable>(
                Vector2{.x = -281.5f, .y = 176.0f},
                nullptr,
                std::make_unique<RectangleHitbox>(
                    Vector2{.x = 21.0f, .y = 38.0f},
                    Vector2{.x = 0.0f, .y = 0.0f},
                    HitboxType::TRIGGER
                ),
                [this]() {
                  if (mGameState.mTalkedToEngineer) {
                    mTransition.start(mLevelScaffolding.get(), *this);
                  } else {
                    mDialogue.start(Dialogues::SCAFFOLDING_LOCKED, *this);
                  }
                }
            )
        );
      },
      CREAM_WHITE
  );

  mLevel8thFloor = std::make_unique<Level8thFloor>(
      *this,
      std::vector<Platform>{
          Platform({.x = 335.0f, .y = -50.0f}, {.x = 33.0f, .y = 280.0f}),
          Platform({.x = -335.0f, .y = -50.0f}, {.x = 33.5f, .y = 280.0f}),
          Platform({.x = 7.0f, .y = 80.25f}, {.x = 874.0f, .y = 30.5f}),
      },
      Vector2{.x = -196.0f, .y = 60.0f},
      400.0f,
      &m8thFloorBgTexture,
      nullptr,
      [this](GameLevel& level) {
        if (mCurrentBGM != &m8thFloorBGM) {
          float seekPos = 0.0f;
          if (mCurrentBGM == &mScaffoldingBGM) {
            seekPos = GetMusicTimePlayed(mScaffoldingBGM);
          }
          switchBGM(&m8thFloorBGM, seekPos);
        }
        level.mEnemies.push_back(
            std::make_unique<Boss1>(
                mBossAtlas.get(), Vector2{.x = 150.0f, .y = 60.0f}
            )
        );
      }
  );

  mLevelDomainExp2 = std::make_unique<LevelDomainExp2>(
      *this,
      std::vector<Platform>{
          Platform({.x = 0.0f, .y = 100.0f}, {.x = 320.0f, .y = 4.0f}),
      },
      Vector2{.x = -40.0f, .y = 79.0f},
      400.0f,
      &mRoom3BgTexture,
      nullptr,
      [this](GameLevel& level) {
        switchBGM(&mRoom3BGM, -1.0f);
        level.mEnemies.push_back(
            std::make_unique<Boss2>(
                mBossAtlas.get(), Vector2{.x = 0.0f, .y = 74.0f}
            )
        );
      }
  );

  mLevelDomainExp1 = std::make_unique<LevelDomainExp1>(
      *this,
      std::vector<Platform>{
          Platform({.x = 0.0f, .y = 100.0f}, {.x = 320.0f, .y = 4.0f})
      },
      Vector2{.x = 0.0f, .y = 79.0f},
      ROOM2_DURATION,
      mLevelDomainExp2.get(),
      TransitionOptions{
          .mOutShader = &mFadeShader,
          .mInShader = &mFadeShader,
          .mOutDuration = 5.0f,
          .mInDuration = 2.0f,
          .mColor = WHITE,
      },
      400.0f,
      &mRoom2BgTexture,
      [this](GameLevel& /*level*/) { switchBGM(&mRoom2BGM, 0.0f); }
  );

  mLevel8thFloor->initialise();

  reset();
}

void GameContext::processInput(float deltaTime) {
  if (WindowShouldClose()) {
    mAppStatus = TERMINATED;
    return;
  }

  if (mCurrentScene) {
    mCurrentScene->processInput(deltaTime);
  }
}

void GameContext::processInputGameOver(float /*deltaTime*/) {
  if (WindowShouldClose()) {
    mAppStatus = TERMINATED;
    return;
  }
  if (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ENTER)) {
    reset();
  }
}

void GameContext::update(float deltaTime) {
  deltaTime += mTimeAccumulator;

  if (deltaTime < FIXED_TIMESTEP) {
    mTimeAccumulator = deltaTime;
    return;
  }

  while (deltaTime >= FIXED_TIMESTEP) {
    if (mCurrentScene) {
      mCurrentScene->update(FIXED_TIMESTEP);
    }
    deltaTime -= FIXED_TIMESTEP;
    if (mAppStatus != RUNNING) {
      break;
    }
  }

  updateCameraTarget(mCurrentScene, FIXED_TIMESTEP);

  mTimeAccumulator = deltaTime;
}

void GameContext::updateTransition(float deltaTime) {
  deltaTime += mTimeAccumulator;

  if (deltaTime < FIXED_TIMESTEP) {
    mTimeAccumulator = deltaTime;
    return;
  }

  while (deltaTime >= FIXED_TIMESTEP) {
    if (mCurrentScene) {
      mCurrentScene->update(FIXED_TIMESTEP);
    }
    const bool finished = mTransition.update(FIXED_TIMESTEP, *this);
    deltaTime -= FIXED_TIMESTEP;
    if (finished) {
      break;
    }
  }

  updateCameraTarget(mCurrentScene, FIXED_TIMESTEP);

  mTimeAccumulator = deltaTime;
}

void GameContext::render(double /*deltaTime*/) {
  std::vector<Vector4> activeSlashes;
  if (mSwordSlashShader.mLoaded) {
    const std::vector<DiagonalSlash>* slashes = nullptr;
    if (const auto* lvl1 =
            dynamic_cast<const LevelDomainExp1*>(mCurrentScene)) {
      slashes = &lvl1->mSlashes;
    } else if (
        const auto* lvl2 = dynamic_cast<const LevelDomainExp2*>(mCurrentScene)
    ) {
      slashes = &lvl2->mSlashes;
    }
    if (slashes) {
      for (const DiagonalSlash& s : *slashes) {
        if (s.mStage == DiagonalSlash::ACTIVE &&
            static_cast<int>(activeSlashes.size()) <
                SwordSlashShader::MAX_SLASHES) {
          const Vector2 uv = worldToScreenUV(
              s.mPosition, mCamera, SCREEN_WIDTH, SCREEN_HEIGHT
          );
          const float rad = s.mRotationDeg * DEG2RAD;
          const float aspect = static_cast<float>(SCREEN_WIDTH) /
                               static_cast<float>(SCREEN_HEIGHT);
          const float angle = std::atan2(std::cos(rad) * aspect, std::sin(rad));
          const float shift =
              0.01f *
              (1.0f -
               clamp(
                   s.mStageTimer / DiagonalSlash::ACTIVE_DURATION, 0.0f, 1.0f
               ));
          activeSlashes.push_back(
              Vector4{.x = uv.x, .y = 1.0f - uv.y, .z = angle, .w = shift}
          );
        }
      }
    }
  }

  const bool useSlashShader = !activeSlashes.empty();
  auto* lvl1 = dynamic_cast<LevelDomainExp1*>(mCurrentScene);
  auto* lvl2 = dynamic_cast<LevelDomainExp2*>(mCurrentScene);
  auto* waterLevel =
      lvl1 ? static_cast<GameLevel*>(lvl1) : static_cast<GameLevel*>(lvl2);
  const bool useWaterShader = mWaterShader.mLoaded && waterLevel != nullptr &&
                              !waterLevel->mPlatforms.empty();

  float waterY = 0.0f;
  Vector2 waterRange = {.x = 0.0f, .y = 1.0f};
  if (useWaterShader) {
    const Platform& floor = waterLevel->mPlatforms[0];
    const float platLeftX = floor.mPosition.x + floor.mHitbox.mOffset.x -
                            floor.mHitbox.mDim.x / 2.0f;
    const float platRightX = floor.mPosition.x + floor.mHitbox.mOffset.x +
                             floor.mHitbox.mDim.x / 2.0f;
    const float platTopY = floor.mPosition.y + floor.mHitbox.mOffset.y -
                           floor.mHitbox.mDim.y / 2.0f;
    const Vector2 uvLeft = worldToScreenUV(
        {.x = platLeftX, .y = platTopY}, mCamera, SCREEN_WIDTH, SCREEN_HEIGHT
    );
    const Vector2 uvRight = worldToScreenUV(
        {.x = platRightX, .y = platTopY}, mCamera, SCREEN_WIDTH, SCREEN_HEIGHT
    );
    waterY = 1.0f - uvLeft.y;
    waterRange = {.x = uvLeft.x, .y = uvRight.x};

    if (lvl1) lvl1->mSkipSlashes = true;
    if (lvl2) lvl2->mSkipSlashes = true;
    mWaterShader.beginScene();
    BeginMode2D(mCamera);
    waterLevel->render();
    EndMode2D();
    mWaterShader.endScene();
    if (lvl1) lvl1->mSkipSlashes = false;
    if (lvl2) lvl2->mSkipSlashes = false;
  }

  auto renderWaterSlashes = [&]() {
    if (lvl1) lvl1->renderSlashes();
    if (lvl2) lvl2->renderSlashes();
  };

  if (useSlashShader) {
    mSwordSlashShader.beginScene();
    if (useWaterShader) {
      mWaterShader.draw(waterY, waterRange);
      BeginMode2D(mCamera);
      renderWaterSlashes();
      EndMode2D();
    } else {
      BeginMode2D(mCamera);
      if (mCurrentScene) {
        mCurrentScene->render();
      }
      EndMode2D();
    }
  }

  BeginDrawing();

  if (useSlashShader) {
    mSwordSlashShader.endSceneAndDraw(activeSlashes);
  } else if (useWaterShader) {
    mWaterShader.draw(waterY, waterRange);
    BeginMode2D(mCamera);
    renderWaterSlashes();
    EndMode2D();
  } else {
    BeginMode2D(mCamera);
    if (mCurrentScene) {
      mCurrentScene->render();
    }
    EndMode2D();
  }

  if (mCurrentScene) {
    mCurrentScene->renderUI();
  }

  if (mAppStatus == DIALOGUE) {
    mDialogue.render(mPixelTexture, mFontTexture, SCREEN_WIDTH, SCREEN_HEIGHT);
  }

  if (mAppStatus == TRANSITION) {
    mTransition.render(mPixelTexture, SCREEN_WIDTH, SCREEN_HEIGHT);
  }

  EndDrawing();
}

void GameContext::shutdown() {
  mCurrentScene = nullptr;
  mLastRoom = nullptr;
  mCurrentBGM = nullptr;
  mMainMenu.reset();
  mWinMenu.reset();
  mDeadMenu.reset();
  mFallMenu.reset();
  mLevelDomainExp1.reset();
  mLevelDomainExp2.reset();
  mLevel8thFloor.reset();
  mLevelExterior.reset();
  mLevelHallway.reset();
  mLevelClassroom.reset();
  mLevelScaffolding.reset();
  mLevelCrowbarTest.reset();
  mPlasmaShader.unload();
  mSwordSlashShader.unload();
  mWaterShader.unload();
  mAuraShader.unload();
  mExplodeShader.unload();
  mFadeShader.unload();
  UnloadTexture(mInteractTexture);
  UnloadTexture(mWarningTexture);
  UnloadTexture(mExteriorFfgTexture);
  UnloadTexture(m8thFloorBgTexture);
  UnloadTexture(mExteriorFgTexture);
  UnloadTexture(mExteriorBgTexture);
  UnloadTexture(mHallwayBgTexture);
  UnloadTexture(mClassroomBgTexture);
  UnloadTexture(mScaffoldingFgTexture);
  UnloadTexture(mScaffoldingBgTexture);
  UnloadTexture(mRoom3BgTexture);
  UnloadTexture(mRoom2BgTexture);
  UnloadTexture(mRoom1BgTexture);
  UnloadTexture(mFontTexture);
  UnloadTexture(mPixelTexture);
  UnloadTexture(mNumbersTexture);
  UnloadTexture(mEndFallTexture);
  UnloadTexture(mEndDeadTexture);
  UnloadTexture(mEndWinTexture);
  UnloadTexture(mHealthBarTexture);
  UnloadTexture(mFileTexture);
  UnloadTexture(mFolderTexture);
  UnloadTexture(mMenuTexture);
  UnloadTexture(mCrowbarAttackTexture);
  UnloadTexture(mCrowbarRunTexture);
  UnloadTexture(mCrowbarIdleTexture);
  mBossAtlas.reset();
  UnloadTexture(mBossKneelTexture);
  UnloadTexture(mBossBlockTexture);
  UnloadTexture(mBossAttack3Texture);
  UnloadTexture(mBossAttack2Texture);
  UnloadTexture(mBossAttack1Texture);
  UnloadTexture(mBossDashTexture);
  UnloadTexture(mBossRunTexture);
  UnloadTexture(mBossWalkTexture);
  UnloadTexture(mBossIdleTexture);
  mCatAtlas.reset();
  UnloadTexture(mPlayerHurtTexture);
  UnloadTexture(mPlayerRollTexture);
  UnloadTexture(mPlayerAttackTexture);
  UnloadTexture(mPlayerCrouchWalkTexture);
  UnloadTexture(mPlayerCrouchIdleTexture);
  UnloadTexture(mPlayerFallingTexture);
  UnloadTexture(mPlayerRisingTexture);
  UnloadTexture(mPlayerRunTexture);
  UnloadTexture(mPlayerIdleTexture);
  for (Sound& slashSound : mSlashSounds) {
    UnloadSound(slashSound);
  }
  UnloadSound(mDoorSound);
  UnloadSound(mSwordClashSound);
  UnloadSound(mCrowbarSwingSound);
  UnloadSound(mSwordSwingSound);
  UnloadSound(mHurtSound);
  UnloadSound(mAirSwingSound);
  UnloadSound(mHitSound);
  UnloadMusicStream(mRoom3BGM);
  UnloadMusicStream(mRoom2BGM);
  UnloadMusicStream(mExteriorBGM);
  UnloadMusicStream(m8thFloorBGM);
  UnloadMusicStream(mScaffoldingBGM);
  UnloadMusicStream(mBGM);
  UnloadMusicStream(mMenuBGM);
  CloseAudioDevice();
  CloseWindow();
}
