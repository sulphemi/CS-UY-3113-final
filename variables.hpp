#pragma once
#include <numbers>

#include "raylib.h"

// TODO: man idfk
#undef PI
constexpr float PI = std::numbers::pi_v<float>;

enum AppStatus : char {
  RUNNING,
  TERMINATED,
  GAMEOVER,
  GAMEWIN,
  DIALOGUE,
  TRANSITION
};

constexpr int ORIGINAL_WIDTH = 640;
constexpr int ORIGINAL_HEIGHT = 360;
constexpr int SCREEN_SCALE = 2;
constexpr Vector2 SCREEN_SCALE_VEC = {.x = SCREEN_SCALE, .y = SCREEN_SCALE};
constexpr int SCREEN_WIDTH = ORIGINAL_WIDTH * SCREEN_SCALE;
constexpr int SCREEN_HEIGHT = ORIGINAL_HEIGHT * SCREEN_SCALE;
constexpr int FPS = 60;
constexpr float FIXED_TIMESTEP = 1.0f / FPS;
constexpr float BGM_VOLUME = 0.33f;
constexpr float ROOM2_DURATION = 64.0365f;
constexpr float ROOM3_BGM_START_TIME = 58.174f;
constexpr int SLASH_SOUND_COUNT = 6;
constexpr float CAMERA_VIEW_FRACTION = 1.0f / 3.0f;
constexpr float CAMERA_LOOK_AHEAD = 60.0f;
constexpr float CAMERA_SMOOTH_SPEED = 8.0f;

constexpr int PLAYER_MAX_HP = 10;
constexpr int BOSS_MAX_HP = 30;
constexpr int BOSS2_MAX_HP = 50;
constexpr int CROWBAR_ENEMY_MAX_HP = 5;

struct GameState {
  int hp = PLAYER_MAX_HP;
  int maxHp = PLAYER_MAX_HP;
  bool mSeenClassroomIntro = false;
  bool mTalkedToEngineer = false;
  bool mEncounteredCrowbar = false;
  bool mDoorBlockerAlive = true;
};

// clang-format off


// clang-format on