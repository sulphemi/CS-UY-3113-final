#pragma once
#include <array>
#include <functional>
#include <vector>

#include "raylib.h"

struct GameContext;
struct Scene;

Vector2 worldToScreenUV(
    Vector2 worldPos, const Camera2D& camera, int screenWidth, int screenHeight
);

struct TransitionShader {
  Shader mShader = {};
  int mProgressLoc = -1;
  int mColorLoc = -1;
  int mCenterLoc = -1;
  int mAspectLoc = -1;
  bool mLoaded = false;

  void load(const char* fragmentPath);
  void unload();
  void render(
      const Texture2D& pixelTexture,
      float progress,
      Color color,
      Vector2 center,
      int screenWidth,
      int screenHeight
  ) const;
};

struct AuraShader {
  Shader mShader = {};
  int mCenterLoc = -1;
  int mAspectLoc = -1;
  int mTimeLoc = -1;
  int mStartupLoc = -1;
  int mScaleLoc = -1;
  bool mLoaded = false;

  void load(const char* fragmentPath);
  void unload();
  void begin(
      Vector2 center, float aspect, float time, float startup, float scale
  ) const;
  void end() const;
};

struct PlasmaShader {
  Shader mShader = {};
  int mAspectLoc = -1;
  int mTimeLoc = -1;
  int mOffsetLoc = -1;
  bool mLoaded = false;

  void load(const char* fragmentPath);
  void unload();
  void begin(float aspect, float time, Vector2 offset = {0.0f, 0.0f}) const;
  void end() const;
};

struct SwordSlashShader {
  static constexpr int MAX_SLASHES = 16;

  Shader mShader = {};
  RenderTexture2D mTarget = {};
  int mCountLoc = -1;
  std::array<int, MAX_SLASHES> mSlashesLocs{};
  bool mLoaded = false;

  void load(const char* fragmentPath, int screenWidth, int screenHeight);
  void unload();
  void beginScene() const;
  void endSceneAndDraw(const std::vector<Vector4>& slashes) const;
};

struct WaterShader {
  Shader mShader = {};
  RenderTexture2D mTarget = {};
  int mWaterYLoc = -1;
  int mWaterRangeLoc = -1;
  bool mLoaded = false;

  void load(const char* fragmentPath, int screenWidth, int screenHeight);
  void unload();
  void beginScene() const;
  void endScene() const;
  void draw(float waterY, Vector2 waterRange) const;
};

struct TransitionOptions {
  const TransitionShader* mOutShader = nullptr;
  const TransitionShader* mInShader = nullptr;
  float mOutDuration = 0.15f;
  float mInDuration = 0.15f;
  Color mColor = BLACK;
  Vector2 mCenter = {.x = 0.5f, .y = 0.5f};
  std::function<void()> mOnSceneInit = nullptr;
  std::function<void()> mOnComplete = nullptr;
};

struct RoomTransition {
  enum Phase : unsigned char { IDLE, TRANSITION_OUT, TRANSITION_IN };

  Phase mPhase = IDLE;
  Scene* mTargetScene = nullptr;
  TransitionOptions mOptions = {};
  float mElapsed = 0.0f;
  float mProgress = 0.0f;

  void start(
      Scene* targetScene, GameContext& ctx, TransitionOptions options = {}
  );
  void reset();
  bool update(float deltaTime, GameContext& ctx);
  void render(
      const Texture2D& pixelTexture, int screenWidth, int screenHeight
  ) const;
};

