#pragma once
#include "raylib.h"

struct Renderable {
  const Texture2D* mTexture;
  Vector2 mOrigin;
  Color mTint = WHITE;

  Renderable(
      const Texture2D* texture, Vector2 origin = {.x = 0.0f, .y = 0.0f}
  );
  virtual ~Renderable() = default;
  virtual void render(
      Vector2 renderLocation, Vector2 scale, bool mirror = false
  ) const = 0;
  virtual void tick(double deltaTime);
};

struct StaticSprite : public Renderable {
  StaticSprite(
      const Texture2D* texture, Vector2 origin = {.x = 0.0f, .y = 0.0f}
  );

  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      bool mirror = false
  ) const override;
};

struct HealthBar : public Renderable {
  int mMaxLives;
  int mLives;

  HealthBar(
      const Texture2D* texture,
      int maxLives = 3,
      Vector2 origin = {.x = 0.0f, .y = 0.0f}
  );

  void setState(int lives);
  void tick(double deltaTime) override;
  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      bool mirror = false
  ) const override;
};

struct FloatingSprite : public Renderable {
  float mAmplitude;
  float mFrequency;
  double mElapsed = 0.0;

  FloatingSprite(
      const Texture2D* texture,
      float amplitude = 1.0f,
      float frequency = 2.0f,
      Vector2 origin = {.x = 0.0f, .y = 0.0f}
  );

  void tick(double deltaTime) override;
  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      bool mirror = false
  ) const override;
};

struct AnimatedSprite : public Renderable {
  int mTotalFrames;
  int mCurrentFrame = 0;
  double mFrameDuration;
  double mElapsedTime = 0.0;
  bool mLoop;

  AnimatedSprite(
      const Texture2D* texture,
      int totalFrames,
      double fps = 12.0,
      bool loop = true,
      Vector2 origin = {.x = 0.0f, .y = 0.0f}
  );

  void tick(double deltaTime) override;
  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      bool mirror = false
  ) const override;
};

