#include <memory>
#include <vector>

#include "cat.hpp"
#include "raylib.h"
#include "variables.hpp"

const char* const TITLE = "cat";

// original sprite size
constexpr int ORIGINAL_WIDTH = 640, ORIGINAL_HEIGHT = 360;

// scale factor
constexpr int SCREEN_SCALE = 2;
constexpr Vector2 SCREEN_SCALE_VEC = {.x = SCREEN_SCALE, .y = SCREEN_SCALE};

// target screen params
constexpr int SCREEN_WIDTH = ORIGINAL_WIDTH * SCREEN_SCALE,
              SCREEN_HEIGHT = ORIGINAL_HEIGHT * SCREEN_SCALE;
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
std::unique_ptr<EndScreen> gWinMenu =
    std::make_unique<EndScreen>(&gWinTexture, &gPaperSound);
std::unique_ptr<EndScreen> gLoseMenu =
    std::make_unique<EndScreen>(&gLoseTexture, &gShutdownSound);

std::unique_ptr<GameLevel> gWinLevel = std::make_unique<GameLevel>(
    winTiles,
    20,
    10,
    16.0f,
    Vector2{.x = 2.5f, .y = 1.0f},
    Vector2{.x = 17.0f, .y = 6.0f},
    gWinMenu.get(),
    &gFileTexture
);

std::unique_ptr<BossLevel> gLevel4 = std::make_unique<BossLevel>(
    room4Tiles,
    72,
    10,
    16.0f,
    Vector2{.x = 1.0f, .y = 1.0f},
    Vector2{.x = 69.0f, .y = 6.0f},
    gWinLevel.get()
);

std::unique_ptr<GameLevel> gLevel3 = std::make_unique<GameLevel>(
    room3Tiles,
    40,
    10,
    16.0f,
    Vector2{.x = 1.0f, .y = 1.0f},
    Vector2{.x = 37.0f, .y = 6.0f},
    gLevel4.get()
);

std::unique_ptr<GameLevel> gLevel2 = std::make_unique<GameLevel>(
    room2Tiles,
    30,
    10,
    16.0f,
    Vector2{.x = 1.0f, .y = 1.0f},
    Vector2{.x = 27.0f, .y = 6.0f},
    gLevel3.get()
);

std::unique_ptr<GameLevel> gLevel1 = std::make_unique<GameLevel>(
    room1Tiles,
    26,
    5,
    16.0f,
    Vector2{.x = 2.5f, .y = 1.0f},
    Vector2{.x = 23.0f, .y = -1.0f},
    gLevel2.get()
);

Camera2D gCamera = {};
std::unique_ptr<MainMenu> gMainMenu;
Scene* gCurrentScene = nullptr;

Texture2D gTilesetTexture;
std::unique_ptr<TileSet> gTileSet;
Texture2D gCatTexture;
std::unique_ptr<CatAtlas> gCatAtlas;
Texture2D gMenuTexture;
Texture2D gSelectPlayTexture;
Texture2D gSelectExitTexture;
Texture2D gFolderTexture;
Texture2D gFileTexture;
Texture2D gHealthBarTexture;
Texture2D gNumbersTexture;
Texture2D gParticleTexture;
Music gBGM;

void startGame() {
  gLevel1->initialise();
  gCamera.offset = {
      .x = SCREEN_WIDTH / 2.0f,
      .y = SCREEN_HEIGHT / 2.0f,
  };
  gCamera.rotation = 0.0f;
  gCamera.zoom = SCREEN_SCALE * 2.0f;
  gCamera.target = gLevel1->mPlayer.mPosition;
  gCurrentScene = gLevel1.get();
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
  gMainMenu = std::make_unique<MainMenu>();
  gMainMenu->initialise();
  gLevel1->initialise();
  std::vector<std::unique_ptr<Enemy>> level2Enemies;
  level2Enemies.push_back(
      std::make_unique<WandererEnemy>(Vector2{.x = 11.0f, .y = 6.0f})
  );
  gLevel2->setEnemies(std::move(level2Enemies));
  gLevel2->initialise();
  std::vector<std::unique_ptr<Enemy>> level3Enemies;
  level3Enemies.push_back(
      std::make_unique<FlyingEnemy>(Vector2{.x = 7.0f, .y = 3.0f})
  );
  level3Enemies.push_back(
      std::make_unique<FlyingEnemy>(Vector2{.x = 18.0f, .y = 3.0f})
  );
  level3Enemies.push_back(
      std::make_unique<FlyingEnemy>(Vector2{.x = 37.0f, .y = 5.0f})
  );
  gLevel3->setEnemies(std::move(level3Enemies));
  gLevel3->initialise();
  gLevel4->mProjectileSpawnInterval = 3.0f;
  gLevel4->initialise();
  gWinLevel->initialise();
  gCurrentScene = gMainMenu.get();

  gWinLevel->mGoal->mSprite = std::make_unique<FloatingSprite>(&gFileTexture);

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

  SetSoundVolume(gErrorSound, 0.33f);
  SetSoundVolume(gShutdownSound, 0.33f);

  gTilesetTexture = LoadTexture("assets/sprites/tileset.png");
  gTileSet = std::make_unique<TileSet>(&gTilesetTexture, 14, 3);
  gCatTexture = LoadTexture("assets/sprites/cat.png");
  gCatAtlas = std::make_unique<CatAtlas>(&gCatTexture, 12.0);
  gMenuTexture = LoadTexture("assets/sprites/main-menu.png");
  gSelectPlayTexture = LoadTexture("assets/sprites/select-play.png");
  gSelectExitTexture = LoadTexture("assets/sprites/select-exit.png");
  gFolderTexture = LoadTexture("assets/sprites/folder.png");
  gFileTexture = LoadTexture("assets/sprites/file.png");
  gHealthBarTexture = LoadTexture("assets/sprites/health-bar.png");
  gWinTexture = LoadTexture("assets/sprites/win.png");
  gLoseTexture = LoadTexture("assets/sprites/lose.png");
  gNumbersTexture = LoadTexture("assets/sprites/numbers.png");
  gParticleTexture = LoadTexture("assets/sprites/particle.png");

  gLevel1->initialise();
  gLevel2->initialise();
  gLevel3->initialise();
  gLevel4->initialise();
  gWinLevel->initialise();

  reset();
}

void processInput(float deltaTime) {
  if (WindowShouldClose()) {
    gAppStatus = TERMINATED;
    return;
  }

  if (IsKeyPressed(KEY_ONE)) {
    gCamera.offset = {
        .x = SCREEN_WIDTH / 2.0f,
        .y = SCREEN_HEIGHT / 2.0f,
    };
    gCamera.zoom = SCREEN_SCALE * 2.0f;
    gCamera.target = gLevel1->mPlayer.mPosition;
    gCurrentScene = gLevel1.get();
  }

  if (IsKeyPressed(KEY_TWO)) {
    gCamera.offset = {
        .x = SCREEN_WIDTH / 2.0f,
        .y = SCREEN_HEIGHT / 2.0f,
    };
    gCamera.zoom = SCREEN_SCALE * 2.0f;
    gCamera.target = gLevel2->mPlayer.mPosition;
    gCurrentScene = gLevel2.get();
  }

  if (IsKeyPressed(KEY_THREE)) {
    gCamera.offset = {
        .x = SCREEN_WIDTH / 2.0f,
        .y = SCREEN_HEIGHT / 2.0f,
    };
    gCamera.zoom = SCREEN_SCALE * 2.0f;
    gCamera.target = gLevel3->mPlayer.mPosition;
    gCurrentScene = gLevel3.get();
  }

  if (IsKeyPressed(KEY_FOUR)) {
    gCamera.offset = {
        .x = SCREEN_WIDTH / 2.0f,
        .y = SCREEN_HEIGHT / 2.0f,
    };
    gCamera.zoom = SCREEN_SCALE * 2.0f;
    gCamera.target = gLevel4->mPlayer.mPosition;
    gCurrentScene = gLevel4.get();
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

  EndDrawing();
}

void shutdown() {
  gCurrentScene = nullptr;
  gMainMenu.reset();
  gWinMenu.reset();
  gLoseMenu.reset();
  gLevel1.reset();
  UnloadTexture(gParticleTexture);
  UnloadTexture(gNumbersTexture);
  UnloadTexture(gLoseTexture);
  UnloadTexture(gWinTexture);
  UnloadTexture(gHealthBarTexture);
  UnloadTexture(gFileTexture);
  UnloadTexture(gFolderTexture);
  UnloadTexture(gSelectExitTexture);
  UnloadTexture(gSelectPlayTexture);
  UnloadTexture(gMenuTexture);
  gCatAtlas.reset();
  UnloadTexture(gCatTexture);
  gTileSet.reset();
  UnloadTexture(gTilesetTexture);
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
      default:
        break;
    }
  }

  shutdown();

  return 0;
}
