#include "dialogue.hpp"

#include "context.hpp"
#include "utils.hpp"

void Dialogue::start(
    std::vector<std::pair<std::string_view, std::string_view>> lines,
    GameContext& ctx,
    std::function<void()> onComplete
) {
  if (lines.empty()) return;
  mLines = std::move(lines);
  mOnComplete = std::move(onComplete);
  mCurrentIndex = 0;
  mJustClosed = false;
  ctx.mAppStatus = DIALOGUE;
}

void Dialogue::processInput(GameContext& ctx) {
  if (IsKeyPressed(KEY_Z) || IsKeyPressed(KEY_X)) {
    mCurrentIndex++;
    if (mCurrentIndex >= mLines.size()) {
      mLines.clear();
      mCurrentIndex = 0;
      mJustClosed = true;
      ctx.mAppStatus = RUNNING;
      std::function<void()> callback = std::move(mOnComplete);
      mOnComplete = nullptr;
      if (callback) {
        callback();
      }
    }
  }
}

void Dialogue::render(
    const Texture2D& pixelTexture,
    const Texture2D& fontTexture,
    int screenWidth,
    int screenHeight
) const {
  if (mCurrentIndex >= mLines.size()) return;
  const float margin = 40.0f;
  const float boxH = 180.0f;
  const float boxW = static_cast<float>(screenWidth) - margin * 2.0f;
  const float boxY = static_cast<float>(screenHeight) - boxH - margin;
  drawRectangle(
      pixelTexture,
      Vector2{.x = static_cast<float>(screenWidth) - margin, .y = boxY},
      Vector2{.x = boxW, .y = boxH},
      Color{.r = 16, .g = 16, .b = 24, .a = 220}
  );
  if (!mLines[mCurrentIndex].first.empty()) {
    drawText(
        fontTexture,
        mLines[mCurrentIndex].first,
        YELLOW,
        Vector2{.x = margin + 24.0f, .y = boxY + 18.0f},
        2.0f
    );
  }
  drawText(
      fontTexture,
      mLines[mCurrentIndex].second,
      WHITE,
      Vector2{.x = margin + 24.0f, .y = boxY + 60.0f},
      2.0f
  );
}

