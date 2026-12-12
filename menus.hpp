#pragma once
#include "raylib.h"
#include "scene.hpp"

struct MainMenu : public Scene {
  enum class Option : unsigned char { PLAY, EXIT };

  Option mSelectedOption = Option::PLAY;

  explicit MainMenu(GameContext& ctx);
  ~MainMenu() override = default;

  void initialise() override;
  void processInput(float deltaTime) override;
  void update(float deltaTime) override {}
  void render() override;
  void renderUI() override {}
  void shutdown() override {}
};

struct EndScreen : public Scene {
  const Texture2D* mTexture;
  const Sound* mSound;
  bool mRetryRoom;

  EndScreen(
      GameContext& ctx,
      const Texture2D* texture,
      const Sound* sound = nullptr,
      bool retryRoom = false
  );
  ~EndScreen() override = default;

  void initialise() override;
  void processInput(float deltaTime) override;
  void update(float deltaTime) override {}
  void render() override;
  void renderUI() override {}
  void shutdown() override {}
};

