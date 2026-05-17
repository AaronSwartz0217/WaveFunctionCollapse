#pragma once

#include "Model.h"
#include <vector>
#include <string>
#include <unordered_map>

class OverlappingModel : public Model {
private:
    std::vector<std::vector<uint8_t>> patterns;
    std::vector<int> colors;
    
public:
    OverlappingModel(const std::string& name, int N, int width, int height, 
                     bool periodicInput, bool periodic, int symmetry, bool ground, Heuristic heuristic);
    
    void Save(const std::string& filename) override;
};
