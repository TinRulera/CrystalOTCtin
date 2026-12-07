#pragma once

#include <framework/graphics/image.h>
#include <algorithm>
#include <cstring>

// Scale2x reference fallback, not xBRZ. Operates on individual sprites,
// never across atlas frame boundaries. Exact colors preserve outfit masks.
namespace spriteupscale {
inline ImagePtr scale2x(const ImagePtr& source)
{
    if (!source || source->getBpp() != 4 || source->getWidth() <= 0 || source->getHeight() <= 0)
        return source;
    const int w = source->getWidth(), h = source->getHeight();
    auto result = std::make_shared<Image>(Size(w * 2, h * 2));
    const auto pixel = [&](int x, int y) {
        return source->getPixel(std::clamp(x, 0, w - 1), std::clamp(y, 0, h - 1));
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
                result->setPixel(x * 2 + i % 2, y * 2 + i / 2, samples[i]);
                transparent |= samples[i][3] != 255;
            }
        }
    }
    result->setTransparentPixel(transparent);
    return result;
}
}
