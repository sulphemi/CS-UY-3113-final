#pragma once
#include <cmath>
#include <utility>
#include <vector>

#include "raylib.h"

struct TileSet {
  const Texture2D* mTextureAtlas;
  int mTextureColumns;
  int mTextureRows;
  std::vector<Rectangle> mTextureAreas;

  TileSet(const Texture2D* textureAtlas, int textureColumns, int textureRows) :
      mTextureAtlas(textureAtlas),
      mTextureColumns(textureColumns),
      mTextureRows(textureRows) {
    if (mTextureAtlas != nullptr && mTextureColumns > 0 && mTextureRows > 0) {
      const float tileTexWidth =
          static_cast<float>(mTextureAtlas->width) / mTextureColumns;
      const float tileTexHeight =
          static_cast<float>(mTextureAtlas->height) / mTextureRows;

      mTextureAreas.reserve(mTextureColumns * mTextureRows);
      for (int row = 0; row < mTextureRows; row++) {
        for (int col = 0; col < mTextureColumns; col++) {
          mTextureAreas.push_back(
              Rectangle{
                  .x = col * tileTexWidth,
                  .y = row * tileTexHeight,
                  .width = tileTexWidth,
                  .height = tileTexHeight,
              }
          );
        }
      }
    }
  }
};

struct TileMap {
  int mMapColumns;
  int mMapRows;

  std::vector<unsigned int> mLevelData;
  const TileSet* mTileSet;

  float mTileSize;
  Vector2 mOrigin;

  float mLeftBoundary;
  float mRightBoundary;
  float mTopBoundary;
  float mBottomBoundary;

  TileMap(
      int mapColumns,
      int mapRows,
      std::vector<unsigned int> levelData,
      const TileSet* tileSet,
      float tileSize,
      Vector2 origin = {.x = 0.0f, .y = 0.0f}
  ) :
      mMapColumns(mapColumns),
      mMapRows(mapRows),
      mLevelData(std::move(levelData)),
      mTileSet(tileSet),
      mTileSize(tileSize),
      mOrigin(origin) {
    const float totalWidth = mMapColumns * mTileSize;
    const float totalHeight = mMapRows * mTileSize;

    mLeftBoundary = mOrigin.x - totalWidth / 2.0f;
    mRightBoundary = mOrigin.x + totalWidth / 2.0f;
    mTopBoundary = mOrigin.y - totalHeight / 2.0f;
    mBottomBoundary = mOrigin.y + totalHeight / 2.0f;
  }

  void render() const {
    if (mTileSet == nullptr || mTileSet->mTextureAtlas == nullptr) return;

    for (int row = 0; row < mMapRows; row++) {
      for (int col = 0; col < mMapColumns; col++) {
        const unsigned int tile = mLevelData[row * mMapColumns + col];
        if (tile == 0) continue;

        const int areaIndex = tile;
        if (areaIndex >= mTileSet->mTextureAreas.size()) continue;

        const Rectangle dest = {
            .x = mLeftBoundary + col * mTileSize,
            .y = mTopBoundary + row * mTileSize,
            .width = mTileSize,
            .height = mTileSize,
        };

        DrawTexturePro(
            *mTileSet->mTextureAtlas,
            mTileSet->mTextureAreas[areaIndex],
            dest,
            {.x = 0.0f, .y = 0.0f},
            0.0f,
            WHITE
        );
      }
    }
  }

  // checks if a position in world coordinates is a solid tile and returns
  // whether it is solid along with the x and y overlap
  std::pair<bool, Vector2> isSolidTileAt(Vector2 position) const {
    constexpr std::pair<bool, Vector2> NOT_SOLID = {
        false, {.x = 0.0f, .y = 0.0f}
    };

    if (position.x < mLeftBoundary || position.x > mRightBoundary ||
        position.y < mTopBoundary || position.y > mBottomBoundary) {
      return NOT_SOLID;
    }

    const int rawX = std::floor((position.x - mLeftBoundary) / mTileSize);
    const int rawY = std::floor((position.y - mTopBoundary) / mTileSize);

    if (rawX < 0 || rawY < 0) return NOT_SOLID;

    const int tileXIndex = rawX;
    const int tileYIndex = rawY;

    if (tileXIndex >= mMapColumns || tileYIndex >= mMapRows) {
      return NOT_SOLID;
    }

    const unsigned int tile = mLevelData[tileYIndex * mMapColumns + tileXIndex];
    if (tile == 0) return NOT_SOLID;

    const float tileCentreX =
        mLeftBoundary + tileXIndex * mTileSize + mTileSize / 2.0f;
    const float tileCentreY =
        mTopBoundary + tileYIndex * mTileSize + mTileSize / 2.0f;

    const float xOverlap = std::fmax(
        0.0f, (mTileSize / 2.0f) - std::fabs(position.x - tileCentreX)
    );
    const float yOverlap = std::fmax(
        0.0f, (mTileSize / 2.0f) - std::fabs(position.y - tileCentreY)
    );

    return {true, {.x = xOverlap, .y = yOverlap}};
  }
};