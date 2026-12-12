#include "menus.hpp"

#include "context.hpp"
#include "variables.hpp"

MainMenu::MainMenu(GameContext& ctx) : Scene(ctx) {}

void MainMenu::initialise() {
  mSelectedOption = Option::PLAY;
}

void MainMenu::processInput(float /*deltaTime*/) {
  if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
    mSelectedOption = Option::PLAY;
  } else if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
    mSelectedOption = Option::EXIT;
  }

  if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
    if (mSelectedOption == Option::PLAY) {
      mCtx.startGame();
    } else if (mSelectedOption == Option::EXIT) {
      mCtx.mAppStatus = TERMINATED;
    }
  }
}

void MainMenu::render() {
  ClearBackground(mBackgroundColor);

  const float x = mOrigin.x;
  const float y = mOrigin.y;

  DrawTexturePro(
      mCtx.mMenuTexture,
      {.x = 0.0f,
       .y = 0.0f,
       .width = static_cast<float>(mCtx.mMenuTexture.width),
       .height = static_cast<float>(mCtx.mMenuTexture.height)},
      {.x = x,
       .y = y,
       .width = static_cast<float>(mCtx.mMenuTexture.width),
       .height = static_cast<float>(mCtx.mMenuTexture.height)},
      {.x = 0.0f, .y = 0.0f},
      0.0f,
      WHITE
  );

  const Texture2D& selector = (mSelectedOption == Option::PLAY)
                                  ? mCtx.mSelectPlayTexture
                                  : mCtx.mSelectExitTexture;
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

EndScreen::EndScreen(
    GameContext& ctx,
    const Texture2D* texture,
    const Sound* sound,
    bool retryRoom
) :
    Scene(ctx),
    mTexture(texture),
    mSound(sound),
    mRetryRoom(retryRoom) {}

void EndScreen::initialise() {
  mCtx.resetMenuCamera();
  if (mSound) {
    PlaySound(*mSound);
  }
}

void EndScreen::processInput(float /*deltaTime*/) {
  if (IsKeyPressed(KEY_ENTER)) {
    if (mRetryRoom) {
      mCtx.retryLastRoom();
    } else {
      mCtx.reset();
    }
  }
}

void EndScreen::render() {
  ClearBackground(mBackgroundColor);
  if (mTexture) {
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

