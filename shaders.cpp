#include "shaders.hpp"

#include <cmath>
#include <format>
#include <string>

#include "context.hpp"
#include "scene.hpp"
#include "utils.hpp"
#include "variables.hpp"

Vector2 worldToScreenUV(
    Vector2 worldPos, const Camera2D& camera, int screenWidth, int screenHeight
) {
  const float relX = (worldPos.x - camera.target.x) * camera.zoom;
  const float relY = (worldPos.y - camera.target.y) * camera.zoom;
  const float rad = camera.rotation * (PI / 180.0f);
  const float cosR = std::cos(rad);
  const float sinR = std::sin(rad);
  const float screenX = relX * cosR - relY * sinR + camera.offset.x;
  const float screenY = relX * sinR + relY * cosR + camera.offset.y;
  return Vector2{
      .x = screenX / static_cast<float>(screenWidth),
      .y = screenY / static_cast<float>(screenHeight),
  };
}

void TransitionShader::load(const char* fragmentPath) {
  mShader = LoadShader(nullptr, fragmentPath);
  mProgressLoc = GetShaderLocation(mShader, "u_progress");
  mColorLoc = GetShaderLocation(mShader, "u_color");
  mCenterLoc = GetShaderLocation(mShader, "u_center");
  mAspectLoc = GetShaderLocation(mShader, "u_aspect");
  mLoaded = true;
}

void TransitionShader::unload() {
  if (mLoaded) {
    UnloadShader(mShader);
    mLoaded = false;
  }
}

void TransitionShader::render(
    const Texture2D& pixelTexture,
    float progress,
    Color color,
    Vector2 center,
    int screenWidth,
    int screenHeight
) const {
  if (!mLoaded) return;

  // TODO: can we avoid c arrays here?
  const float colorVec[3] = {
      static_cast<float>(color.r) / 255.0f,
      static_cast<float>(color.g) / 255.0f,
      static_cast<float>(color.b) / 255.0f,
  };
  const float centerVec[2] = {center.x, center.y};
  const float aspect =
      static_cast<float>(screenWidth) / static_cast<float>(screenHeight);

  if (mProgressLoc >= 0) {
    SetShaderValue(mShader, mProgressLoc, &progress, SHADER_UNIFORM_FLOAT);
  }
  if (mColorLoc >= 0) {
    SetShaderValue(mShader, mColorLoc, colorVec, SHADER_UNIFORM_VEC3);
  }
  if (mCenterLoc >= 0) {
    SetShaderValue(mShader, mCenterLoc, centerVec, SHADER_UNIFORM_VEC2);
  }
  if (mAspectLoc >= 0) {
    SetShaderValue(mShader, mAspectLoc, &aspect, SHADER_UNIFORM_FLOAT);
  }

  BeginShaderMode(mShader);
  DrawTexturePro(
      pixelTexture,
      Rectangle{.x = 0.0f, .y = 0.0f, .width = 1.0f, .height = 1.0f},
      Rectangle{
          .x = 0.0f,
          .y = 0.0f,
          .width = static_cast<float>(screenWidth),
          .height = static_cast<float>(screenHeight),
      },
      Vector2{.x = 0.0f, .y = 0.0f},
      0.0f,
      WHITE
  );
  EndShaderMode();
}

void AuraShader::load(const char* fragmentPath) {
  mShader = LoadShader(nullptr, fragmentPath);
  mCenterLoc = GetShaderLocation(mShader, "u_center");
  mAspectLoc = GetShaderLocation(mShader, "u_aspect");
  mTimeLoc = GetShaderLocation(mShader, "u_time");
  mStartupLoc = GetShaderLocation(mShader, "u_startup");
  mScaleLoc = GetShaderLocation(mShader, "u_scale");
  mLoaded = true;
}

void AuraShader::unload() {
  if (mLoaded) {
    UnloadShader(mShader);
    mLoaded = false;
  }
}

void AuraShader::begin(
    Vector2 center, float aspect, float time, float startup, float scale
) const {
  if (!mLoaded) return;

  const float centerVec[2] = {center.x, center.y};
  if (mCenterLoc >= 0) {
    SetShaderValue(mShader, mCenterLoc, centerVec, SHADER_UNIFORM_VEC2);
  }
  if (mAspectLoc >= 0) {
    SetShaderValue(mShader, mAspectLoc, &aspect, SHADER_UNIFORM_FLOAT);
  }
  if (mTimeLoc >= 0) {
    SetShaderValue(mShader, mTimeLoc, &time, SHADER_UNIFORM_FLOAT);
  }
  if (mStartupLoc >= 0) {
    SetShaderValue(mShader, mStartupLoc, &startup, SHADER_UNIFORM_FLOAT);
  }
  if (mScaleLoc >= 0) {
    SetShaderValue(mShader, mScaleLoc, &scale, SHADER_UNIFORM_FLOAT);
  }
  BeginShaderMode(mShader);
}

void AuraShader::end() const {
  if (mLoaded) {
    EndShaderMode();
  }
}

void PlasmaShader::load(const char* fragmentPath) {
  mShader = LoadShader(nullptr, fragmentPath);
  mAspectLoc = GetShaderLocation(mShader, "u_aspect");
  mTimeLoc = GetShaderLocation(mShader, "u_time");
  mOffsetLoc = GetShaderLocation(mShader, "u_offset");
  mLoaded = true;
}

void PlasmaShader::unload() {
  if (mLoaded) {
    UnloadShader(mShader);
    mLoaded = false;
  }
}

void PlasmaShader::begin(float aspect, float time, Vector2 offset) const {
  if (!mLoaded) return;
  if (mAspectLoc >= 0) {
    SetShaderValue(mShader, mAspectLoc, &aspect, SHADER_UNIFORM_FLOAT);
  }
  if (mTimeLoc >= 0) {
    SetShaderValue(mShader, mTimeLoc, &time, SHADER_UNIFORM_FLOAT);
  }
  if (mOffsetLoc >= 0) {
    SetShaderValue(mShader, mOffsetLoc, &offset, SHADER_UNIFORM_VEC2);
  }
  BeginShaderMode(mShader);
}

void PlasmaShader::end() const {
  if (mLoaded) {
    EndShaderMode();
  }
}

void RoomTransition::start(
    Scene* targetScene, GameContext& ctx, TransitionOptions options
) {
  if (!targetScene) return;
  mTargetScene = targetScene;
  mOptions = std::move(options);
  if (!mOptions.mOutShader) mOptions.mOutShader = &ctx.mFadeShader;
  if (!mOptions.mInShader) mOptions.mInShader = &ctx.mFadeShader;
  mPhase = TRANSITION_OUT;
  mElapsed = 0.0f;
  mProgress = 0.0f;
  ctx.mAppStatus = TRANSITION;
}

void RoomTransition::reset() {
  mPhase = IDLE;
  mTargetScene = nullptr;
  mOptions = {};
  mElapsed = 0.0f;
  mProgress = 0.0f;
}

bool RoomTransition::update(float deltaTime, GameContext& ctx) {
  if (mPhase == IDLE) return false;

  mElapsed += deltaTime;
  if (mPhase == TRANSITION_OUT) {
    if (mOptions.mOutDuration <= 0.0f || mElapsed >= mOptions.mOutDuration) {
      mProgress = 1.0f;
      mElapsed = 0.0f;
      mPhase = TRANSITION_IN;

      if (mTargetScene) {
        ctx.mCurrentScene = mTargetScene;
        ctx.mCurrentScene->initialise();
        if (mOptions.mOnSceneInit) {
          mOptions.mOnSceneInit();
        }
        ctx.setupGameCamera(ctx.mCurrentScene);
      }
    } else {
      mProgress = clamp(mElapsed / mOptions.mOutDuration, 0.0f, 1.0f);
    }
  } else if (mPhase == TRANSITION_IN) {
    if (mOptions.mInDuration <= 0.0f || mElapsed >= mOptions.mInDuration) {
      std::function<void()> onComplete = std::move(mOptions.mOnComplete);
      reset();
      ctx.mAppStatus = RUNNING;
      if (onComplete) {
        onComplete();
      }
      return true;
    } else {
      mProgress = 1.0f - clamp(mElapsed / mOptions.mInDuration, 0.0f, 1.0f);
    }
  }
  return false;
}

void RoomTransition::render(
    const Texture2D& pixelTexture, int screenWidth, int screenHeight
) const {
  if (mPhase == IDLE) return;

  const TransitionShader* shader =
      (mPhase == TRANSITION_OUT) ? mOptions.mOutShader : mOptions.mInShader;
  if (shader) {
    shader->render(
        pixelTexture,
        mProgress,
        mOptions.mColor,
        mOptions.mCenter,
        screenWidth,
        screenHeight
    );
  }
}

void SwordSlashShader::load(
    const char* fragmentPath, int screenWidth, int screenHeight
) {
  mShader = LoadShader(nullptr, fragmentPath);
  mCountLoc = GetShaderLocation(mShader, "slashCount");
  for (int i = 0; i < MAX_SLASHES; i++) {
    mSlashesLocs[i] =
        GetShaderLocation(mShader, std::format("slashes[{}]", i).c_str());
  }
  mTarget = LoadRenderTexture(screenWidth, screenHeight);
  mLoaded = (mShader.id != 0 && mTarget.id != 0);
}

void SwordSlashShader::unload() {
  if (mTarget.id != 0) {
    UnloadRenderTexture(mTarget);
    mTarget = {};
  }
  if (mShader.id != 0) {
    UnloadShader(mShader);
    mShader = {};
  }
  mLoaded = false;
}

void SwordSlashShader::beginScene() const {
  if (!mLoaded) return;
  BeginTextureMode(mTarget);
  ClearBackground(BLACK);
}

void SwordSlashShader::endSceneAndDraw(
    const std::vector<Vector4>& slashes
) const {
  if (!mLoaded) return;
  EndTextureMode();

  const int count = static_cast<int>(slashes.size()) > MAX_SLASHES
                        ? MAX_SLASHES
                        : static_cast<int>(slashes.size());
  SetShaderValue(mShader, mCountLoc, &count, SHADER_UNIFORM_INT);
  for (int i = 0; i < count; ++i) {
    SetShaderValue(mShader, mSlashesLocs[i], &slashes[i], SHADER_UNIFORM_VEC4);
  }

  BeginShaderMode(mShader);
  DrawTexturePro(
      mTarget.texture,
      Rectangle{
          .x = 0.0f,
          .y = 0.0f,
          .width = static_cast<float>(mTarget.texture.width),
          .height = -static_cast<float>(mTarget.texture.height),
      },
      Rectangle{
          .x = 0.0f,
          .y = 0.0f,
          .width = static_cast<float>(mTarget.texture.width),
          .height = static_cast<float>(mTarget.texture.height),
      },
      Vector2{.x = 0.0f, .y = 0.0f},
      0.0f,
      WHITE
  );
  EndShaderMode();
}

void WaterShader::load(
    const char* fragmentPath, int screenWidth, int screenHeight
) {
  mShader = LoadShader(nullptr, fragmentPath);
  mWaterYLoc = GetShaderLocation(mShader, "waterY");
  mWaterRangeLoc = GetShaderLocation(mShader, "waterRange");
  mTarget = LoadRenderTexture(screenWidth, screenHeight);
  mLoaded = (mShader.id != 0 && mTarget.id != 0);
}

void WaterShader::unload() {
  if (mTarget.id != 0) {
    UnloadRenderTexture(mTarget);
    mTarget = {};
  }
  if (mShader.id != 0) {
    UnloadShader(mShader);
    mShader = {};
  }
  mLoaded = false;
}

void WaterShader::beginScene() const {
  if (!mLoaded) return;
  BeginTextureMode(mTarget);
  ClearBackground(BLACK);
}

void WaterShader::endScene() const {
  if (!mLoaded) return;
  EndTextureMode();
}

void WaterShader::draw(float waterY, Vector2 waterRange) const {
  if (!mLoaded) return;

  SetShaderValue(mShader, mWaterYLoc, &waterY, SHADER_UNIFORM_FLOAT);
  SetShaderValue(mShader, mWaterRangeLoc, &waterRange, SHADER_UNIFORM_VEC2);

  BeginShaderMode(mShader);
  DrawTexturePro(
      mTarget.texture,
      Rectangle{
          .x = 0.0f,
          .y = 0.0f,
          .width = static_cast<float>(mTarget.texture.width),
          .height = -static_cast<float>(mTarget.texture.height),
      },
      Rectangle{
          .x = 0.0f,
          .y = 0.0f,
          .width = static_cast<float>(mTarget.texture.width),
          .height = static_cast<float>(mTarget.texture.height),
      },
      Vector2{.x = 0.0f, .y = 0.0f},
      0.0f,
      WHITE
  );
  EndShaderMode();
}
