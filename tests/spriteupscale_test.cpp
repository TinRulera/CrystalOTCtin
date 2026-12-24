#include <gtest/gtest.h>
#include "client/hdrenderscale.h"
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

TEST(SpriteUpscale, RemasterPreservesAlphaAndFlatColors)
{
    auto image = std::make_shared<Image>(Size(5, 5));
    const uint8_t flat[] = {70, 90, 110, 255};
    const uint8_t clear[] = {0, 0, 0, 0};
    for (int y = 0; y < 5; ++y)
        for (int x = 0; x < 5; ++x)
            image->setPixel(x, y, flat);
    image->setPixel(1, 2, clear);
    spriteupscale::remasterFrame(image, 0, 0, 5, 5);
    EXPECT_EQ(std::memcmp(image->getPixel(2, 2), flat, 4), 0);
    EXPECT_EQ(image->getPixel(1, 2)[3], 0);
    EXPECT_EQ(std::memcmp(image->getPixel(3, 3), flat, 4), 0);
}

TEST(SpriteUpscale, NativeBackendDoublesFrame)
{
    auto src = std::make_shared<Image>(Size(2, 2));
    auto dst = std::make_shared<Image>(Size(4, 4));
    const uint8_t rgba[] = {80, 120, 160, 255};
    for (int y = 0; y < 2; ++y)
        for (int x = 0; x < 2; ++x)
            src->setPixel(x, y, rgba);
    ASSERT_TRUE(spriteupscale::hdScaleInto(src, dst, 0, 0, 2, 2, 0, 0));
    EXPECT_EQ(std::memcmp(dst->getPixel(2, 2), rgba, 4), 0);
}

TEST(SpriteUpscale, SharpnessZeroPreservesPixels)
{
    auto image = std::make_shared<Image>(Size(3, 3));
    const uint8_t dark[] = {40, 50, 60, 255};
    const uint8_t bright[] = {140, 150, 160, 255};
    for (int y = 0; y < 3; ++y)
        for (int x = 0; x < 3; ++x)
            image->setPixel(x, y, dark);
    image->setPixel(1, 1, bright);
    spriteupscale::remasterFrame(image, 0, 0, 3, 3, 0);
    EXPECT_EQ(std::memcmp(image->getPixel(1, 1), bright, 4), 0);
    spriteupscale::remasterFrame(image, 0, 0, 3, 3, 150);
    EXPECT_GT(image->getPixel(1, 1)[0], bright[0]);
    EXPECT_EQ(image->getPixel(1, 1)[3], 255);
}

TEST(SpriteUpscale, HD128Frame)
{
    auto src = std::make_shared<Image>(Size(32, 32));
    auto dst = std::make_shared<Image>(Size(128, 128));
    const uint8_t rgba[] = {80, 120, 160, 255};
    for (int y = 0; y < 32; ++y)
        for (int x = 0; x < 32; ++x) src->setPixel(x, y, rgba);
    ASSERT_TRUE(spriteupscale::hdScale4xInto(src, dst, 0, 0, 32, 32, 0, 0));
    EXPECT_EQ(std::memcmp(dst->getPixel(64, 64), rgba, 4), 0);
    EXPECT_FALSE(spriteupscale::hdScale4xInto(src, dst, 0, 0, 32, 32, 1, 0));
}

TEST(SpriteUpscale, Renders256WithoutCrossingFrameBounds)
{
    auto src = std::make_shared<Image>(Size(64, 32));
    const uint8_t red[] = {255, 0, 0, 255};
    for (int y = 0; y < 32; ++y)
        for (int x = 32; x < 64; ++x)
            src->setPixel(x, y, red);
    for (bool mask : {false, true}) {
        auto dst = std::make_shared<Image>(Size(512, 256));
        ASSERT_TRUE(spriteupscale::scaleFrameInto(src, dst, 32, 0, 32, 32, 256, 0, 8, mask));
        EXPECT_EQ(dst->getPixel(255, 0)[3], 0);
        EXPECT_EQ(std::memcmp(dst->getPixel(256, 0), red, 4), 0);
        EXPECT_EQ(std::memcmp(dst->getPixel(511, 255), red, 4), 0);
        EXPECT_FALSE(spriteupscale::scaleFrameInto(src, dst, 32, 0, 32, 32, 257, 0, 8, mask));
    }
}

TEST(SpriteUpscale, BoundsFramebufferScale)
{
    EXPECT_EQ(hd::previewScale(32, 32, 4096), 2);
    EXPECT_EQ(hd::previewScale(64, 200, 4096), 4);
    EXPECT_EQ(hd::previewScale(64, 512, 128), 2);
    EXPECT_EQ(hd::previewScale(64, 32, 64), 1);
    EXPECT_EQ(hd::mapScale(960, 704, 15, 11, 32), 2);
    EXPECT_EQ(hd::mapScale(961, 704, 15, 11, 32), 4);
    EXPECT_EQ(hd::mapScale(1920, 1080, 35, 21, 32), 2);
}

TEST(SpriteUpscale, ReusesScratchWithoutLeakingPixels)
{
    for (int side : { 2, 2, 4, 2 }) {
        auto src = std::make_shared<Image>(Size(side));
        const uint8_t rgba[] = {50, 90, 160, 255};
        src->setPixel(0, 0, rgba);
        auto dst = std::make_shared<Image>(Size(side * 8));
        ASSERT_TRUE(spriteupscale::scaleFrameInto(src, dst, 0, 0, side, side, 0, 0, 8, true));
        EXPECT_EQ(dst->getPixel(0, 0)[3], 255);
        src->setPixel(0, 0, uint32_t(0));
        ASSERT_TRUE(spriteupscale::scaleFrameInto(src, dst, 0, 0, side, side, 0, 0, 8, true));
        EXPECT_EQ(dst->getPixel(0, 0)[3], 0);
    }
}
