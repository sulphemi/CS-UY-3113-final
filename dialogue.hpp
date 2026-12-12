#pragma once
#include <functional>
#include <string_view>
#include <utility>
#include <vector>

#include "raylib.h"

struct GameContext;

struct Dialogue {
  // TODO: don't actually have to use string_view here
  std::vector<std::pair<std::string_view, std::string_view>> mLines;
  std::function<void()> mOnComplete;
  size_t mCurrentIndex = 0;
  bool mJustClosed = false;

  void start(
      std::vector<std::pair<std::string_view, std::string_view>> lines,
      GameContext& ctx,
      std::function<void()> onComplete = nullptr
  );
  void processInput(GameContext& ctx);
  void render(
      const Texture2D& pixelTexture,
      const Texture2D& fontTexture,
      int screenWidth,
      int screenHeight
  ) const;
};
