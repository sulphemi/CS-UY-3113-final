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
GameState gGameState = {.hp = PLAYER_MAX_HP, .maxHp = PLAYER_MAX_HP};

constexpr float FIXED_TIMESTEP = 1.0f / FPS;
float gTimeAccumulator = 0.0f;
float gPreviousTicks = 0.0f;

Texture2D gEndWinTexture;
Texture2D gEndDeadTexture;
Texture2D gEndFallTexture;
Sound gHitSound;
Sound gAirSwingSound;
Sound gHurtSound;
Sound gSwordSwingSound;
Sound gSwordClashSound;
std::array<Sound, 6> gSlashSounds;
size_t gSlashSoundIndex = 0;

void playSlashSound() {
  PlaySound(gSlashSounds[gSlashSoundIndex]);
  gSlashSoundIndex = (gSlashSoundIndex + 1) % gSlashSounds.size();
}
std::unique_ptr<EndScreen> gWinMenu =
    std::make_unique<EndScreen>(&gEndWinTexture, nullptr, false);
std::unique_ptr<EndScreen> gDeadMenu =
    std::make_unique<EndScreen>(&gEndDeadTexture, nullptr, true);
std::unique_ptr<EndScreen> gFallMenu =
    std::make_unique<EndScreen>(&gEndFallTexture, nullptr, true);

Texture2D gRoom1BgTexture;
Texture2D gRoom2BgTexture;
Texture2D gRoom3BgTexture;

Music gBGM;
Music gRoom2BGM;
Music gRoom3BGM;
Music* gCurrentBGM = nullptr;

constexpr float BGM_VOLUME = 0.33f;
constexpr float ROOM2_DURATION = 64.37f;
constexpr float ROOM3_BGM_START_TIME = 58.174f;

void switchBGM(Music* nextMusic, float seekSeconds = 0.0f) {
  if (!nextMusic) return;
  if (gCurrentBGM) {
    SetMusicVolume(*gCurrentBGM, 0.0f);
  }
  gCurrentBGM = nextMusic;
  SetMusicVolume(*gCurrentBGM, BGM_VOLUME);
  PlayMusicStream(*gCurrentBGM);
  SeekMusicStream(*gCurrentBGM, seekSeconds);
  UpdateMusicStream(*gCurrentBGM);
}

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

std::unique_ptr<GameLevel> gRoom3 = std::make_unique<Room3Level>(
    std::vector<Platform>{
        Platform({.x = 0.0f, .y = 100.0f}, {.x = 320.0f, .y = 4.0f}),
    },
    Vector2{.x = -40.0f, .y = 79.0f},
    400.0f,
    &gRoom3BgTexture,
    [](GameLevel& level) {
      switchBGM(&gRoom3BGM, ROOM3_BGM_START_TIME);
      level.mEnemies.push_back(
          std::make_unique<Boss2>(Vector2{.x = 0.0f, .y = 74.0f})
      );
    }
);

std::unique_ptr<GameLevel> gRoom2 = std::make_unique<Room2Level>(
    std::vector<Platform>{
        Platform({.x = 0.0f, .y = 100.0f}, {.x = 320.0f, .y = 4.0f})
    },
    Vector2{.x = 0.0f, .y = 79.0f},
    ROOM2_DURATION,
    gRoom3.get(),
    TransitionOptions{
        .mOutShader = &gFadeShader,
        .mInShader = &gFadeShader,
        .mOutDuration = 5.0f,
        .mInDuration = 2.0f,
        .mColor = WHITE,
    },
    400.0f,
    &gRoom2BgTexture,
    [](GameLevel& /*level*/) { switchBGM(&gRoom2BGM, 0.0f); }
);

Camera2D gCamera = {};
std::unique_ptr<MainMenu> gMainMenu;
Scene* gCurrentScene = nullptr;
Scene* gLastRoom = nullptr;
Dialogue gDialogue;
TransitionShader gFadeShader;
TransitionShader gExplodeShader;
AuraShader gAuraShader;
PlasmaShader gPlasmaShader;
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
Texture2D gBossBlockTexture;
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
Texture2D gWarningTexture;

void setupGameCamera(const Scene* scene) {
  gCamera.offset = {
      .x = SCREEN_WIDTH / 2.0f,
      .y = SCREEN_HEIGHT / 2.0f,
  };
  gCamera.rotation = 0.0f;
  gCamera.zoom = SCREEN_SCALE * 2.0f;
  if (scene) {
    if (const Vector2* target = scene->getCameraTarget()) {
      gCamera.target = *target;
    }
  }
}

void startGame() {
  gGameState.hp = gGameState.maxHp;
  gRoom->initialise();
  setupGameCamera(gRoom.get());
  gCurrentScene = gRoom.get();
}

void triggerDead() {
  gLastRoom = gCurrentScene;
  gCurrentScene = gDeadMenu.get();
  gCurrentScene->initialise();
}

void triggerFall() {
  gLastRoom = gCurrentScene;
  gCurrentScene = gFallMenu.get();
  gCurrentScene->initialise();
}

void triggerWin() {
  gCurrentScene = gWinMenu.get();
  gCurrentScene->initialise();
}

void retryLastRoom() {
  gAppStatus = RUNNING;
  gGameState.hp = gGameState.maxHp;
  gTransition.reset();
  gDialogue.mLines.clear();
  gDialogue.mOnComplete = nullptr;
  gDialogue.mCurrentIndex = 0;
  gDialogue.mJustClosed = false;

  Scene* targetRoom = gLastRoom ? gLastRoom : gRoom.get();
  gCurrentScene = targetRoom;
  gCurrentScene->initialise();
  setupGameCamera(gCurrentScene);

  gTimeAccumulator = 0.0f;
  gPreviousTicks = static_cast<float>(GetTime());
}

void resetMenuCamera() {
  gCamera.offset = {.x = 0.0f, .y = 0.0f};
  gCamera.rotation = 0.0f;
  gCamera.zoom = static_cast<float>(SCREEN_SCALE);
  gCamera.target = {.x = 0.0f, .y = 0.0f};
}

void reset() {
  gAppStatus = RUNNING;
  gGameState.hp = gGameState.maxHp;
  gLastRoom = nullptr;
  gTransition.reset();
  gDialogue.mLines.clear();
  gDialogue.mOnComplete = nullptr;
  gDialogue.mCurrentIndex = 0;
  gDialogue.mJustClosed = false;
  gMainMenu = std::make_unique<MainMenu>();
  gMainMenu->initialise();
  gRoom->initialise();
  gCurrentScene = gMainMenu.get();
  if (gCurrentBGM != &gBGM) {
    switchBGM(&gBGM, 0.0f);
  }

  resetMenuCamera();

  gPreviousTicks = static_cast<float>(GetTime());
}

void init() {
  InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, TITLE);
  InitAudioDevice();
  SetTargetFPS(FPS);

  gBGM = LoadMusicStream("assets/sounds/pompeii.mp3");
  gRoom2BGM = LoadMusicStream("assets/sounds/Sky Over Tokyo - pt1.ogg");
  gRoom2BGM.looping = false;
  gRoom3BGM = LoadMusicStream("assets/sounds/Sky Over Tokyo - loop.ogg");
  gRoom3BGM.looping = true;
  SetMusicVolume(gBGM, BGM_VOLUME);
  SetMusicVolume(gRoom2BGM, 0.0f);
  SetMusicVolume(gRoom3BGM, 0.0f);
  gCurrentBGM = &gBGM;
  PlayMusicStream(*gCurrentBGM);

  gHitSound = LoadSound("assets/sounds/hit.mp3");
  gAirSwingSound = LoadSound("assets/sounds/air-swing.ogg");
  gHurtSound = LoadSound("assets/sounds/hurt.mp3");
  gSwordSwingSound = LoadSound("assets/sounds/sword-swing.mp3");
  gSwordClashSound = LoadSound("assets/sounds/sword-clash.mp3");
  for (Sound& slashSound : gSlashSounds) {
    slashSound = LoadSound("assets/sounds/slash.ogg");
    SetSoundVolume(slashSound, 0.15f);
  }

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
  gBossBlockTexture = LoadTexture("assets/sprites/samurai/block.png");
  gBossKneelTexture = LoadTexture("assets/sprites/samurai/kneel.png");
  gBossAtlas = std::make_unique<BossAtlas>(
      &gBossIdleTexture,
      &gBossWalkTexture,
      &gBossRunTexture,
      &gBossDashTexture,
      &gBossAttack1Texture,
      &gBossAttack2Texture,
      &gBossAttack3Texture,
      &gBossBlockTexture,
      12.0
  );
  gMenuTexture = LoadTexture("assets/sprites/main-menu.png");
  gSelectPlayTexture = LoadTexture("assets/sprites/select-play.png");
  gSelectExitTexture = LoadTexture("assets/sprites/select-exit.png");
  gFolderTexture = LoadTexture("assets/sprites/folder.png");
  gFileTexture = LoadTexture("assets/sprites/file.png");
  gHealthBarTexture = LoadTexture("assets/sprites/health-bar.png");
  gEndWinTexture = LoadTexture("assets/sprites/endscreen/end-win.png");
  gEndDeadTexture = LoadTexture("assets/sprites/endscreen/end-dead.png");
  gEndFallTexture = LoadTexture("assets/sprites/endscreen/end-fall.png");
  gNumbersTexture = LoadTexture("assets/sprites/numbers.png");
  gPixelTexture = LoadTexture("assets/sprites/pixel.png");
  gFontTexture = LoadTexture("assets/sprites/vt323.png");
  gWarningTexture = LoadTexture("assets/sprites/warning.png");
  gRoom1BgTexture = LoadTexture("assets/sprites/bg/room1bg.png");
  gRoom2BgTexture = LoadTexture("assets/sprites/bg/room2bg.png");
  gRoom3BgTexture = LoadTexture("assets/sprites/bg/room3bg.png");

  gFadeShader.load("shaders/fade.glsl");
  gExplodeShader.load("shaders/explode.glsl");
  gAuraShader.load("shaders/aura.glsl");
  gPlasmaShader.load("shaders/plasma.glsl");

  gRoom->initialise();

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
    if (gAppStatus != RUNNING) {
      break;
    }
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
  gLastRoom = nullptr;
  gCurrentBGM = nullptr;
  gMainMenu.reset();
  gWinMenu.reset();
  gDeadMenu.reset();
  gFallMenu.reset();
  gRoom2.reset();
  gRoom3.reset();
  gRoom.reset();
  gPlasmaShader.unload();
  gAuraShader.unload();
  gExplodeShader.unload();
  gFadeShader.unload();
  UnloadTexture(gWarningTexture);
  UnloadTexture(gRoom1BgTexture);
  UnloadTexture(gFontTexture);
  UnloadTexture(gPixelTexture);
  UnloadTexture(gNumbersTexture);
  UnloadTexture(gEndFallTexture);
  UnloadTexture(gEndDeadTexture);
  UnloadTexture(gEndWinTexture);
  UnloadTexture(gHealthBarTexture);
  UnloadTexture(gFileTexture);
  UnloadTexture(gFolderTexture);
  UnloadTexture(gSelectExitTexture);
  UnloadTexture(gSelectPlayTexture);
  UnloadTexture(gMenuTexture);
  gBossAtlas.reset();
  UnloadTexture(gBossKneelTexture);
  UnloadTexture(gBossBlockTexture);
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
  for (Sound& gSlashSound : gSlashSounds) {
    UnloadSound(gSlashSound);
  }
  UnloadSound(gSwordClashSound);
  UnloadSound(gSwordSwingSound);
  UnloadSound(gHurtSound);
  UnloadSound(gAirSwingSound);
  UnloadSound(gHitSound);
  UnloadMusicStream(gRoom3BGM);
  UnloadMusicStream(gRoom2BGM);
  UnloadMusicStream(gBGM);
  CloseAudioDevice();
  CloseWindow();
}

int main() {
  init();

  while (gAppStatus != TERMINATED) {
    if (gCurrentBGM) {
      UpdateMusicStream(*gCurrentBGM);
    }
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
