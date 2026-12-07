#pragma once

#include <framework/graphics/image.h>
#include <algorithm>
#include <cstring>

// Scale2x reference fallback, not xBRZ. Operates on individual sprites,
// never across atlas frame boundaries. Exact colors preserve outfit masks.
namespace spriteupscale {
inline bool scale2xInto(const ImagePtr& source, const ImagePtr& result, int sx, int sy, int w, int h, int dx, int dy)
{
    if (!source || !result || source->getBpp() != 4 || result->getBpp() != 4 || w <= 0 || h <= 0 ||
        sx < 0 || sy < 0 || dx < 0 || dy < 0 || sx + w > source->getWidth() || sy + h > source->getHeight() ||
        dx + w * 2 > result->getWidth() || dy + h * 2 > result->getHeight())
        return false;
    const auto pixel = [&](int x, int y) {
        return source->getPixel(sx + std::clamp(x, 0, w - 1), sy + std::clamp(y, 0, h - 1));
    };
    const auto equal = [](const uint8_t* a, const uint8_t* b) {
        return (a[3] == 0 && b[3] == 0) || std::memcmp(a, b, 4) == 0;
    };
    bool transparent = false;
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const auto b = pixel(x, y - 1), d = pixel(x - 1, y);
            const auto e = pixel(x, y), f = pixel(x + 1, y), hpx = pixel(x, y + 1);
            const bool edge = !equal(b, hpx) && !equal(d, f);
            const uint8_t* samples[] = {
                edge && equal(d, b) ? d : e,
                edge && equal(b, f) ? f : e,
                edge && equal(d, hpx) ? d : e,
                edge && equal(hpx, f) ? f : e
            };
            for (int i = 0; i < 4; ++i) {
                result->setPixel(dx + x * 2 + i % 2, dy + y * 2 + i / 2, samples[i]);
                transparent |= samples[i][3] != 255;
            }
        }
    }
    if (transparent)
        result->setTransparentPixel(true);
    return true;
}
inline ImagePtr scale2x(const ImagePtr& source)
{
    if (!source || source->getWidth() <= 0 || source->getHeight() <= 0 || source->getBpp() != 4)
        return source;
    auto result = std::make_shared<Image>(Size(source->getWidth() * 2, source->getHeight() * 2));
    scale2xInto(source, result, 0, 0, source->getWidth(), source->getHeight(), 0, 0);
    return result;
}
}
