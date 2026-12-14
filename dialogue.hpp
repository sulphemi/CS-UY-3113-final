#pragma once
#include <functional>
#include <initializer_list>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

#include "raylib.h"

struct GameContext;

using DialogueLine = std::pair<std::string_view, std::string_view>;

struct Dialogue {
  // TODO: don't actually have to use string_view here
  std::vector<DialogueLine> mLines;
  std::function<void()> mOnComplete;
  size_t mCurrentIndex = 0;
  bool mJustClosed = false;

  void start(
      std::span<const DialogueLine> lines,
      GameContext& ctx,
      std::function<void()> onComplete = nullptr
  );
  void start(
      std::initializer_list<DialogueLine> lines,
      GameContext& ctx,
      std::function<void()> onComplete = nullptr
  ) {
    start(std::span<const DialogueLine>(lines), ctx, std::move(onComplete));
  }
  void processInput(GameContext& ctx);
  void render(
      const Texture2D& pixelTexture,
      const Texture2D& fontTexture,
      int screenWidth,
      int screenHeight
  ) const;
};
