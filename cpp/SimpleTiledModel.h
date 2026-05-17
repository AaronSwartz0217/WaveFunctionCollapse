#pragma once

#include "Model.h"
#include <vector>
#include <string>

class SimpleTiledModel : public Model {
private:
    std::vector<std::vector<int>> tiles;
    std::vector<std::string> tilenames;
    int tilesize;
    bool blackBackground;
    
public:
    SimpleTiledModel(const std::string& name, const std::string& subsetName, int width, int height,
                     bool periodic, bool blackBackground, Heuristic heuristic);
    
    void Save(const std::string& filename) override;
    std::string TextOutput();
};
