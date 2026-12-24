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
    // Reuse scratch storage on each loader thread, without sharing mutable buffers.
    thread_local std::vector<uint32_t> input;
    thread_local std::vector<uint32_t> output;
    input.resize(static_cast<size_t>(w) * h);
    output.resize(input.size() * 4);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const auto p = source->getPixel(sx + x, sy + y);
            input[y * w + x] = (uint32_t(p[3]) << 24) | (uint32_t(p[0]) << 16) | (uint32_t(p[1]) << 8) | uint32_t(p[2]);
        }
    xbrz::scale(2, input.data(), output.data(), w, h, xbrz::ColorFormat::ARGB_UNBUFFERED);
    bool transparent = false;
    for (int y = 0; y < h * 2; ++y)
        for (int x = 0; x < w * 2; ++x) {
            const uint32_t p = output[y * w * 2 + x];
            const uint8_t rgba[] = {uint8_t(p >> 16), uint8_t(p >> 8), uint8_t(p), uint8_t(p >> 24)};
            result->setPixel(dx + x, dy + y, rgba);
            transparent |= rgba[3] != 255;
        }
    if (transparent)
        result->setTransparentPixel(true);
    return true;
#else
    return scale2xInto(source, result, sx, sy, w, h, dx, dy);
#endif
}

inline bool scale4xInto(const ImagePtr& source, const ImagePtr& result, int sx, int sy, int w, int h, int dx, int dy)
{
    if (w <= 0 || h <= 0) return false;
    thread_local ImagePtr intermediate;
    const Size scratchSize(w * 2, h * 2);
    if (!intermediate || intermediate->getSize() != scratchSize)
        intermediate = std::make_shared<Image>(scratchSize);
    intermediate->setTransparentPixel(false);
    return scale2xInto(source, intermediate, sx, sy, w, h, 0, 0) &&
           scale2xInto(intermediate, result, 0, 0, w * 2, h * 2, dx, dy);
}

inline bool hdScale4xInto(const ImagePtr& source, const ImagePtr& result, int sx, int sy, int w, int h, int dx, int dy)
{
#ifdef OTC_USE_XBRZ
    if (!source || !result || source->getBpp() != 4 || result->getBpp() != 4 || w <= 0 || h <= 0 ||
        sx < 0 || sy < 0 || dx < 0 || dy < 0 || sx + w > source->getWidth() || sy + h > source->getHeight() ||
        dx + w * 4 > result->getWidth() || dy + h * 4 > result->getHeight()) return false;
    thread_local std::vector<uint32_t> input, output;
    input.resize(static_cast<size_t>(w) * h);
    output.resize(input.size() * 16);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const auto p = source->getPixel(sx + x, sy + y);
            input[y * w + x] = (uint32_t(p[3]) << 24) | (uint32_t(p[0]) << 16) | (uint32_t(p[1]) << 8) | uint32_t(p[2]);
        }
    xbrz::scale(4, input.data(), output.data(), w, h, xbrz::ColorFormat::ARGB_UNBUFFERED);
    for (int y = 0; y < h * 4; ++y)
        for (int x = 0; x < w * 4; ++x) {
            const uint32_t p = output[y * w * 4 + x];
            const uint8_t rgba[] = {uint8_t(p >> 16), uint8_t(p >> 8), uint8_t(p), uint8_t(p >> 24)};
            result->setPixel(dx + x, dy + y, rgba);
            if (rgba[3] != 255) result->setTransparentPixel(true);
        }
    return true;
#else
    return scale4xInto(source, result, sx, sy, w, h, dx, dy);
#endif
}

// xBRZ supports 4x and 2x individually. Keep the second pass inside one frame.
inline bool scaleFrameInto(const ImagePtr& source, const ImagePtr& result, int sx, int sy,
                           int w, int h, int dx, int dy, int factor, bool mask)
{
    const auto first = mask ? scale4xInto : hdScale4xInto;
    if (factor == 4)
        return first(source, result, sx, sy, w, h, dx, dy);
    if (factor != 8 || w <= 0 || h <= 0 || !result || w > result->getWidth() / 8 || h > result->getHeight() / 8)
        return false;
    thread_local ImagePtr intermediate;
    const Size scratchSize(w * 4, h * 4);
    if (!intermediate || intermediate->getSize() != scratchSize)
        intermediate = std::make_shared<Image>(scratchSize);
    intermediate->setTransparentPixel(false);
    const auto second = mask ? scale2xInto : hdScaleInto;
    return first(source, intermediate, sx, sy, w, h, 0, 0) &&
           second(intermediate, result, 0, 0, w * 4, h * 4, dx, dy);
}

 // Local luminance enhancement, confined to a single upscaled frame.
 // Preserve alpha and avoid sharpening across transparent silhouettes.
inline void remasterFrame(const ImagePtr& image, int x0, int y0, int w, int h, int strength = 75)
{
    if (!image || image->getBpp() != 4 || w < 3 || h < 3 ||
        x0 < 0 || y0 < 0 || x0 + w > image->getWidth() || y0 + h > image->getHeight())
        return;
    strength = std::clamp(strength, 0, 150);
    if (strength == 0)
        return;
    thread_local std::vector<uint8_t> luminance;
    luminance.resize(static_cast<size_t>(w) * h);
    const int stride = image->getWidth() * 4;
    auto* const start = image->getPixel(x0, y0);
    for (int y = 0; y < h; ++y) {
        const auto* p = start + y * stride;
        for (int x = 0; x < w; ++x, p += 4)
            luminance[y * w + x] = (54 * p[0] + 183 * p[1] + 19 * p[2]) / 256;
    }
    for (int y = 1; y < h - 1; ++y)
        for (int x = 1; x < w - 1; ++x) {
            auto* p = start + y * stride + x * 4;
            if (p[3] != 255 || p[-1] != 255 || p[7] != 255 ||
                p[3 - stride] != 255 || p[3 + stride] != 255)
                continue;
            const auto k = y * w + x;
            const int average = (luminance[k-1] + luminance[k+1] + luminance[k-w] + luminance[k+w]) / 4;
            const int delta = std::clamp((luminance[k] - average) * strength / 100, -18, 18);
            for (int channel = 0; channel < 3; ++channel)
                p[channel] = static_cast<uint8_t>(std::clamp(int(p[channel]) + delta, 0, 255));
        }
}

}
