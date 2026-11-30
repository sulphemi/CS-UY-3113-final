#include "entity.hpp"
#include "utils.hpp"

Renderable::Renderable(const Texture2D* texture, Vector2 origin) :
    mTexture(texture),
    mOrigin(origin) {}

void Renderable::tick(double deltaTime) {}

Entity::Entity(
    Vector2 position,
    std::unique_ptr<Renderable> sprite,
    std::unique_ptr<Hitbox> hitbox,
    Vector2 scale
) :
    mSprite(std::move(sprite)),
    mHitbox(std::move(hitbox)),
    mPosition(position),
    mScale(scale) {}

void Entity::tick(double deltaTime) {
  if (mSprite) mSprite->tick(deltaTime);
}

void Entity::render(double deltaTime) {
  if (mSprite) mSprite->render(mPosition, mScale);
}

void drawRectangle(Vector2 topRight, Vector2 wh, Color color) {
  DrawTexturePro(
      gPixelTexture,
      Rectangle{.x = 0.0f, .y = 0.0f, .width = 1.0f, .height = 1.0f},
      Rectangle{
          .x = topRight.x - wh.x,
          .y = topRight.y,
          .width = wh.x,
          .height = wh.y,
      },
      Vector2{.x = 0.0f, .y = 0.0f},
      0.0f,
      color
  );
}

bool Entity::isCollidingWith(const Entity& other) const {
  return mHitbox && other.mHitbox &&
         mHitbox->isColliding(mPosition, *other.mHitbox, other.mPosition);
}
