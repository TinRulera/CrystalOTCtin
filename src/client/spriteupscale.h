#pragma once

#include <framework/graphics/image.h>
#include <algorithm>
#include <cstring>
#include <vector>
#ifdef OTC_USE_XBRZ
#include <xbrz.h>
#endif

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
inline bool hdScaleInto(const ImagePtr& source, const ImagePtr& result, int sx, int sy, int w, int h, int dx, int dy)
{
#ifdef OTC_USE_XBRZ
    if (!source || !result || source->getBpp() != 4 || result->getBpp() != 4 || w <= 0 || h <= 0 ||
        sx < 0 || sy < 0 || dx < 0 || dy < 0 || sx + w > source->getWidth() || sy + h > source->getHeight() ||
        dx + w * 2 > result->getWidth() || dy + h * 2 > result->getHeight())
        return false;
    std::vector<uint32_t> input(static_cast<size_t>(w) * h);
    std::vector<uint32_t> output(input.size() * 4);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const auto p = source->getPixel(sx + x, sy + y);
            input[y * w + x] = (uint32_t(p[3]) << 24) | (uint32_t(p[0]) << 16) | (uint32_t(p[1]) << 8) | uint32_t(p[2]);
        }
    xbrz::scale(2, input.data(), output.data(), w, h, xbrz::ColorFormat::ARGB_UNBUFFERED);
    for (int y = 0; y < h * 2; ++y)
        for (int x = 0; x < w * 2; ++x) {
            const uint32_t p = output[y * w * 2 + x];
            const uint8_t rgba[] = {uint8_t(p >> 16), uint8_t(p >> 8), uint8_t(p), uint8_t(p >> 24)};
            result->setPixel(dx + x, dy + y, rgba);
            if (rgba[3] != 255)
                result->setTransparentPixel(true);
        }
    return true;
#else
    return scale2xInto(source, result, sx, sy, w, h, dx, dy);
#endif
}

}
