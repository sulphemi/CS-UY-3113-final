#include "renderable.hpp"

#include <cmath>

#include "variables.hpp"

Renderable::Renderable(const Texture2D* texture, Vector2 origin) :
    mTexture(texture),
    mOrigin(origin) {}

void Renderable::tick(double /*deltaTime*/) {}

StaticSprite::StaticSprite(const Texture2D* texture, Vector2 origin) :
    Renderable(texture, origin) {}

void StaticSprite::render(
    Vector2 renderLocation, Vector2 scale, bool mirror
) const {
  if (!mTexture) return;
  float textureWidth = static_cast<float>(mTexture->width);
  float textureHeight = static_cast<float>(mTexture->height);

  DrawTexturePro(
      *mTexture,
      Rectangle{
          .x = 0.0f,
          .y = 0.0f,
          .width = mirror ? -textureWidth : textureWidth,
          .height = textureHeight
      },
      Rectangle{
          .x = renderLocation.x,
          .y = renderLocation.y,
          .width = textureWidth * scale.x * SCREEN_SCALE,
          .height = textureHeight * scale.y * SCREEN_SCALE,
      },
      mOrigin,
      0.0f,
      WHITE
  );
}

HealthBar::HealthBar(const Texture2D* texture, int maxLives, Vector2 origin) :
    Renderable(texture, origin),
    mMaxLives(maxLives),
    mLives(maxLives) {}

void HealthBar::setState(int lives) {
  if (lives < 0) {
    mLives = 0;
  } else if (lives > mMaxLives) {
    mLives = mMaxLives;
  } else {
    mLives = lives;
  }
}

void HealthBar::tick(double /*deltaTime*/) {}

void HealthBar::render(
    Vector2 renderLocation, Vector2 scale, bool mirror
) const {
  if (!mTexture) return;
  const float frameWidth = static_cast<float>(mTexture->width);
  const float frameHeight = static_cast<float>(mTexture->height) /
                            static_cast<float>(mMaxLives + 1);
  const int row = mMaxLives - mLives;

  DrawTexturePro(
      *mTexture,
      Rectangle{
          .x = 0.0f,
          .y = static_cast<float>(row) * frameHeight,
          .width = mirror ? -frameWidth : frameWidth,
          .height = frameHeight
      },
      Rectangle{
          .x = renderLocation.x,
          .y = renderLocation.y,
          .width = frameWidth * scale.x,
          .height = frameHeight * scale.y
      },
      mOrigin,
      0.0f,
      WHITE
  );
}

FloatingSprite::FloatingSprite(
    const Texture2D* texture, float amplitude, float frequency, Vector2 origin
) :
    Renderable(texture, origin),
    mAmplitude(amplitude),
    mFrequency(frequency) {}

void FloatingSprite::tick(double deltaTime) {
  mElapsed += deltaTime;
}

void FloatingSprite::render(
    Vector2 renderLocation, Vector2 scale, bool mirror
) const {
  if (!mTexture) return;
  float textureWidth = static_cast<float>(mTexture->width);
  float textureHeight = static_cast<float>(mTexture->height);
  float yOffset =
      mAmplitude * std::sin(mFrequency * static_cast<float>(mElapsed)) - 2.0f;

  DrawTexturePro(
      *mTexture,
      Rectangle{
          .x = 0.0f,
          .y = 0.0f,
          .width = mirror ? -textureWidth : textureWidth,
          .height = textureHeight
      },
      Rectangle{
          .x = renderLocation.x,
          .y = renderLocation.y + yOffset,
          .width = textureWidth * scale.x,
          .height = textureHeight * scale.y,
      },
      mOrigin,
      0.0f,
      WHITE
  );
}

AnimatedSprite::AnimatedSprite(
    const Texture2D* texture,
    int totalFrames,
    double fps,
    bool loop,
    Vector2 origin
) :
    Renderable(texture, origin),
    mTotalFrames(totalFrames),
    mFrameDuration(fps > 0.0 ? 1.0 / fps : 0.0),
    mLoop(loop) {}

void AnimatedSprite::tick(double deltaTime) {
  if (mTotalFrames <= 1 || mFrameDuration <= 0.0) {
    return;
  }

  mElapsedTime += deltaTime;
  while (mElapsedTime >= mFrameDuration) {
    mElapsedTime -= mFrameDuration;
    if (mCurrentFrame + 1 < mTotalFrames) {
      mCurrentFrame++;
    } else if (mLoop) {
      mCurrentFrame = 0;
    } else {
      // not looping, stay on frame
      mElapsedTime = 0.0;
      break;
    }
  }
}

void AnimatedSprite::render(
    Vector2 renderLocation, Vector2 scale, bool mirror
) const {
  if (!mTexture) return;
  float frameWidth = static_cast<float>(mTexture->width) / mTotalFrames;
  float frameHeight = static_cast<float>(mTexture->height);

  DrawTexturePro(
      *mTexture,
      Rectangle{
          .x = mCurrentFrame * frameWidth,
          .y = 0.0f,
          .width = mirror ? -frameWidth : frameWidth,
          .height = frameHeight,
      },
      Rectangle{
          .x = renderLocation.x,
          .y = renderLocation.y,
          .width = frameWidth * scale.x,
          .height = frameHeight * scale.y,
      },
      mOrigin,
      0.0f,
      WHITE
  );
}

