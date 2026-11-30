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
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      bool mirror = false
  ) const override {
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
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      bool mirror = false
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
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      bool mirror = false
  ) const override {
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
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      bool mirror = false
  ) const override {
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
};

enum PlayerState : unsigned char { IDLE, RUN, JUMP, HURT, COUNT };

struct PlayerAtlas : public Renderable {
  static constexpr int IDLE_FRAMES = 10;
  static constexpr int RUN_FRAMES = 8;

  std::array<std::unique_ptr<AnimatedSprite>, PlayerState::COUNT> mSprites;
  PlayerState mCurrentState = PlayerState::IDLE;
  bool mFacingRight = true;

  PlayerAtlas(
      const Texture2D* idleTexture,
      const Texture2D* runTexture,
      double fps = 12.0
  ) :
      Renderable(idleTexture) {
    mSprites[PlayerState::IDLE] =
        std::make_unique<AnimatedSprite>(idleTexture, IDLE_FRAMES, fps);
    mSprites[PlayerState::RUN] =
        std::make_unique<AnimatedSprite>(runTexture, RUN_FRAMES, fps);
  }

  void setState(PlayerState state, bool facingRight = true) {
    mFacingRight = facingRight;
    if (mCurrentState != state) {
      mCurrentState = state;
      AnimatedSprite* sprite = mSprites[state].get();
      if (sprite != nullptr) {
        sprite->mCurrentFrame = 0;
        sprite->mElapsedTime = 0.0;
      }
    }
  }

  void tick(double deltaTime) override {
    AnimatedSprite* sprite = mSprites[mCurrentState].get();
    if (sprite != nullptr) {
      sprite->tick(deltaTime);
    }
  }

  void render(
      Vector2 renderLocation = {.x = 0.0f, .y = 0.0f},
      Vector2 scale = {.x = 1.0f, .y = 1.0f},
      bool mirror = false
  ) const override {
    const AnimatedSprite* sprite = mSprites[mCurrentState].get();
    if (sprite == nullptr) return;
    sprite->render(renderLocation, scale, mirror || !mFacingRight);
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
  PlayerAtlas* mPlayerAtlas = nullptr;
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
              Vector2{.x = 10.0f, .y = 22.0f},
              Vector2{.x = 7.0f, .y = 8.0f},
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
    if (mPlayerAtlas == nullptr) return;
    if (!mIsGrounded) {
      mPlayerAtlas->setState(PlayerState::JUMP, mFacingRight);
    } else if (mVelocity.x != 0.0f) {
      mPlayerAtlas->setState(PlayerState::RUN, mFacingRight);
    } else {
      mPlayerAtlas->setState(PlayerState::IDLE, mFacingRight);
    }
  }
};

extern std::unique_ptr<TileSet> gTileSet;
extern std::unique_ptr<PlayerAtlas> gCatAtlas;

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
    mPlayer.mPlayerAtlas = gCatAtlas.get();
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
    mPlayer.mPlayerAtlas = gCatAtlas.get();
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
  }

  void processInput(float /*deltaTime*/) override { mPlayer.processInput(); }

  void update(float deltaTime) override {
    mPlayer.update(deltaTime, mTileMap);
    if (mPlayer.mPosition.y >
        mTileMap.mBottomBoundary + 5.0f * mTileMap.mTileSize) {
      if (respawnOrLose()) return;
    }
    mPlayer.updateAnimationState();
    if (mPlayer.mPlayerAtlas != nullptr) {
      mPlayer.mPlayerAtlas->tick(deltaTime);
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
    const RectangleHitbox* hitbox = mPlayer.getHitbox();
    if (mPlayer.mPlayerAtlas) {
      const float halfH = hitbox != nullptr ? hitbox->mDim.y / 2.0f : 7.0f;
      mPlayer.mPlayerAtlas->render(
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

  float mProjectileSpawnInterval = 0.0f;
};

extern AppStatus gAppStatus;
extern Texture2D gMenuTexture;
extern Texture2D gSelectPlayTexture;
extern Texture2D gSelectExitTexture;
void startGame();
void reset();
void resetMenuCamera();

struct MainMenu : public Scene {
  enum class Option : unsigned char { PLAY, EXIT };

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
        {.x = 0.0f,
         .y = 0.0f,
         .width = static_cast<float>(gMenuTexture.width),
         .height = static_cast<float>(gMenuTexture.height)},
        {.x = x,
         .y = y,
         .width = static_cast<float>(gMenuTexture.width),
         .height = static_cast<float>(gMenuTexture.height)},
        {.x = 0.0f, .y = 0.0f},
        0.0f,
        WHITE
    );

    const Texture2D& selector = (mSelectedOption == Option::PLAY)
                                    ? gSelectPlayTexture
                                    : gSelectExitTexture;
    DrawTexturePro(
        selector,
        {.x = 0.0f,
         .y = 0.0f,
         .width = static_cast<float>(selector.width),
         .height = static_cast<float>(selector.height)},
        {.x = x,
         .y = y,
         .width = static_cast<float>(selector.width),
         .height = static_cast<float>(selector.height)},
        {.x = 0.0f, .y = 0.0f},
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
          {.x = 0.0f, .y = 0.0f, .width = width, .height = height},
          {.x = mOrigin.x, .y = mOrigin.y, .width = width, .height = height},
          {.x = 0.0f, .y = 0.0f},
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