#include <gtest/gtest.h>
#include "client/spriteupscale.h"

TEST(SpriteUpscale, DoublesSinglePixel)
{
    auto src = std::make_shared<Image>(Size(1, 1));
    const uint8_t rgba[] = {12, 34, 56, 255};
    src->setPixel(0, 0, rgba);
    auto dst = spriteupscale::scale2x(src);
    ASSERT_EQ(dst->getWidth(), 2);
    ASSERT_EQ(dst->getHeight(), 2);
    for (int y = 0; y < 2; ++y)
        for (int x = 0; x < 2; ++x)
            EXPECT_EQ(std::memcmp(dst->getPixel(x, y), rgba, 4), 0);
}

TEST(SpriteUpscale, IsolatesAtlasFrames)
{
    auto src = std::make_shared<Image>(Size(2, 1));
    auto dst = std::make_shared<Image>(Size(4, 2));
    const uint8_t red[] = {255, 0, 0, 255};
    const uint8_t clear[] = {0, 0, 0, 0};
    src->setPixel(0, 0, red);
    src->setPixel(1, 0, clear);
    ASSERT_TRUE(spriteupscale::scale2xInto(src, dst, 0, 0, 1, 1, 0, 0));
    ASSERT_TRUE(spriteupscale::scale2xInto(src, dst, 1, 0, 1, 1, 2, 0));
    EXPECT_EQ(dst->getPixel(1, 1)[3], 255);
    EXPECT_EQ(dst->getPixel(2, 1)[3], 0);
    EXPECT_TRUE(dst->hasTransparentPixel());
}

TEST(SpriteUpscale, RejectsInvalidBounds)
{
    auto src = std::make_shared<Image>(Size(2, 2));
    auto dst = std::make_shared<Image>(Size(4, 4));
    EXPECT_FALSE(spriteupscale::scale2xInto(src, dst, -1, 0, 2, 2, 0, 0));
    EXPECT_FALSE(spriteupscale::scale2xInto(src, dst, 0, 0, 2, 2, 1, 0));
    EXPECT_FALSE(spriteupscale::scale2xInto(src, dst, 0, 0, 0, 2, 0, 0));
}
