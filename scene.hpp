#pragma once
#include "raylib.h"
#include "variables.hpp"

struct GameContext;

constexpr Color EIGENGRAU = {.r = 0x16, .g = 0x16, .b = 0x1d, .a = 0xff};
constexpr Color CREAM_WHITE = {.r = 248, .g = 242, .b = 227, .a = 255};
constexpr Color NAVY_BLACK = {.r = 8, .g = 33, .b = 53, .a = 255};

struct Scene {
  GameContext& mCtx;
  Vector2 mOrigin = {.x = 0.0f, .y = 0.0f};
  Color mBackgroundColor = EIGENGRAU;

  explicit Scene(GameContext& ctx) :
      mCtx(ctx) {}
  virtual ~Scene() = default;

  virtual void initialise() = 0;
  virtual void processInput(float deltaTime) = 0;
  virtual void update(float deltaTime) = 0;
  virtual void updateTransition(float /*deltaTime*/) {}
  virtual void render() = 0;
  virtual void renderUI() {}
  virtual void shutdown() = 0;
  virtual const Vector2* getCameraTarget() const { return nullptr; }
  virtual bool getCameraBounds(Rectangle& /*outBounds*/) const { return false; }
  virtual float getCameraZoom() const {
    return static_cast<float>(SCREEN_SCALE) * 2.0f;
  }
};
