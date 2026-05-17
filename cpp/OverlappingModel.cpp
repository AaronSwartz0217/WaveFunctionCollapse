#include "OverlappingModel.h"
#include "BitmapHelper.h"
#include <algorithm>
#include <unordered_map>

OverlappingModel::OverlappingModel(const std::string& name, int N, int width, int height,
                                   bool periodicInput, bool periodic, int symmetry, bool ground, Heuristic heuristic)
    : Model(width, height, N, periodic, heuristic) {
    
    int SX, SY;
    auto bitmap = BitmapHelper::LoadBitmap("samples/" + name + ".png", SX, SY);
    
    std::vector<uint8_t> sample(bitmap.size());
    colors.clear();
    
    for (size_t i = 0; i < sample.size(); i++) {
        int color = bitmap[i];
        auto it = std::find(colors.begin(), colors.end(), color);
        if (it == colors.end()) {
            colors.push_back(color);
            sample[i] = (uint8_t)(colors.size() - 1);
        } else {
            sample[i] = (uint8_t)(it - colors.begin());
        }
    }
    
    auto pattern = [&](auto f) {
        std::vector<uint8_t> result(N * N);
        for (int y = 0; y < N; y++) {
            for (int x = 0; x < N; x++) {
                result[x + y * N] = f(x, y);
            }
        }
        return result;
    };
    
    auto rotate = [&](const std::vector<uint8_t>& p) {
        return pattern([&](int x, int y) { return p[N - 1 - y + x * N]; });
    };
    
    auto reflect = [&](const std::vector<uint8_t>& p) {
        return pattern([&](int x, int y) { return p[N - 1 - x + y * N]; });
    };
    
    auto hash = [&](const std::vector<uint8_t>& p) {
        long long result = 0, power = 1;
        int C = (int)colors.size();
        for (int i = 0; i < (int)p.size(); i++) {
            result += p[p.size() - 1 - i] * power;
            power *= C;
        }
        return result;
    };
    
    patterns.clear();
    std::unordered_map<long long, int> patternIndices;
    std::vector<double> weightList;
    
    int C = (int)colors.size();
    int xmax = periodicInput ? SX : SX - N + 1;
    int ymax = periodicInput ? SY : SY - N + 1;
    
    for (int y = 0; y < ymax; y++) {
        for (int x = 0; x < xmax; x++) {
            std::vector<std::vector<uint8_t>> ps(8);
            
            ps[0] = pattern([&](int dx, int dy) {
                return sample[(x + dx) % SX + (y + dy) % SY * SX];
            });
            ps[1] = reflect(ps[0]);
            ps[2] = rotate(ps[0]);
            ps[3] = reflect(ps[2]);
            ps[4] = rotate(ps[2]);
            ps[5] = reflect(ps[4]);
            ps[6] = rotate(ps[4]);
            ps[7] = reflect(ps[6]);
            
            for (int k = 0; k < symmetry; k++) {
                auto& p = ps[k];
                long long h = hash(p);
                auto it = patternIndices.find(h);
                if (it != patternIndices.end()) {
                    weightList[it->second] += 1;
                } else {
                    patternIndices[h] = (int)weightList.size();
                    weightList.push_back(1.0);
                    patterns.push_back(p);
                }
            }
        }
    }
    
    weights = weightList;
    T = (int)weights.size();
    this->ground = ground;
    
    auto agrees = [&](const std::vector<uint8_t>& p1, const std::vector<uint8_t>& p2, int dx, int dy) {
        int xmin = dx < 0 ? 0 : dx, xmax = dx < 0 ? dx + N : N;
        int ymin = dy < 0 ? 0 : dy, ymax = dy < 0 ? dy + N : N;
        for (int y = ymin; y < ymax; y++) {
            for (int x = xmin; x < xmax; x++) {
                if (p1[x + N * y] != p2[x - dx + N * (y - dy)]) {
                    return false;
                }
            }
        }
        return true;
    };
    
    propagator.resize(4);
    for (int d = 0; d < 4; d++) {
        propagator[d].resize(T);
        for (int t = 0; t < T; t++) {
            std::vector<int> list;
            for (int t2 = 0; t2 < T; t2++) {
                if (agrees(patterns[t], patterns[t2], dx[d], dy[d])) {
                    list.push_back(t2);
                }
            }
            propagator[d][t] = list;
        }
    }
}

void OverlappingModel::Save(const std::string& filename) {
    std::vector<int> bitmap(MX * MY);
    
    if (observed[0] >= 0) {
        for (int y = 0; y < MY; y++) {
            int dy = y < MY - N + 1 ? 0 : N - 1;
            for (int x = 0; x < MX; x++) {
                int dx = x < MX - N + 1 ? 0 : N - 1;
                bitmap[x + y * MX] = colors[patterns[observed[x - dx + (y - dy) * MX]][dx + dy * N]];
            }
        }
    } else {
        for (int i = 0; i < (int)wave.size(); i++) {
            int contributors = 0, r = 0, g = 0, b = 0;
            int x = i % MX, y = i / MX;
            
            for (int dy = 0; dy < N; dy++) {
                for (int dx = 0; dx < N; dx++) {
                    int sx = x - dx;
                    if (sx < 0) sx += MX;
                    int sy = y - dy;
                    if (sy < 0) sy += MY;
                    
                    int s = sx + sy * MX;
                    if (!periodic && (sx + N > MX || sy + N > MY || sx < 0 || sy < 0)) continue;
                    
                    for (int t = 0; t < T; t++) {
                        if (wave[s][t]) {
                            contributors++;
                            int argb = colors[patterns[t][dx + dy * N]];
                            r += (argb >> 16) & 0xff;
                            g += (argb >> 8) & 0xff;
                            b += argb & 0xff;
                        }
                    }
                }
            }
            
            bitmap[i] = 0xff000000 | ((r / contributors) << 16) | ((g / contributors) << 8) | (b / contributors);
        }
    }
    
    BitmapHelper::SaveBitmap(bitmap, MX, MY, filename);
}
