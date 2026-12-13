#include "dialogue.hpp"

#include "context.hpp"
#include "utils.hpp"
#include "variables.hpp"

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
  constexpr float TEXT_HEIGHT_UNSCALED = 32.0f;
  constexpr float NAME_TEXT_SCALE = 0.5f;
  constexpr float DIALOGUE_TEXT_SCALE = 0.5f;

  if (mCurrentIndex >= mLines.size()) return;
  const float margin = 40.0f;
  const float boxH = 180.0f;
  const float boxW = static_cast<float>(screenWidth) - margin * 2.0f;
  const float boxY = static_cast<float>(screenHeight) - boxH - margin;
  const float boxRight = static_cast<float>(screenWidth) - margin;
  constexpr float BORDER = 4.0f;
  constexpr float TEXT_OFFSET = 8.0f;
  drawRectangle(
      pixelTexture,
      Vector2{.x = boxRight + BORDER * 2.0f, .y = boxY - BORDER * 2.0f},
      Vector2{.x = boxW + BORDER * 4.0f, .y = boxH + BORDER * 4.0f},
      CREAM_WHITE
  );
  drawRectangle(
      pixelTexture,
      Vector2{.x = boxRight + BORDER, .y = boxY - BORDER},
      Vector2{.x = boxW + BORDER * 2.0f, .y = boxH + BORDER * 2.0f},
      NAVY_BLACK
  );
  drawRectangle(
      pixelTexture,
      Vector2{.x = boxRight, .y = boxY},
      Vector2{.x = boxW, .y = boxH},
      CREAM_WHITE
  );
  if (!mLines[mCurrentIndex].first.empty()) {
    drawText(
        fontTexture,
        mLines[mCurrentIndex].first,
        NAVY_BLACK,
        Vector2{.x = margin + TEXT_OFFSET, .y = boxY + TEXT_OFFSET},
        0.5f
    );
  }
  drawText(
      fontTexture,
      mLines[mCurrentIndex].second,
      NAVY_BLACK,
      Vector2{
          .x = margin + TEXT_OFFSET,
          .y = boxY + TEXT_OFFSET +
               SCREEN_SCALE * TEXT_HEIGHT_UNSCALED * NAME_TEXT_SCALE
      },
      0.5f
  );
}
