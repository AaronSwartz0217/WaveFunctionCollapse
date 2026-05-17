#pragma once

#include <vector>
#include <string>

namespace BitmapHelper {
    std::vector<int> LoadBitmap(const std::string& filename, int& width, int& height);
    void SaveBitmap(const std::vector<int>& data, int width, int height, const std::string& filename);
}
