#include "menus.hpp"

#include "context.hpp"
#include "variables.hpp"

MainMenu::MainMenu(GameContext& ctx) : Scene(ctx) {}

void MainMenu::processInput(float /*deltaTime*/) {
  if (IsKeyPressed(KEY_ENTER)) {
    mCtx.startGame();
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

