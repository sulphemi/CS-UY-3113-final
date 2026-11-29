#pragma once

#include <array>
#include <cmath>
#include <unordered_map>
#include <utility>
#include <vector>

#include "entity.hpp"
#include "raylib.h"
#include "scene.hpp"
#include "tilemap.hpp"
#include "variables.hpp"

extern const int SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_SCALE;

struct StaticSprite : public Renderable {
  StaticSprite(
      const Texture2D* texture, Vector2 origin = {.x = 0.0f, .y = 0.0f}
  ) :
      Renderable(texture, origin) {}

  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f}
  ) const override {
    float textureWidth = static_cast<float>(mTexture->width);
    float textureHeight = static_cast<float>(mTexture->height);

    DrawTexturePro(
        *mTexture,
        Rectangle{
            .x = 0.0f, .y = 0.0f, .width = textureWidth, .height = textureHeight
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
};

struct HealthBar : public Renderable {
  int mMaxLives;
  int mLives;

  HealthBar(
      const Texture2D* texture,
      int maxLives = 3,
      Vector2 origin = {.x = 0.0f, .y = 0.0f}
  ) :
      Renderable(texture, origin),
      mMaxLives(maxLives),
      mLives(maxLives) {}

  void setState(int lives) {
    if (lives < 0) {
      mLives = 0;
    } else if (lives > mMaxLives) {
      mLives = mMaxLives;
    } else {
      mLives = lives;
    }
  }

  void tick(double /*deltaTime*/) override {}

  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f}
  ) const override {
    if (mTexture == nullptr) return;
    const float frameWidth = static_cast<float>(mTexture->width);
    const float frameHeight = static_cast<float>(mTexture->height) /
                              static_cast<float>(mMaxLives + 1);
    const int row = mMaxLives - mLives;

    DrawTexturePro(
        *mTexture,
        Rectangle{
            .x = 0.0f,
            .y = static_cast<float>(row) * frameHeight,
            .width = frameWidth,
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
  ) :
      Renderable(texture, origin),
      mAmplitude(amplitude),
      mFrequency(frequency) {}

  void tick(double deltaTime) override { mElapsed += deltaTime; }

  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f}
  ) const override {
    float textureWidth = static_cast<float>(mTexture->width);
    float textureHeight = static_cast<float>(mTexture->height);
    float yOffset =
        mAmplitude * std::sin(mFrequency * static_cast<float>(mElapsed)) - 2.0f;

    DrawTexturePro(
        *mTexture,
        Rectangle{
            .x = 0.0f, .y = 0.0f, .width = textureWidth, .height = textureHeight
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
  ) :
      Renderable(texture, origin),
      mTotalFrames(totalFrames),
      mFrameDuration(fps > 0.0 ? 1.0 / fps : 0.0),
      mLoop(loop) {}

  void tick(double deltaTime) override {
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

  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f}
  ) const override {
    float frameWidth = static_cast<float>(mTexture->width) / mTotalFrames;
    float frameHeight = static_cast<float>(mTexture->height);

    DrawTexturePro(
        *mTexture,
        Rectangle{
            .x = mCurrentFrame * frameWidth,
            .y = 0.0f,
            .width = frameWidth,
            .height = frameHeight,
        },
        Rectangle{
            .x = renderLocation.x,
            .y = renderLocation.y,
            .width = frameWidth * scale.x * SCREEN_SCALE,
            .height = frameHeight * scale.y * SCREEN_SCALE,
        },
        mOrigin,
        0.0f,
        WHITE
    );
  }
};

enum class CatState : unsigned char {
  IDLE_RIGHT,
  IDLE_LEFT,
  RUN_RIGHT,
  RUN_LEFT,
  JUMP_RIGHT,
  JUMP_LEFT,
  HURT_RIGHT,
  HURT_LEFT
};

struct CatAtlas : public Renderable {
  static constexpr int ATLAS_COLUMNS = 14;
  static constexpr int ATLAS_ROWS = 8;

  std::unordered_map<CatState, std::vector<unsigned int>> mAnimations;
  CatState mCurrentState = CatState::IDLE_RIGHT;
  int mCurrentFrame = 0;
  double mFrameDuration;
  double mElapsedTime = 0.0;

  std::vector<unsigned int> makeRange(unsigned int start, unsigned int count) {
    std::vector<unsigned int> ids;
    ids.reserve(count);
    for (unsigned int i = 0; i < count; i++) {
      ids.push_back(start + i);
    }
    return ids;
  }

  CatAtlas(const Texture2D* texture, double fps = 12.0) :
      Renderable(texture),
      mFrameDuration(fps > 0.0 ? 1.0 / fps : 0.0) {
    mAnimations[CatState::IDLE_RIGHT] = makeRange(0 * ATLAS_COLUMNS, 14);
    mAnimations[CatState::IDLE_LEFT] = makeRange(1 * ATLAS_COLUMNS, 14);
    mAnimations[CatState::RUN_RIGHT] = makeRange(2 * ATLAS_COLUMNS, 7);
    mAnimations[CatState::RUN_LEFT] = makeRange(3 * ATLAS_COLUMNS, 7);
    mAnimations[CatState::JUMP_RIGHT] = makeRange(4 * ATLAS_COLUMNS, 13);
    mAnimations[CatState::JUMP_LEFT] = makeRange(5 * ATLAS_COLUMNS, 13);
    mAnimations[CatState::HURT_RIGHT] = makeRange(6 * ATLAS_COLUMNS, 7);
    mAnimations[CatState::HURT_LEFT] = makeRange(7 * ATLAS_COLUMNS, 7);
  }

  void setState(CatState state) {
    if (mCurrentState != state) {
      mCurrentState = state;
      mCurrentFrame = 0;
      mElapsedTime = 0.0;
    }
  }

  void tick(double deltaTime) override {
    const std::vector<unsigned int>& frames = mAnimations.at(mCurrentState);
    if (frames.size() <= 1 || mFrameDuration <= 0.0) {
      return;
    }

    mElapsedTime += deltaTime;
    while (mElapsedTime >= mFrameDuration) {
      mElapsedTime -= mFrameDuration;
      mCurrentFrame = (mCurrentFrame + 1) % frames.size();
    }
  }

  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f}
  ) const override {
    if (mTexture == nullptr) return;
    const std::vector<unsigned int>& frames = mAnimations.at(mCurrentState);

    const unsigned int id = frames[mCurrentFrame % frames.size()];
    const int col = id % ATLAS_COLUMNS;
    const int row = id / ATLAS_COLUMNS;

    const float frameWidth =
        static_cast<float>(mTexture->width) / ATLAS_COLUMNS;
    const float frameHeight = static_cast<float>(mTexture->height) / ATLAS_ROWS;

    DrawTexturePro(
        *mTexture,
        Rectangle{
            .x = col * frameWidth,
            .y = row * frameHeight,
            .width = frameWidth,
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
};

inline std::pair<bool, Vector2> checkTileProbes(
    const TileMap& tileMap, Vector2 a, Vector2 b, Vector2 c
) {
  const std::array<Vector2, 3> probes = {{a, b, c}};
  for (Vector2 p : probes) {
    std::pair<bool, Vector2> hit = tileMap.isSolidTileAt(p);
    if (hit.first) return hit;
  }
  return std::pair<bool, Vector2>{false, {.x = 0.0f, .y = 0.0f}};
}

inline void resolveTileCollisionY(
    Vector2& position,
    Vector2& velocity,
    bool& isGrounded,
    const RectangleHitbox* hitbox,
    const TileMap& tileMap
) {
  const float halfW = hitbox ? hitbox->mDim.x / 2.0f : 0.0f;
  const float halfH = hitbox ? hitbox->mDim.y / 2.0f : 0.0f;
  const float probeHalfW = halfW > 1.0f ? halfW - 1.0f : halfW;
  const Vector2 offset =
      hitbox ? hitbox->mOffset : Vector2{.x = 0.0f, .y = 0.0f};
  const Vector2 center = {
      .x = position.x + offset.x, .y = position.y + offset.y
  };

  const Vector2 topCentreProbe = {.x = center.x, .y = center.y - halfH};
  const Vector2 topLeftProbe = {
      .x = center.x - probeHalfW, .y = center.y - halfH
  };
  const Vector2 topRightProbe = {
      .x = center.x + probeHalfW, .y = center.y - halfH
  };

  const Vector2 bottomCentreProbe = {.x = center.x, .y = center.y + halfH};
  const Vector2 bottomLeftProbe = {
      .x = center.x - probeHalfW, .y = center.y + halfH
  };
  const Vector2 bottomRightProbe = {
      .x = center.x + probeHalfW, .y = center.y + halfH
  };

  // collision above, jumping upward
  if (velocity.y < 0.0f) {
    std::pair<bool, Vector2> top =
        checkTileProbes(tileMap, topCentreProbe, topLeftProbe, topRightProbe);
    if (top.first && top.second.x < tileMap.mTileSize * 0.4f) {
      position.y += top.second.y * 1.01f;
      velocity.y = 0.0f;
    }
  }

  // collision below, falling downward
  if (velocity.y > 0.0f) {
    std::pair<bool, Vector2> bottom = checkTileProbes(
        tileMap, bottomCentreProbe, bottomLeftProbe, bottomRightProbe
    );
    if (bottom.first) {
      position.y -= bottom.second.y;
      velocity.y = 0.0f;
      isGrounded = true;
    }
  }
}

inline bool resolveTileCollisionX(
    Vector2& position,
    Vector2& velocity,
    const RectangleHitbox* hitbox,
    const TileMap& tileMap
) {
  const float halfW = hitbox ? hitbox->mDim.x / 2.0f : 0.0f;
  const float halfH = hitbox ? hitbox->mDim.y / 2.0f : 0.0f;
  const float probeHalfH = halfH > 1.0f ? halfH - 1.0f : halfH;
  const Vector2 offset =
      hitbox ? hitbox->mOffset : Vector2{.x = 0.0f, .y = 0.0f};
  const Vector2 center = {
      .x = position.x + offset.x, .y = position.y + offset.y
  };

  const Vector2 leftCentreProbe = {.x = center.x - halfW, .y = center.y};
  const Vector2 leftTopProbe = {
      .x = center.x - halfW, .y = center.y - probeHalfH
  };
  const Vector2 leftBottomProbe = {
      .x = center.x - halfW, .y = center.y + probeHalfH
  };

  const Vector2 rightCentreProbe = {.x = center.x + halfW, .y = center.y};
  const Vector2 rightTopProbe = {
      .x = center.x + halfW, .y = center.y - probeHalfH
  };
  const Vector2 rightBottomProbe = {
      .x = center.x + halfW, .y = center.y + probeHalfH
  };

  // collision on right, moving right
  if (velocity.x > 0.0f) {
    std::pair<bool, Vector2> right = checkTileProbes(
        tileMap, rightCentreProbe, rightTopProbe, rightBottomProbe
    );
    if (right.first) {
      position.x -= right.second.x * 1.01f;
      velocity.x = 0.0f;
      return true;
    }
  }

  // collision on left, moving left
  if (velocity.x < 0.0f) {
    std::pair<bool, Vector2> left = checkTileProbes(
        tileMap, leftCentreProbe, leftTopProbe, leftBottomProbe
    );
    if (left.first) {
      position.x += left.second.x * 1.01f;
      velocity.x = 0.0f;
      return true;
    }
  }

  return false;
}

struct Player : public Entity {
  CatAtlas* mCatAtlas = nullptr;
  Vector2 mVelocity = {.x = 0.0f, .y = 0.0f};
  bool mIsGrounded = false;
  bool mFacingRight = true;

  float mMoveSpeed = 95.0f;
  float mJumpSpeed = -215.0f;
  float mGravity = 540.0f;

  Player() :
      Entity(
          {.x = 0.0f, .y = 0.0f},
          nullptr,
          std::make_unique<RectangleHitbox>(
              Vector2{.x = 15.0f, .y = 14.0f},
              Vector2{.x = 0.0f, .y = -2.0f},
              PLAYER
          )
      ) {}

  // TODO: use parallel pointer
  const RectangleHitbox* getHitbox() const {
    return static_cast<const RectangleHitbox*>(mHitbox.get());
  }

  void processInput() {
    float moveDir = 0.0f;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) {
      moveDir -= 1.0f;
      mFacingRight = false;
    }
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) {
      moveDir += 1.0f;
      mFacingRight = true;
    }
    mVelocity.x = moveDir * mMoveSpeed;

    if ((IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP) ||
         IsKeyPressed(KEY_SPACE)) &&
        mIsGrounded) {
      mVelocity.y = mJumpSpeed;
      mIsGrounded = false;
    }
  }

  void checkCollisionY(const TileMap& tileMap) {
    resolveTileCollisionY(
        mPosition, mVelocity, mIsGrounded, getHitbox(), tileMap
    );
  }

  void checkCollisionX(const TileMap& tileMap) {
    resolveTileCollisionX(mPosition, mVelocity, getHitbox(), tileMap);
  }

  void update(float deltaTime, const TileMap& tileMap) {
    mIsGrounded = false;
    mVelocity.y += mGravity * deltaTime;

    mPosition.y += mVelocity.y * deltaTime;
    checkCollisionY(tileMap);

    mPosition.x += mVelocity.x * deltaTime;
    checkCollisionX(tileMap);
  }

  void updateAnimationState() const {
    if (mCatAtlas == nullptr) return;
    if (!mIsGrounded) {
      mCatAtlas->setState(
          mFacingRight ? CatState::JUMP_RIGHT : CatState::JUMP_LEFT
      );
    } else if (mVelocity.x != 0.0f) {
      mCatAtlas->setState(
          mFacingRight ? CatState::RUN_RIGHT : CatState::RUN_LEFT
      );
    } else {
      mCatAtlas->setState(
          mFacingRight ? CatState::IDLE_RIGHT : CatState::IDLE_LEFT
      );
    }
  }
};

extern Texture2D gNumbersTexture;
extern Texture2D gParticleTexture;

enum class AIType : unsigned char { WANDERER, FOLLOWER };
enum class AIState : unsigned char { IDLE, WALKING, PAUSING, FOLLOWING };

struct Particle : public Renderable {
  Vector2 mPosition;
  Vector2 mVelocity;
  float mSize;
  float mInitialSize;
  float mShrinkRate;
  int mTotalFrames;
  int mFrame;
  Color mColor;
  Color mStartColor;
  Color mEndColor;

  Particle(
      const Texture2D* texture,
      Vector2 position,
      Vector2 velocity,
      float size,
      float shrinkRate,
      int totalFrames = 1,
      int frame = 0,
      Color color = BLACK,
      Color endColor = BLACK,
      bool lerpToEnd = false,
      Vector2 origin = {.x = 0.0f, .y = 0.0f}
  ) :
      Renderable(texture, origin),
      mPosition(position),
      mVelocity(velocity),
      mSize(size),
      mInitialSize(size),
      mShrinkRate(shrinkRate),
      mTotalFrames(totalFrames),
      mFrame(frame),
      mColor(lerpToEnd ? lerpColor(color, endColor, 0.2f) : color),
      mStartColor(color),
      mEndColor(lerpToEnd ? endColor : color) {}

  void tick(double deltaTime) override {
    const float dt = static_cast<float>(deltaTime);
    mPosition.x += mVelocity.x * dt;
    mPosition.y += mVelocity.y * dt;
    mSize -= mShrinkRate * dt;
    const float progress =
        mInitialSize > 0.0f ? clamp(1.0f - (mSize / mInitialSize), 0.0f, 1.0f)
                            : 1.0f;
    const float t = 0.2f + 0.8f * progress;
    mColor = lerpColor(mStartColor, mEndColor, t);
  }

  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f}
  ) const override {
    const float width = mSize * scale.x;
    const float height = mSize * scale.y;
    if (mTexture) {
      const float texW = static_cast<float>(mTexture->width) /
                         static_cast<float>(mTotalFrames);
      const float texH = static_cast<float>(mTexture->height);
      DrawTexturePro(
          *mTexture,
          Rectangle{
              .x = static_cast<float>(mFrame) * texW,
              .y = 0.0f,
              .width = texW,
              .height = texH,
          },
          Rectangle{
              .x = renderLocation.x - (texW * width) / 2.0f,
              .y = renderLocation.y - (texH * height) / 2.0f,
              .width = texW * width,
              .height = texH * height,
          },
          mOrigin,
          0.0f,
          mColor
      );
    } else {
      DrawRectangle(
          static_cast<int>(renderLocation.x - width / 2.0f),
          static_cast<int>(renderLocation.y - height / 2.0f),
          static_cast<int>(width),
          static_cast<int>(height),
          mColor
      );
    }
  }
};

struct NumberSprite : public Renderable {
  static constexpr int TOTAL_DIGITS = 10;
  static constexpr float INITIAL_PARTICLE_SIZE = 2.0f;

  const Texture2D* mParticleTexture;
  int mCurrentDigit = 0;
  double mFrameDuration;
  double mElapsedTime = 0.0;
  double mParticleTimer = 0.0;
  double mEmitCooldown = 0.04;
  AIState mAIState = AIState::IDLE;
  Vector2 mEmitterPosition = {.x = 0.0f, .y = 0.0f};
  bool mHasEmitterPosition = false;
  std::vector<Particle> mParticles;

  NumberSprite(
      const Texture2D* texture,
      const Texture2D* particleTexture = nullptr,
      double fps = 12.0,
      AIState aiState = AIState::IDLE,
      Vector2 origin = {.x = 0.0f, .y = 0.0f}
  ) :
      Renderable(texture, origin),
      mParticleTexture(particleTexture),
      mCurrentDigit(randi(0, TOTAL_DIGITS - 1)),
      mFrameDuration(fps > 0.0 ? 1.0 / fps : 0.0),
      mAIState(aiState) {}

  void setState(AIState state) { mAIState = state; }

  void setEmitterPosition(Vector2 position) {
    mEmitterPosition = position;
    mHasEmitterPosition = true;
  }

  Color getStateColor() const {
    switch (mAIState) {
      case AIState::IDLE:
        return BLUE;
      case AIState::WALKING:
        return ORANGE;
      case AIState::PAUSING:
        return GOLD;
      case AIState::FOLLOWING:
        return RED;
    }
    return WHITE;
  }

  void emitParticle() {
    if (!mHasEmitterPosition) return;
    mParticles.push_back(Particle(
        mParticleTexture,
        mEmitterPosition,
        {.x = randf(-25.0f, 25.0f), .y = randf(-30.0f, 10.0f)},
        INITIAL_PARTICLE_SIZE,
        randf(2.0f, 3.5f),
        1,
        0,
        getStateColor(),
        BLACK,
        true
    ));
  }

  void tick(double deltaTime) override {
    if (mFrameDuration > 0.0) {
      mElapsedTime += deltaTime;
      while (mElapsedTime >= mFrameDuration) {
        mElapsedTime -= mFrameDuration;
        mCurrentDigit = randi(0, TOTAL_DIGITS - 1);
      }
    }

    for (std::size_t i = 0; i < mParticles.size();) {
      mParticles[i].tick(deltaTime);
      if (mParticles[i].mSize <= 0.0f) {
        mParticles[i] = mParticles.back();
        mParticles.pop_back();
      } else {
        i++;
      }
    }

    mParticleTimer += deltaTime;
    while (mParticleTimer >= mEmitCooldown) {
      mParticleTimer -= mEmitCooldown;
      emitParticle();
    }
  }

  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f}
  ) const override {
    for (const Particle& particle : mParticles) {
      particle.render(particle.mPosition, scale);
    }

    if (!mTexture) return;
    const float frameWidth = static_cast<float>(mTexture->width) / TOTAL_DIGITS;
    const float frameHeight = static_cast<float>(mTexture->height);
    const float destWidth = frameWidth * scale.x;
    const float destHeight = frameHeight * scale.y;

    DrawTexturePro(
        *mTexture,
        Rectangle{
            .x = static_cast<float>(mCurrentDigit) * frameWidth,
            .y = 0.0f,
            .width = frameWidth,
            .height = frameHeight,
        },
        Rectangle{
            .x = renderLocation.x - destWidth / 2.0f,
            .y = renderLocation.y - destHeight / 2.0f,
            .width = destWidth,
            .height = destHeight,
        },
        mOrigin,
        0.0f,
        getStateColor()
    );
  }
};

struct Enemy : public Entity {
  Vector2 mSpawnTile;
  Vector2 mVelocity = {.x = 0.0f, .y = 0.0f};
  bool mIsGrounded = false;
  bool mFacingRight = false;
  float mMoveSpeed = 45.0f;
  float mGravity = 540.0f;
  AIType mAIType;
  AIState mAIState;
  Color mColor = RED;
  NumberSprite* mNumberSprite = nullptr;

  Enemy(
      Vector2 spawnTile,
      AIType aiType = AIType::WANDERER,
      AIState aiState = AIState::IDLE,
      Vector2 size = {.x = 16.0f, .y = 16.0f}
  ) :
      Entity(
          {.x = 0.0f, .y = 0.0f},
          nullptr,
          std::make_unique<RectangleHitbox>(
              size, Vector2{.x = 0.0f, .y = 0.0f}, BAD
          )
      ),
      mSpawnTile(spawnTile),
      mAIType(aiType),
      mAIState(aiState) {
    if (gNumbersTexture.id != 0) {
      std::unique_ptr<NumberSprite> numberSprite =
          std::make_unique<NumberSprite>(
              &gNumbersTexture, &gParticleTexture, 12.0, mAIState
          );
      mNumberSprite = numberSprite.get();
      mSprite = std::move(numberSprite);
    }
  }

  const RectangleHitbox* getHitbox() const {
    return static_cast<const RectangleHitbox*>(mHitbox.get());
  }

  virtual void initialise(const TileMap& tileMap) {
    mPosition = {
        .x = tileMap.mLeftBoundary + (mSpawnTile.x + 0.5f) * tileMap.mTileSize,
        .y = tileMap.mTopBoundary + (mSpawnTile.y + 0.5f) * tileMap.mTileSize,
    };
    mVelocity = {.x = 0.0f, .y = 0.0f};
    mIsGrounded = false;
    if (!mSprite && gNumbersTexture.id != 0) {
      std::unique_ptr<NumberSprite> numberSprite =
          std::make_unique<NumberSprite>(
              &gNumbersTexture, &gParticleTexture, 12.0, mAIState
          );
      mNumberSprite = numberSprite.get();
      mSprite = std::move(numberSprite);
    }
    if (mNumberSprite) {
      mNumberSprite->mParticles.clear();
      mNumberSprite->setState(mAIState);
      mNumberSprite->setEmitterPosition(mPosition);
    }
  }

  virtual void
  aiActivate(const Entity& /*target*/, const TileMap& /*tileMap*/) {}

  virtual bool isExpired(const TileMap& /*tileMap*/) const { return false; }

  virtual bool isDynamic() const { return false; }

  void syncSprite(double deltaTime) {
    if (mNumberSprite) {
      mNumberSprite->setState(mAIState);
      mNumberSprite->setEmitterPosition(mPosition);
    }
    if (mSprite) {
      mSprite->tick(deltaTime);
    }
  }

  virtual void update(
      float deltaTime, const TileMap& tileMap, const Entity& target
  ) {
    aiActivate(target, tileMap);

    mIsGrounded = false;
    mVelocity.y += mGravity * deltaTime;

    mPosition.y += mVelocity.y * deltaTime;
    resolveTileCollisionY(
        mPosition, mVelocity, mIsGrounded, getHitbox(), tileMap
    );

    mPosition.x += mVelocity.x * deltaTime;
    if (resolveTileCollisionX(mPosition, mVelocity, getHitbox(), tileMap)) {
      mFacingRight = !mFacingRight;
    }

    syncSprite(deltaTime);
  }

  void render(double deltaTime) override {
    if (mSprite) {
      Entity::render(deltaTime);
      return;
    }
    const RectangleHitbox* hitbox = getHitbox();
    const float width = hitbox ? hitbox->mDim.x : 16.0f;
    const float height = hitbox ? hitbox->mDim.y : 16.0f;
    DrawRectangle(
        static_cast<int>(mPosition.x - width / 2.0f),
        static_cast<int>(mPosition.y - height / 2.0f),
        static_cast<int>(width),
        static_cast<int>(height),
        mColor
    );
  }
};

struct WandererEnemy : public Enemy {
  bool mStartFacingRight;

  WandererEnemy(
      Vector2 spawnTile,
      bool startFacingRight = false,
      Vector2 size = {.x = 8.0f, .y = 8.0f}
  ) :
      Enemy(spawnTile, AIType::WANDERER, AIState::WALKING, size),
      mStartFacingRight(startFacingRight) {
    mFacingRight = startFacingRight;
  }

  void initialise(const TileMap& tileMap) override {
    Enemy::initialise(tileMap);
    mFacingRight = mStartFacingRight;
    mAIState = AIState::WALKING;
  }

  void aiActivate(const Entity& /*target*/, const TileMap& tileMap) override {
    if (mAIState != AIState::WALKING) {
      mVelocity.x = 0.0f;
      return;
    }

    mVelocity.x = mFacingRight ? mMoveSpeed : -mMoveSpeed;
  }
};

struct FlyingEnemy : public Enemy {
  static constexpr float NOTICE_DISTANCE = 80.0f;
  static constexpr float PAUSE_DURATION = 0.5f;

  float mPauseTimer = 0.0f;

  FlyingEnemy(Vector2 spawnTile, Vector2 size = {.x = 8.0f, .y = 8.0f}) :
      Enemy(spawnTile, AIType::FOLLOWER, AIState::IDLE, size) {
    mGravity = 0.0f;
    mMoveSpeed = 110.0f;
  }

  void initialise(const TileMap& tileMap) override {
    Enemy::initialise(tileMap);
    mAIState = AIState::IDLE;
    mPauseTimer = 0.0f;
    mVelocity = {.x = 0.0f, .y = 0.0f};
    if (mNumberSprite) {
      mNumberSprite->setState(mAIState);
    }
  }

  void update(
      float deltaTime, const TileMap& /*tileMap*/, const Entity& target
  ) override {
    switch (mAIState) {
      case AIState::IDLE: {
        const float dx = target.mPosition.x - mPosition.x;
        const float dy = target.mPosition.y - mPosition.y;
        if (dx * dx + dy * dy < NOTICE_DISTANCE * NOTICE_DISTANCE) {
          mAIState = AIState::PAUSING;
          mPauseTimer = 0.0f;
          mVelocity = {.x = 0.0f, .y = 0.0f};
        }
        break;
      }
      case AIState::PAUSING: {
        mPauseTimer += deltaTime;
        if (mPauseTimer >= PAUSE_DURATION) {
          const float dx = target.mPosition.x - mPosition.x;
          const float dy = target.mPosition.y - mPosition.y;
          const float dist = std::hypot(dx, dy);
          if (dist > 0.0f) {
            mVelocity = {
                .x = (dx / dist) * mMoveSpeed,
                .y = (dy / dist) * mMoveSpeed,
            };
          } else {
            mVelocity = {.x = 0.0f, .y = 0.0f};
          }
          mAIState = AIState::FOLLOWING;
        }
        break;
      }
      case AIState::FOLLOWING: {
        mPosition.x += mVelocity.x * deltaTime;
        mPosition.y += mVelocity.y * deltaTime;
        break;
      }
      default:
        break;
    }

    syncSprite(deltaTime);
  }
};

struct ProjectileEnemy : public Enemy {
  ProjectileEnemy(
      Vector2 worldPosition,
      Vector2 direction,
      float speed = 130.0f,
      Vector2 size = {.x = 8.0f, .y = 8.0f}
  ) :
      Enemy(
          {.x = 0.0f, .y = 0.0f}, AIType::WANDERER, AIState::FOLLOWING, size
      ) {
    mPosition = worldPosition;
    mGravity = 0.0f;
    mMoveSpeed = speed;
    const float len = std::hypot(direction.x, direction.y);
    if (len > 0.0f) {
      mVelocity = {
          .x = (direction.x / len) * speed,
          .y = (direction.y / len) * speed,
      };
    }
    syncSprite(0.0);
  }

  void initialise(const TileMap& /*tileMap*/) override {}

  bool isDynamic() const override { return true; }

  bool isExpired(const TileMap& tileMap) const override {
    return mPosition.x < tileMap.mLeftBoundary - 200.0f ||
           mPosition.x > tileMap.mRightBoundary + 200.0f;
  }

  void update(
      float deltaTime, const TileMap& /*tileMap*/, const Entity& /*target*/
  ) override {
    mPosition.x += mVelocity.x * deltaTime;
    mPosition.y += mVelocity.y * deltaTime;
    syncSprite(deltaTime);
  }
};

struct GameMenu {};

extern std::unique_ptr<TileSet> gTileSet;
extern std::unique_ptr<CatAtlas> gCatAtlas;

extern Scene* gCurrentScene;
extern Texture2D gFolderTexture;
extern Texture2D gFileTexture;
extern Texture2D gHealthBarTexture;
extern GameState gGameState;
extern Sound gErrorSound;
extern Sound gFolderSound;
extern Sound gPaperSound;
void triggerLose();

struct Goal : public Entity {
  Scene* mNextScene;

  Goal(
      Vector2 position,
      Scene* nextScene,
      std::unique_ptr<Renderable> sprite,
      std::unique_ptr<Hitbox> hitbox = nullptr,
      Vector2 scale = {.x = 1.0f, .y = 1.0f}
  ) :
      Entity(position, std::move(sprite), std::move(hitbox), scale),
      mNextScene(nextScene) {}

  void trigger() const {
    PlaySound(gFolderSound);
    if (mNextScene != nullptr) {
      gCurrentScene = mNextScene;
      gCurrentScene->initialise();
    }
  }
};

struct GameLevel : Scene {
  TileMap mTileMap;
  Player mPlayer;
  Vector2 mSpawnTile;
  Vector2 mGoalTile;
  Scene* mNextScene;
  const Texture2D* mGoalTexture;
  std::unique_ptr<Goal> mGoal;
  std::vector<std::unique_ptr<Enemy>> mEnemies;

  GameLevel(
      std::vector<unsigned int> tiles,
      int width,
      int height,
      float tileSize,
      Vector2 spawnTile,
      Vector2 goalTile,
      Scene* nextScene = nullptr,
      const Texture2D* goalTexture = &gFolderTexture
  ) :
      mTileMap(width, height, std::move(tiles), gTileSet.get(), tileSize),
      mSpawnTile(spawnTile),
      mGoalTile(goalTile),
      mNextScene(nextScene),
      mGoalTexture(goalTexture) {
    mPlayer.mCatAtlas = gCatAtlas.get();
  }

  void setEnemies(std::vector<std::unique_ptr<Enemy>> enemies) {
    mEnemies = std::move(enemies);
    for (std::unique_ptr<Enemy>& enemy : mEnemies) {
      if (enemy) {
        enemy->initialise(mTileMap);
      }
    }
  }

  virtual bool respawnOrLose() {
    gGameState.lives--;
    PlaySound(gErrorSound);
    if (gGameState.lives <= 0) {
      triggerLose();
      return true;
    }
    mPlayer.mPosition = {
        .x = mTileMap.mLeftBoundary + mSpawnTile.x * mTileMap.mTileSize,
        .y = mTileMap.mTopBoundary + mSpawnTile.y * mTileMap.mTileSize,
    };
    mPlayer.mVelocity = {.x = 0.0f, .y = 0.0f};
    mPlayer.mIsGrounded = false;
    return false;
  }

  void initialise() override {
    mTileMap.mTileSet = gTileSet.get();
    mPlayer.mCatAtlas = gCatAtlas.get();
    mPlayer.mPosition = {
        .x = mTileMap.mLeftBoundary + mSpawnTile.x * mTileMap.mTileSize,
        .y = mTileMap.mTopBoundary + mSpawnTile.y * mTileMap.mTileSize,
    };
    mPlayer.mVelocity = {.x = 0.0f, .y = 0.0f};
    mPlayer.mIsGrounded = false;
    mGoal = std::make_unique<Goal>(
        Vector2{
            .x = mTileMap.mLeftBoundary + mGoalTile.x * mTileMap.mTileSize,
            .y = mTileMap.mTopBoundary + mGoalTile.y * mTileMap.mTileSize,
        },
        mNextScene,
        std::make_unique<FloatingSprite>(mGoalTexture),
        std::make_unique<RectangleHitbox>(
            Vector2{.x = 16.0f, .y = 16.0f}, Vector2{.x = 8.0f, .y = 8.0f}, GOAL
        )
    );
    for (std::unique_ptr<Enemy>& enemy : mEnemies) {
      if (enemy) {
        enemy->initialise(mTileMap);
      }
    }
  }

  void processInput(float /*deltaTime*/) override { mPlayer.processInput(); }

  void update(float deltaTime) override {
    mPlayer.update(deltaTime, mTileMap);
    if (mPlayer.mPosition.y >
        mTileMap.mBottomBoundary + 5.0f * mTileMap.mTileSize) {
      if (respawnOrLose()) return;
    }
    size_t i = 0;
    while (i < mEnemies.size()) {
      if (!mEnemies[i]) {
        mEnemies[i] = std::move(mEnemies.back());
        mEnemies.pop_back();
        continue;
      }
      mEnemies[i]->update(deltaTime, mTileMap, mPlayer);
      if (mEnemies[i]->isCollidingWith(mPlayer)) {
        if (respawnOrLose()) return;
        break;
      }
      if (mEnemies[i]->isExpired(mTileMap)) {
        mEnemies[i] = std::move(mEnemies.back());
        mEnemies.pop_back();
      } else {
        i++;
      }
    }
    mPlayer.updateAnimationState();
    if (mPlayer.mCatAtlas != nullptr) {
      mPlayer.mCatAtlas->tick(deltaTime);
    }
    if (mGoal != nullptr) {
      mGoal->tick(deltaTime);
      if (mGoal->isCollidingWith(mPlayer)) {
        mGoal->trigger();
      }
    }
  }

  void render() override {
    ClearBackground(CREAM_WHITE);
    mTileMap.render();
    if (mGoal) {
      mGoal->render(0.0);
    }
    for (const std::unique_ptr<Enemy>& enemy : mEnemies) {
      if (enemy) {
        enemy->render(0.0);
#ifdef DEBUG
        if (enemy->mHitbox) {
          enemy->mHitbox->render(enemy->mPosition);
        }
#endif
      }
    }
    const RectangleHitbox* hitbox = mPlayer.getHitbox();
    if (mPlayer.mCatAtlas) {
      const float halfH = hitbox != nullptr ? hitbox->mDim.y / 2.0f : 7.0f;
      mPlayer.mCatAtlas->render(
          {.x = mPlayer.mPosition.x - 16.0f,
           .y = mPlayer.mPosition.y + halfH - 32.0f},
          {.x = 1.0f, .y = 1.0f}
      );
    }
#ifdef DEBUG
    if (mPlayer.mHitbox != nullptr) {
      mPlayer.mHitbox->render(mPlayer.mPosition);
    }
#endif
  }

  void renderUI() override {
    HealthBar bar(&gHealthBarTexture);
    bar.setState(gGameState.lives);
    bar.render({.x = 16.0f, .y = 16.0f}, {.x = 4.0f, .y = 4.0f});
  }

  void shutdown() override {}

  const Vector2* getCameraTarget() const override { return &mPlayer.mPosition; }
};

struct BossLevel : public GameLevel {
  using GameLevel::GameLevel;

  std::vector<Particle> mSpawnParticles;
  float mProjectileSpawnInterval = 0.0f;
  float mProjectileTimer = 0.0f;
  float mSpawnParticleTimer = 0.0f;

  void clearDynamicEnemies() {
    size_t i = 0;
    while (i < mEnemies.size()) {
      if (!mEnemies[i] || mEnemies[i]->isDynamic()) {
        mEnemies[i] = std::move(mEnemies.back());
        mEnemies.pop_back();
      } else {
        i++;
      }
    }
  }

  void spawnProjectileWave() {
    const int count = randi(3, 5);
    for (int i = 0; i < count; i++) {
      const Vector2 spawnPos = {
          .x = mPlayer.mPosition.x + 180.0f + randf(0.0f, 40.0f),
          .y = mPlayer.mPosition.y + randf(-8.0f, 8.0f),
      };
      mEnemies.push_back(
          std::make_unique<ProjectileEnemy>(
              spawnPos, Vector2{.x = -1.0f, .y = 0.0f}
          )
      );
    }
  }

  // still need?
  bool respawnOrLose() override {
    if (GameLevel::respawnOrLose()) return true;
    clearDynamicEnemies();
    return false;
  }

  void initialise() override {
    GameLevel::initialise();
    clearDynamicEnemies();
    mSpawnParticles.clear();
    mProjectileTimer = 0.0f;
    mSpawnParticleTimer = 0.0f;
  }

  void update(float deltaTime) override {
    if (mProjectileSpawnInterval > 0.0f) {
      mProjectileTimer += deltaTime;
      while (mProjectileTimer >= mProjectileSpawnInterval) {
        mProjectileTimer -= mProjectileSpawnInterval;
        spawnProjectileWave();
      }

      size_t i = 0;
      while (i < mSpawnParticles.size()) {
        mSpawnParticles[i].tick(deltaTime);
        if (mSpawnParticles[i].mSize <= 0.0f) {
          mSpawnParticles[i] = mSpawnParticles.back();
          mSpawnParticles.pop_back();
        } else {
          i++;
        }
      }

      mSpawnParticleTimer += deltaTime;
      while (mSpawnParticleTimer >= 0.02f) {
        mSpawnParticleTimer -= 0.02f;
        const Vector2 pos = {
            .x = mPlayer.mPosition.x + 158.0f,
            .y = mPlayer.mPosition.y + randf(-8.0f, 8.0f),
        };
        const Vector2 vel = {
            .x = randf(-45.0f, -10.0f),
            .y = randf(-20.0f, 20.0f),
        };
        if (randi(0, 4) == 0) {
          mSpawnParticles.emplace_back(
              &gNumbersTexture,
              pos,
              vel,
              1.0f,
              randf(1.0f, 1.8f),
              NumberSprite::TOTAL_DIGITS,
              randi(0, NumberSprite::TOTAL_DIGITS - 1),
              GREEN,
              BLACK,
              true
          );
        } else {
          // mSpawnParticles.emplace_back(
          //     &gParticleTexture,
          //     pos,
          //     vel,
          //     NumberSprite::INITIAL_PARTICLE_SIZE,
          //     randf(2.0f, 3.5f)
          // );
        }
      }
    }
    GameLevel::update(deltaTime);
  }

  void render() override {
    GameLevel::render();
    for (const Particle& particle : mSpawnParticles) {
      particle.render(particle.mPosition, {.x = 1.0f, .y = 1.0f});
    }
  }
};

extern AppStatus gAppStatus;
extern Texture2D gMenuTexture;
extern Texture2D gSelectPlayTexture;
extern Texture2D gSelectExitTexture;
void startGame();
void reset();
void resetMenuCamera();

struct MainMenu : public Scene {
  enum class Option { PLAY, EXIT };

  Option mSelectedOption = Option::PLAY;

  MainMenu() = default;
  ~MainMenu() override = default;

  void initialise() override { mSelectedOption = Option::PLAY; }

  void processInput(float /*deltaTime*/) override {
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
      mSelectedOption = Option::PLAY;
    } else if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
      mSelectedOption = Option::EXIT;
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
      PlaySound(gPaperSound);
      if (mSelectedOption == Option::PLAY) {
        startGame();
      } else if (mSelectedOption == Option::EXIT) {
        gAppStatus = TERMINATED;
      }
    }
  }

  void update(float /*deltaTime*/) override {}

  void render() override {
    ClearBackground(mBackgroundColor);

    const float x = mOrigin.x;
    const float y = mOrigin.y;

    DrawTexturePro(
        gMenuTexture,
        {0.0f, 0.0f, static_cast<float>(gMenuTexture.width), static_cast<float>(gMenuTexture.height)},
        {x, y, static_cast<float>(gMenuTexture.width), static_cast<float>(gMenuTexture.height)},
        {0.0f, 0.0f},
        0.0f,
        WHITE
    );

    const Texture2D& selector = (mSelectedOption == Option::PLAY)
                                    ? gSelectPlayTexture
                                    : gSelectExitTexture;
    DrawTexturePro(
        selector,
        {0.0f, 0.0f, static_cast<float>(selector.width), static_cast<float>(selector.height)},
        {x, y, static_cast<float>(selector.width), static_cast<float>(selector.height)},
        {0.0f, 0.0f},
        0.0f,
        WHITE
    );
  }

  void renderUI() override {
    HealthBar bar(&gHealthBarTexture);
    bar.setState(gGameState.lives);
    // bar.render({.x = 16.0f, .y = 16.0f}, {.x = 4.0f, .y = 4.0f});
  }

  void shutdown() override {}
};

struct EndScreen : public Scene {
  const Texture2D* mTexture;
  const Sound* mSound;

  EndScreen(const Texture2D* texture, const Sound* sound = nullptr) :
      mTexture(texture),
      mSound(sound) {}
  ~EndScreen() override = default;

  void initialise() override {
    resetMenuCamera();
    if (mSound) {
      PlaySound(*mSound);
    }
  }

  void processInput(float /*deltaTime*/) override {
    if (IsKeyPressed(KEY_ENTER)) {
      PlaySound(gPaperSound);
      reset();
    }
  }

  void update(float /*deltaTime*/) override {}

  void render() override {
    ClearBackground(mBackgroundColor);
    if (mTexture != nullptr) {
      const float width = static_cast<float>(mTexture->width);
      const float height = static_cast<float>(mTexture->height);
      DrawTexturePro(
          *mTexture,
          {0.0f, 0.0f, width, height},
          {mOrigin.x, mOrigin.y, width, height},
          {0.0f, 0.0f},
          0.0f,
          WHITE
      );
    }
  }

  void renderUI() override {
    HealthBar bar(&gHealthBarTexture);
    bar.setState(gGameState.lives);
    bar.render({.x = 16.0f, .y = 16.0f}, {.x = 4.0f, .y = 4.0f});
  }

  void shutdown() override {}
};