#pragma once

#include <algorithm>

namespace hd {
    // Keep an extra sample for small icons. Larger previews follow the output.
    inline int previewScale(int side, int output, int limit)
    {
        if (side <= 0 || limit < side)
            return 1;
        return std::min({ std::max(2, 1 + (std::max(1, output) - 1) / side), 8, limit / side });
    }

    inline int mapScale(int width, int height, int columns, int rows, int tile)
    {
        if (columns <= 0 || rows <= 0 || tile <= 0)
            return 2;
        return width > columns * tile * 2 || height > rows * tile * 2 ? 4 : 2;
    }
}
