#include "entity.hpp"

#include "context.hpp"
#include "utils.hpp"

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

void Entity::render(double /*deltaTime*/, const GameContext& /*ctx*/) {
  if (mSprite) mSprite->render(mPosition, mScale);
}

bool Entity::isCollidingWith(const Entity& other) const {
  return mHitbox && other.mHitbox &&
         mHitbox->isColliding(mPosition, *other.mHitbox, other.mPosition);
}

Platform::Platform(Vector2 position, Vector2 dim) :
    mPosition(position),
    mHitbox(dim) {}

bool PhysicsEntity::takeDamage(int amount) {
  mHp -= amount;
  if (mHp < 0) mHp = 0;
  return mHp <= 0;
}

void PhysicsEntity::onHit(float knockbackDir, GameContext& ctx) {
  PlaySound(ctx.mHitSound);
  applyKnockback(knockbackDir * 120.0f);
}

const RectangleHitbox* PhysicsEntity::getHitbox() const {
  return static_cast<const RectangleHitbox*>(mHitbox.get());
}

void PhysicsEntity::checkCollisionY(const std::vector<Platform>& platforms) {
  const RectangleHitbox* hitbox = getHitbox();
  if (!hitbox) return;
  const float halfH = hitbox->mDim.y / 2.0f;

  for (const Platform& platform : platforms) {
    if (hitbox->isColliding(mPosition, platform.mHitbox, platform.mPosition)) {
      if (mVelocity.y > 0.0f) {
        const float platformTop = platform.mPosition.y +
                                  platform.mHitbox.mOffset.y -
                                  platform.mHitbox.mDim.y / 2.0f;
        mPosition.y = platformTop - hitbox->mOffset.y - halfH;
        mVelocity.y = 0.0f;
        mIsGrounded = true;
        mHasGroundBounds = true;
        mGroundLeft = platform.mPosition.x + platform.mHitbox.mOffset.x -
                      platform.mHitbox.mDim.x / 2.0f;
        mGroundRight = platform.mPosition.x + platform.mHitbox.mOffset.x +
                       platform.mHitbox.mDim.x / 2.0f;
      } else if (mVelocity.y < 0.0f) {
        const float platformBottom = platform.mPosition.y +
                                     platform.mHitbox.mOffset.y +
                                     platform.mHitbox.mDim.y / 2.0f;
        mPosition.y = platformBottom - hitbox->mOffset.y + halfH;
        mVelocity.y = 0.0f;
      }
    }
  }
}

void PhysicsEntity::checkCollisionX(const std::vector<Platform>& platforms) {
  const RectangleHitbox* hitbox = getHitbox();
  if (!hitbox) return;
  const float halfW = hitbox->mDim.x / 2.0f;
  const float totalVelX =
      mVelocity.x + mKnockbackVelocityX + mExternalVelocityX;

  for (const Platform& platform : platforms) {
    if (hitbox->isColliding(mPosition, platform.mHitbox, platform.mPosition)) {
      if (totalVelX > 0.0f) {
        const float platformLeft = platform.mPosition.x +
                                   platform.mHitbox.mOffset.x -
                                   platform.mHitbox.mDim.x / 2.0f;
        mPosition.x = platformLeft - hitbox->mOffset.x - halfW;
        if (mVelocity.x > 0.0f) mVelocity.x = 0.0f;
        if (mKnockbackVelocityX > 0.0f) mKnockbackVelocityX = 0.0f;
      } else if (totalVelX < 0.0f) {
        const float platformRight = platform.mPosition.x +
                                    platform.mHitbox.mOffset.x +
                                    platform.mHitbox.mDim.x / 2.0f;
        mPosition.x = platformRight - hitbox->mOffset.x + halfW;
        if (mVelocity.x < 0.0f) mVelocity.x = 0.0f;
        if (mKnockbackVelocityX < 0.0f) mKnockbackVelocityX = 0.0f;
      }
    }
  }
}

void PhysicsEntity::applyKnockback(float velocityX) {
  mKnockbackVelocityX = velocityX;
}

void PhysicsEntity::updatePhysics(
    float deltaTime, const std::vector<Platform>& platforms
) {
  mIsGrounded = false;
  mVelocity.y += mGravity * deltaTime;

  mPosition.y += mVelocity.y * deltaTime;
  checkCollisionY(platforms);

  mPosition.x +=
      (mVelocity.x + mKnockbackVelocityX + mExternalVelocityX) * deltaTime;
  checkCollisionX(platforms);

  if (mKnockbackVelocityX > 0.0f) {
    mKnockbackVelocityX -= KNOCKBACK_DECAY * deltaTime;
    if (mKnockbackVelocityX < 0.0f) mKnockbackVelocityX = 0.0f;
  } else if (mKnockbackVelocityX < 0.0f) {
    mKnockbackVelocityX += KNOCKBACK_DECAY * deltaTime;
    if (mKnockbackVelocityX > 0.0f) mKnockbackVelocityX = 0.0f;
  }
}

Goal::Goal(
    Vector2 position,
    Scene* nextScene,
    std::unique_ptr<Renderable> sprite,
    std::unique_ptr<Hitbox> hitbox,
    Vector2 scale,
    const Sound* sound
) :
    Entity(position, std::move(sprite), std::move(hitbox), scale),
    mNextScene(nextScene),
    mSound(sound) {}

void Goal::trigger(GameContext& ctx) const {
  if (mSound) {
    PlaySound(*mSound);
  }
  if (mNextScene) {
    ctx.mCurrentScene = mNextScene;
    ctx.mCurrentScene->initialise();
    ctx.setupGameCamera(ctx.mCurrentScene);
  }
}

Interactable::Interactable(
    Vector2 position,
    std::unique_ptr<Renderable> sprite,
    std::unique_ptr<Hitbox> hitbox,
    std::function<void()> onInteract
) :
    Entity(position, std::move(sprite), std::move(hitbox)),
    mOnInteract(std::move(onInteract)) {}

void Interactable::checkInteraction(
    const Entity& player, const GameContext& ctx
) {
  mPlayerInRange = isCollidingWith(player);
  if (mPlayerInRange && !ctx.mDialogue.mJustClosed && IsKeyPressed(KEY_Z) &&
      mOnInteract) {
    mOnInteract();
  }
}

void Interactable::render(double /*deltaTime*/, const GameContext& ctx) {
  if (mSprite) {
    mSprite->render(
        {.x = mPosition.x - 48.0f, .y = mPosition.y - 24.0f},
        {.x = 1.0f, .y = 1.0f}
    );
  }
  if (mPlayerInRange) {
    drawText(
        ctx.mFontTexture,
        "Z",
        WHITE,
        {.x = mPosition.x - 4.0f, .y = mPosition.y - 36.0f},
        0.5f
    );
  }
#ifdef DEBUG
  if (mHitbox) {
    mHitbox->render(mPosition, ctx.mPixelTexture);
  }
#endif
}
