#include "SimpleTiledModel.h"
#include "BitmapHelper.h"
#include "tinyxml2.h"
#include <algorithm>
#include <sstream>

SimpleTiledModel::SimpleTiledModel(const std::string& name, const std::string& subsetName, int width, int height,
                                   bool periodic, bool blackBackground, Heuristic heuristic)
    : Model(width, height, 1, periodic, heuristic), blackBackground(blackBackground) {
    
    tinyxml2::XMLDocument doc;
    doc.LoadFile(("tilesets/" + name + ".xml").c_str());
    
    auto xroot = doc.FirstChildElement("tileset");
    bool unique = false;
    if (auto attr = xroot->FindAttribute("unique")) {
        unique = attr->BoolValue();
    }
    
    std::vector<std::string> subset;
    if (!subsetName.empty()) {
        auto xsubsets = xroot->FirstChildElement("subsets");
        if (xsubsets) {
            for (auto xsubset = xsubsets->FirstChildElement("subset"); xsubset; xsubset = xsubset->NextSiblingElement("subset")) {
                if (auto nameAttr = xsubset->FindAttribute("name")) {
                    if (nameAttr->Value() == subsetName) {
                        for (auto xtile = xsubset->FirstChildElement("tile"); xtile; xtile = xtile->NextSiblingElement("tile")) {
                            if (auto tileName = xtile->FindAttribute("name")) {
                                subset.push_back(tileName->Value());
                            }
                        }
                    }
                }
            }
        }
    }
    
    auto tile = [&](auto f, int size) {
        std::vector<int> result(size * size);
        for (int y = 0; y < size; y++) {
            for (int x = 0; x < size; x++) {
                result[x + y * size] = f(x, y);
            }
        }
        return result;
    };
    
    auto rotate = [&](const std::vector<int>& array, int size) {
        return tile([&](int x, int y) { return array[size - 1 - y + x * size]; }, size);
    };
    
    auto reflect = [&](const std::vector<int>& array, int size) {
        return tile([&](int x, int y) { return array[size - 1 - x + y * size]; }, size);
    };
    
    tiles.clear();
    tilenames.clear();
    std::vector<double> weightList;
    std::vector<std::vector<int>> action;
    std::unordered_map<std::string, int> firstOccurrence;
    
    for (auto xtile = xroot->FirstChildElement("tiles")->FirstChildElement("tile"); xtile; xtile = xtile->NextSiblingElement("tile")) {
        std::string tilename = xtile->FindAttribute("name")->Value();
        
        if (!subset.empty() && std::find(subset.begin(), subset.end(), tilename) == subset.end()) {
            continue;
        }
        
        char sym = 'X';
        if (auto symAttr = xtile->FindAttribute("symmetry")) {
            sym = symAttr->Value()[0];
        }
        
        int cardinality;
        std::function<int(int)> a, b;
        
        if (sym == 'L') {
            cardinality = 4;
            a = [](int i) { return (i + 1) % 4; };
            b = [](int i) { return i % 2 == 0 ? i + 1 : i - 1; };
        } else if (sym == 'T') {
            cardinality = 4;
            a = [](int i) { return (i + 1) % 4; };
            b = [](int i) { return i % 2 == 0 ? i : 4 - i; };
        } else if (sym == 'I') {
            cardinality = 2;
            a = [](int i) { return 1 - i; };
            b = [](int i) { return i; };
        } else if (sym == '\\') {
            cardinality = 2;
            a = [](int i) { return 1 - i; };
            b = [](int i) { return 1 - i; };
        } else if (sym == 'F') {
            cardinality = 8;
            a = [](int i) { return i < 4 ? (i + 1) % 4 : 4 + (i - 1) % 4; };
            b = [](int i) { return i < 4 ? i + 4 : i - 4; };
        } else {
            cardinality = 1;
            a = [](int i) { return i; };
            b = [](int i) { return i; };
        }
        
        T = (int)action.size();
        firstOccurrence[tilename] = T;
        
        std::vector<std::vector<int>> map(cardinality, std::vector<int>(8));
        for (int t = 0; t < cardinality; t++) {
            map[t][0] = t;
            map[t][1] = a(t);
            map[t][2] = a(a(t));
            map[t][3] = a(a(a(t)));
            map[t][4] = b(t);
            map[t][5] = b(a(t));
            map[t][6] = b(a(a(t)));
            map[t][7] = b(a(a(a(t))));
            
            for (int s = 0; s < 8; s++) {
                map[t][s] += T;
            }
            
            action.push_back(map[t]);
        }
        
        if (unique) {
            for (int t = 0; t < cardinality; t++) {
                int size;
                auto bitmap = BitmapHelper::LoadBitmap("tilesets/" + name + "/" + tilename + " " + std::to_string(t) + ".png", size, size);
                tiles.push_back(bitmap);
                tilenames.push_back(tilename + " " + std::to_string(t));
                tilesize = size;
            }
        } else {
            int size;
            auto bitmap = BitmapHelper::LoadBitmap("tilesets/" + name + "/" + tilename + ".png", size, size);
            tiles.push_back(bitmap);
            tilenames.push_back(tilename + " 0");
            tilesize = size;
            
            for (int t = 1; t < cardinality; t++) {
                if (t <= 3) {
                    tiles.push_back(rotate(tiles[T + t - 1], tilesize));
                }
                if (t >= 4) {
                    tiles.push_back(reflect(tiles[T + t - 4], tilesize));
                }
                tilenames.push_back(tilename + " " + std::to_string(t));
            }
        }
        
        double weight = 1.0;
        if (auto weightAttr = xtile->FindAttribute("weight")) {
            weight = weightAttr->DoubleValue();
        }
        for (int t = 0; t < cardinality; t++) {
            weightList.push_back(weight);
        }
    }
    
    T = (int)action.size();
    weights = weightList;
    
    propagator.resize(4);
    std::vector<std::vector<std::vector<bool>>> densePropagator(4, std::vector<std::vector<bool>>(T, std::vector<bool>(T, false)));
    
    for (int d = 0; d < 4; d++) {
        propagator[d].resize(T);
    }
    
    for (auto xneighbor = xroot->FirstChildElement("neighbors")->FirstChildElement("neighbor"); xneighbor; xneighbor = xneighbor->NextSiblingElement("neighbor")) {
        std::string leftStr = xneighbor->FindAttribute("left")->Value();
        std::string rightStr = xneighbor->FindAttribute("right")->Value();
        
        std::vector<std::string> left, right;
        std::stringstream ls(leftStr), rs(rightStr);
        std::string token;
        while (ls >> token) left.push_back(token);
        while (rs >> token) right.push_back(token);
        
        if (!subset.empty()) {
            if (std::find(subset.begin(), subset.end(), left[0]) == subset.end() ||
                std::find(subset.begin(), subset.end(), right[0]) == subset.end()) {
                continue;
            }
        }
        
        int idx = left.size() == 1 ? 0 : std::stoi(left[1]);
        int L = action[firstOccurrence[left[0]]][idx];
        int D = action[L][1];
        
        idx = right.size() == 1 ? 0 : std::stoi(right[1]);
        int R = action[firstOccurrence[right[0]]][idx];
        int U = action[R][1];
        
        densePropagator[0][R][L] = true;
        densePropagator[0][action[R][6]][action[L][6]] = true;
        densePropagator[0][action[L][4]][action[R][4]] = true;
        densePropagator[0][action[L][2]][action[R][2]] = true;
        
        densePropagator[1][U][D] = true;
        densePropagator[1][action[D][6]][action[U][6]] = true;
        densePropagator[1][action[U][4]][action[D][4]] = true;
        densePropagator[1][action[D][2]][action[U][2]] = true;
    }
    
    for (int t2 = 0; t2 < T; t2++) {
        for (int t1 = 0; t1 < T; t1++) {
            densePropagator[2][t2][t1] = densePropagator[0][t1][t2];
            densePropagator[3][t2][t1] = densePropagator[1][t1][t2];
        }
    }
    
    for (int d = 0; d < 4; d++) {
        for (int t1 = 0; t1 < T; t1++) {
            std::vector<int> sp;
            for (int t2 = 0; t2 < T; t2++) {
                if (densePropagator[d][t1][t2]) {
                    sp.push_back(t2);
                }
            }
            propagator[d][t1] = sp;
        }
    }
}

void SimpleTiledModel::Save(const std::string& filename) {
    std::vector<int> bitmapData(MX * MY * tilesize * tilesize);
    
    if (observed[0] >= 0) {
        for (int x = 0; x < MX; x++) {
            for (int y = 0; y < MY; y++) {
                auto& tile = tiles[observed[x + y * MX]];
                for (int dy = 0; dy < tilesize; dy++) {
                    for (int dx = 0; dx < tilesize; dx++) {
                        bitmapData[x * tilesize + dx + (y * tilesize + dy) * MX * tilesize] = tile[dx + dy * tilesize];
                    }
                }
            }
        }
    } else {
        for (int i = 0; i < (int)wave.size(); i++) {
            int x = i % MX, y = i / MX;
            
            if (blackBackground && sumsOfOnes[i] == T) {
                for (int yt = 0; yt < tilesize; yt++) {
                    for (int xt = 0; xt < tilesize; xt++) {
                        bitmapData[x * tilesize + xt + (y * tilesize + yt) * MX * tilesize] = 255 << 24;
                    }
                }
            } else {
                auto& w = wave[i];
                double normalization = 1.0 / sumsOfWeights[i];
                
                for (int yt = 0; yt < tilesize; yt++) {
                    for (int xt = 0; xt < tilesize; xt++) {
                        int idi = x * tilesize + xt + (y * tilesize + yt) * MX * tilesize;
                        double r = 0, g = 0, b = 0;
                        
                        for (int t = 0; t < T; t++) {
                            if (w[t]) {
                                int argb = tiles[t][xt + yt * tilesize];
                                r += ((argb >> 16) & 0xff) * weights[t] * normalization;
                                g += ((argb >> 8) & 0xff) * weights[t] * normalization;
                                b += (argb & 0xff) * weights[t] * normalization;
                            }
                        }
                        
                        bitmapData[idi] = 0xff000000 | ((int)r << 16) | ((int)g << 8) | (int)b;
                    }
                }
            }
        }
    }
    
    BitmapHelper::SaveBitmap(bitmapData, MX * tilesize, MY * tilesize, filename);
}

std::string SimpleTiledModel::TextOutput() {
    std::stringstream ss;
    for (int y = 0; y < MY; y++) {
        for (int x = 0; x < MX; x++) {
            ss << tilenames[observed[x + y * MX]] << ", ";
        }
        ss << "\n";
    }
    return ss.str();
}
