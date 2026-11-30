#include <memory>
#include <vector>

#include "cat.hpp"
#include "raylib.h"
#include "variables.hpp"

const char* const TITLE = "cat";

// original sprite size
constexpr int ORIGINAL_WIDTH = 640, ORIGINAL_HEIGHT = 360;

// scale factor
extern constexpr int SCREEN_SCALE = 3;
constexpr Vector2 SCREEN_SCALE_VEC = {.x = SCREEN_SCALE, .y = SCREEN_SCALE};

// target screen params
extern constexpr int SCREEN_WIDTH = ORIGINAL_WIDTH * SCREEN_SCALE;
extern constexpr int SCREEN_HEIGHT = ORIGINAL_HEIGHT * SCREEN_SCALE;
constexpr int FPS = 60;

AppStatus gAppStatus = RUNNING;
GameState gGameState = {.lives = 3};

constexpr float FIXED_TIMESTEP = 1.0f / FPS;
float gTimeAccumulator = 0.0f;
float gPreviousTicks = 0.0f;

Texture2D gWinTexture;
Texture2D gLoseTexture;
Sound gPaperSound;
Sound gErrorSound;
Sound gFolderSound;
Sound gShutdownSound;
Sound gHitSound;
Sound gAirSwingSound;
Sound gHurtSound;
Sound gSwordSwingSound;
std::unique_ptr<EndScreen> gWinMenu =
    std::make_unique<EndScreen>(&gWinTexture, &gPaperSound);
std::unique_ptr<EndScreen> gLoseMenu =
    std::make_unique<EndScreen>(&gLoseTexture, &gShutdownSound);

Texture2D gRoom1BgTexture;

std::unique_ptr<GameLevel> gRoom = std::make_unique<GameLevel>(
    std::vector<Platform>{
        Platform({.x = 0.0f, .y = 100.0f}, {.x = 800.0f, .y = 32.0f}),
        Platform({.x = -416.0f, .y = 0.0f}, {.x = 32.0f, .y = 400.0f}),
        Platform({.x = 416.0f, .y = 0.0f}, {.x = 32.0f, .y = 400.0f}),
    },
    Vector2{.x = 0.0f, .y = 0.0f},
    400.0f,
    &gRoom1BgTexture,
    [](GameLevel& level) {
      level.mEnemies.push_back(
          std::make_unique<Boss1>(Vector2{.x = 150.0f, .y = 60.0f})
      );
    }
);

std::unique_ptr<GameLevel> gRoom2 = std::make_unique<GameLevel>(
    std::vector<Platform>{
        Platform({.x = 0.0f, .y = 100.0f}, {.x = 1200.0f, .y = 32.0f}),
    },
    Vector2{.x = 0.0f, .y = 65.0f},
    400.0f,
    &gRoom1BgTexture
);

Camera2D gCamera = {};
std::unique_ptr<MainMenu> gMainMenu;
Scene* gCurrentScene = nullptr;
Dialogue gDialogue;
TransitionShader gFadeShader;
TransitionShader gExplodeShader;
RoomTransition gTransition;

Texture2D gPlayerIdleTexture;
Texture2D gPlayerRunTexture;
Texture2D gPlayerRisingTexture;
Texture2D gPlayerFallingTexture;
Texture2D gPlayerCrouchIdleTexture;
Texture2D gPlayerCrouchWalkTexture;
Texture2D gPlayerAttackTexture;
Texture2D gPlayerRollTexture;
Texture2D gPlayerHurtTexture;
std::unique_ptr<PlayerAtlas> gCatAtlas;
Texture2D gBossIdleTexture;
Texture2D gBossWalkTexture;
Texture2D gBossRunTexture;
Texture2D gBossDashTexture;
Texture2D gBossAttack1Texture;
Texture2D gBossAttack2Texture;
Texture2D gBossAttack3Texture;
Texture2D gBossKneelTexture;
std::unique_ptr<BossAtlas> gBossAtlas;
Texture2D gMenuTexture;
Texture2D gSelectPlayTexture;
Texture2D gSelectExitTexture;
Texture2D gFolderTexture;
Texture2D gFileTexture;
Texture2D gHealthBarTexture;
Texture2D gNumbersTexture;
Texture2D gPixelTexture;
Texture2D gFontTexture;
Music gBGM;

void startGame() {
  gRoom->initialise();

  gCamera.offset = {
      .x = SCREEN_WIDTH / 2.0f,
      .y = SCREEN_HEIGHT / 2.0f,
  };
  gCamera.rotation = 0.0f;
  gCamera.zoom = SCREEN_SCALE * 2.0f;
  gCamera.target = gRoom->mPlayer.mPosition;
  gCurrentScene = gRoom.get();
}

void triggerLose() {
  gCurrentScene = gLoseMenu.get();
  gCurrentScene->initialise();
}

void resetMenuCamera() {
  gCamera.offset = {.x = 0.0f, .y = 0.0f};
  gCamera.rotation = 0.0f;
  gCamera.zoom = static_cast<float>(SCREEN_SCALE);
  gCamera.target = {.x = 0.0f, .y = 0.0f};
}

void reset() {
  gAppStatus = RUNNING;
  gGameState.lives = 3;
  gTransition.reset();
  gDialogue.mLines.clear();
  gDialogue.mOnComplete = nullptr;
  gDialogue.mCurrentIndex = 0;
  gDialogue.mJustClosed = false;
  gMainMenu = std::make_unique<MainMenu>();
  gMainMenu->initialise();
  gRoom->initialise();
  gRoom2->initialise();
  gCurrentScene = gMainMenu.get();

  resetMenuCamera();

  gPreviousTicks = static_cast<float>(GetTime());
}

void init() {
  InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, TITLE);
  InitAudioDevice();
  SetTargetFPS(FPS);

  gBGM = LoadMusicStream("assets/sounds/pompeii.mp3");
  SetMusicVolume(gBGM, 0.33f);
  PlayMusicStream(gBGM);

  gPaperSound = LoadSound("assets/sounds/paper.ogg");
  gErrorSound = LoadSound("assets/sounds/error.ogg");
  gFolderSound = LoadSound("assets/sounds/folder.ogg");
  gShutdownSound = LoadSound("assets/sounds/shutdown.mp3");
  gHitSound = LoadSound("assets/sounds/hit.mp3");
  gAirSwingSound = LoadSound("assets/sounds/air-swing.ogg");
  gHurtSound = LoadSound("assets/sounds/hurt.mp3");
  gSwordSwingSound = LoadSound("assets/sounds/sword-swing.mp3");

  SetSoundVolume(gErrorSound, 0.33f);
  SetSoundVolume(gShutdownSound, 0.33f);

  gPlayerIdleTexture = LoadTexture("assets/sprites/player/player-idle.png");
  gPlayerRunTexture = LoadTexture("assets/sprites/player/player-run.png");
  gPlayerRisingTexture = LoadTexture("assets/sprites/player/player-rising.png");
  gPlayerFallingTexture =
      LoadTexture("assets/sprites/player/player-falling.png");
  gPlayerCrouchIdleTexture =
      LoadTexture("assets/sprites/player/player-crouch-idle.png");
  gPlayerCrouchWalkTexture =
      LoadTexture("assets/sprites/player/player-crouch-walk.png");
  gPlayerAttackTexture = LoadTexture("assets/sprites/player/player-attack.png");
  gPlayerRollTexture = LoadTexture("assets/sprites/player/player-roll.png");
  gPlayerHurtTexture = LoadTexture("assets/sprites/player/player-hurt.png");
  gCatAtlas = std::make_unique<PlayerAtlas>(
      &gPlayerIdleTexture,
      &gPlayerRunTexture,
      &gPlayerRisingTexture,
      &gPlayerFallingTexture,
      &gPlayerCrouchIdleTexture,
      &gPlayerCrouchWalkTexture,
      &gPlayerAttackTexture,
      &gPlayerRollTexture,
      &gPlayerHurtTexture,
      12.0
  );
  gBossIdleTexture = LoadTexture("assets/sprites/samurai/idle.png");
  gBossWalkTexture = LoadTexture("assets/sprites/samurai/walk.png");
  gBossRunTexture = LoadTexture("assets/sprites/samurai/run.png");
  gBossDashTexture = LoadTexture("assets/sprites/samurai/dash.png");
  gBossAttack1Texture = LoadTexture("assets/sprites/samurai/attack1.png");
  gBossAttack2Texture = LoadTexture("assets/sprites/samurai/attack2.png");
  gBossAttack3Texture = LoadTexture("assets/sprites/samurai/attack3.png");
  gBossKneelTexture = LoadTexture("assets/sprites/samurai/kneel.png");
  gBossAtlas = std::make_unique<BossAtlas>(
      &gBossIdleTexture,
      &gBossWalkTexture,
      &gBossRunTexture,
      &gBossDashTexture,
      &gBossAttack1Texture,
      &gBossAttack2Texture,
      &gBossAttack3Texture,
      12.0
  );
  gMenuTexture = LoadTexture("assets/sprites/main-menu.png");
  gSelectPlayTexture = LoadTexture("assets/sprites/select-play.png");
  gSelectExitTexture = LoadTexture("assets/sprites/select-exit.png");
  gFolderTexture = LoadTexture("assets/sprites/folder.png");
  gFileTexture = LoadTexture("assets/sprites/file.png");
  gHealthBarTexture = LoadTexture("assets/sprites/health-bar.png");
  gWinTexture = LoadTexture("assets/sprites/win.png");
  gLoseTexture = LoadTexture("assets/sprites/lose.png");
  gNumbersTexture = LoadTexture("assets/sprites/numbers.png");
  gPixelTexture = LoadTexture("assets/sprites/pixel.png");
  gFontTexture = LoadTexture("assets/sprites/vt323.png");
  gRoom1BgTexture = LoadTexture("assets/sprites/bg/room1bg.png");

  gFadeShader.load("shaders/fade.glsl");
  gExplodeShader.load("shaders/explode.glsl");

  gRoom->initialise();
  gRoom2->initialise();

  reset();
}

void processInput(float deltaTime) {
  if (WindowShouldClose()) {
    gAppStatus = TERMINATED;
    return;
  }

  if (gCurrentScene) {
    gCurrentScene->processInput(deltaTime);
  }
}

void processInputGameOver(float /*deltaTime*/) {
  if (WindowShouldClose()) {
    gAppStatus = TERMINATED;
    return;
  }
  if (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ENTER)) {
    reset();
  }
}

void update(float deltaTime) {
  deltaTime += gTimeAccumulator;

  if (deltaTime < FIXED_TIMESTEP) {
    gTimeAccumulator = deltaTime;
    return;
  }

  while (deltaTime >= FIXED_TIMESTEP) {
    if (gCurrentScene) {
      gCurrentScene->update(FIXED_TIMESTEP);
    }
    deltaTime -= FIXED_TIMESTEP;
  }

  if (gCurrentScene) {
    if (const Vector2* target = gCurrentScene->getCameraTarget()) {
      gCamera.target = *target;
    }
  }

  gTimeAccumulator = deltaTime;
}

void updateTransition(float deltaTime) {
  deltaTime += gTimeAccumulator;

  if (deltaTime < FIXED_TIMESTEP) {
    gTimeAccumulator = deltaTime;
    return;
  }

  while (deltaTime >= FIXED_TIMESTEP) {
    if (gCurrentScene) {
      gCurrentScene->updateTransition(FIXED_TIMESTEP);
    }
    const bool finished = gTransition.update(FIXED_TIMESTEP);
    deltaTime -= FIXED_TIMESTEP;
    if (finished) {
      break;
    }
  }

  gTimeAccumulator = deltaTime;
}

void render(double /*deltaTime*/) {
  BeginDrawing();

  BeginMode2D(gCamera);
  if (gCurrentScene) {
    gCurrentScene->render();
  }
  EndMode2D();

  if (gCurrentScene) {
    gCurrentScene->renderUI();
  }

  if (gAppStatus == DIALOGUE) {
    gDialogue.render(SCREEN_WIDTH, SCREEN_HEIGHT);
  }

  if (gAppStatus == TRANSITION) {
    gTransition.render(SCREEN_WIDTH, SCREEN_HEIGHT);
  }

  EndDrawing();
}

void shutdown() {
  gCurrentScene = nullptr;
  gMainMenu.reset();
  gWinMenu.reset();
  gLoseMenu.reset();
  gRoom.reset();
  gRoom2.reset();
  gExplodeShader.unload();
  gFadeShader.unload();
  UnloadTexture(gRoom1BgTexture);
  UnloadTexture(gFontTexture);
  UnloadTexture(gPixelTexture);
  UnloadTexture(gNumbersTexture);
  UnloadTexture(gLoseTexture);
  UnloadTexture(gWinTexture);
  UnloadTexture(gHealthBarTexture);
  UnloadTexture(gFileTexture);
  UnloadTexture(gFolderTexture);
  UnloadTexture(gSelectExitTexture);
  UnloadTexture(gSelectPlayTexture);
  UnloadTexture(gMenuTexture);
  gBossAtlas.reset();
  UnloadTexture(gBossKneelTexture);
  UnloadTexture(gBossAttack3Texture);
  UnloadTexture(gBossAttack2Texture);
  UnloadTexture(gBossAttack1Texture);
  UnloadTexture(gBossDashTexture);
  UnloadTexture(gBossRunTexture);
  UnloadTexture(gBossWalkTexture);
  UnloadTexture(gBossIdleTexture);
  gCatAtlas.reset();
  UnloadTexture(gPlayerHurtTexture);
  UnloadTexture(gPlayerRollTexture);
  UnloadTexture(gPlayerAttackTexture);
  UnloadTexture(gPlayerCrouchWalkTexture);
  UnloadTexture(gPlayerCrouchIdleTexture);
  UnloadTexture(gPlayerFallingTexture);
  UnloadTexture(gPlayerRisingTexture);
  UnloadTexture(gPlayerRunTexture);
  UnloadTexture(gPlayerIdleTexture);
  UnloadSound(gSwordSwingSound);
  UnloadSound(gHurtSound);
  UnloadSound(gAirSwingSound);
  UnloadSound(gHitSound);
  UnloadSound(gShutdownSound);
  UnloadSound(gFolderSound);
  UnloadSound(gErrorSound);
  UnloadSound(gPaperSound);
  UnloadMusicStream(gBGM);
  CloseAudioDevice();
  CloseWindow();
}

int main() {
  init();

  while (gAppStatus != TERMINATED) {
    UpdateMusicStream(gBGM);
    float deltaTime = static_cast<float>(GetTime() - gPreviousTicks);
    gPreviousTicks = static_cast<float>(GetTime());

    switch (gAppStatus) {
      case RUNNING:
        processInput(deltaTime);
        update(deltaTime);
        render(deltaTime);
        break;
      case GAMEOVER:
        render(deltaTime);
        processInputGameOver(deltaTime);
        break;
      case GAMEWIN:
        render(deltaTime);
        processInputGameOver(deltaTime);
        break;
      case DIALOGUE:
        render(deltaTime);
        gDialogue.processInput();
        break;
      case TRANSITION:
        if (WindowShouldClose()) {
          gAppStatus = TERMINATED;
          break;
        }
        updateTransition(deltaTime);
        render(deltaTime);
        break;
      default:
        break;
    }
  }

  shutdown();

  return 0;
}
