#include <ctime>

#include "context.hpp"
#include "raylib.h"
#include "variables.hpp"

int main() {
  std::srand(time(nullptr));
  GameContext ctx;
  ctx.init();

  while (ctx.mAppStatus != TERMINATED) {
    if (ctx.mCurrentBGM) {
      UpdateMusicStream(*ctx.mCurrentBGM);
    }
    float deltaTime = static_cast<float>(GetTime() - ctx.mPreviousTicks);
    ctx.mPreviousTicks = static_cast<float>(GetTime());

    switch (ctx.mAppStatus) {
      case RUNNING:
        ctx.processInput(deltaTime);
        ctx.update(deltaTime);
        ctx.render(deltaTime);
        break;
      case GAMEOVER:
        ctx.render(deltaTime);
        ctx.processInputGameOver(deltaTime);
        break;
      case GAMEWIN:
        ctx.render(deltaTime);
        ctx.processInputGameOver(deltaTime);
        break;
      case DIALOGUE:
        ctx.render(deltaTime);
        ctx.mDialogue.processInput(ctx);
        break;
      case TRANSITION:
        ctx.processInput(deltaTime);
        ctx.updateTransition(deltaTime);
        ctx.render(deltaTime);
        break;
      default:
        break;
    }
  }

  ctx.shutdown();

  return 0;
}
