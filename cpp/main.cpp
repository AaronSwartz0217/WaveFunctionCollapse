#include <iostream>
#include <fstream>
#include <sstream>
#include <memory>
#include <random>
#include <filesystem>
#include "Model.h"
#include "OverlappingModel.h"
#include "SimpleTiledModel.h"
#include "tinyxml2.h"

namespace fs = std::filesystem;

int main() {
    auto start = std::chrono::high_resolution_clock::now();
    
    fs::create_directory("output");
    for (const auto& entry : fs::directory_iterator("output")) {
        fs::remove(entry.path());
    }
    
    std::mt19937 random(std::random_device{}());
    
    tinyxml2::XMLDocument doc;
    doc.LoadFile("samples.xml");
    
    auto xroot = doc.FirstChildElement("samples");
    if (!xroot) {
        std::cerr << "ERROR: Could not find samples root element\n";
        return 1;
    }
    
    for (auto xelem = xroot->FirstChildElement(); xelem; xelem = xelem->NextSiblingElement()) {
        std::string name = xelem->FindAttribute("name")->Value();
        std::cout << "< " << name << std::endl;
        
        bool isOverlapping = std::string(xelem->Name()) == "overlapping";
        int size = 48;
        int width = size, height = size;
        bool periodic = false;
        std::string heuristicString = "Entropy";
        
        if (auto attr = xelem->FindAttribute("size")) size = attr->IntValue();
        if (auto attr = xelem->FindAttribute("width")) width = attr->IntValue();
        if (auto attr = xelem->FindAttribute("height")) height = attr->IntValue();
        if (auto attr = xelem->FindAttribute("periodic")) periodic = attr->BoolValue();
        if (auto attr = xelem->FindAttribute("heuristic")) heuristicString = attr->Value();
        
        Heuristic heuristic = Heuristic::Entropy;
        if (heuristicString == "Scanline") heuristic = Heuristic::Scanline;
        else if (heuristicString == "MRV") heuristic = Heuristic::MRV;
        
        std::unique_ptr<Model> model;
        
        if (isOverlapping) {
            int N = 3;
            bool periodicInput = true;
            int symmetry = 8;
            bool ground = false;
            
            if (auto attr = xelem->FindAttribute("N")) N = attr->IntValue();
            if (auto attr = xelem->FindAttribute("periodicInput")) periodicInput = attr->BoolValue();
            if (auto attr = xelem->FindAttribute("symmetry")) symmetry = attr->IntValue();
            if (auto attr = xelem->FindAttribute("ground")) ground = attr->BoolValue();
            
            model = std::make_unique<OverlappingModel>(name, N, width, height, periodicInput, periodic, symmetry, ground, heuristic);
        } else {
            std::string subset;
            bool blackBackground = false;
            
            if (auto attr = xelem->FindAttribute("subset")) subset = attr->Value();
            if (auto attr = xelem->FindAttribute("blackBackground")) blackBackground = attr->BoolValue();
            
            model = std::make_unique<SimpleTiledModel>(name, subset, width, height, periodic, blackBackground, heuristic);
        }
        
        int seedStart = -1;
        if (auto attr = xelem->FindAttribute("seed")) seedStart = attr->IntValue();
        
        int screenshots = 2;
        if (auto attr = xelem->FindAttribute("screenshots")) screenshots = attr->IntValue();
        
        for (int i = 0; i < screenshots; i++) {
            for (int k = 0; k < 10; k++) {
                std::cout << "> ";
                int seed = seedStart < 0 ? random() % 10000 : seedStart + i;
                bool success = model->Run(seed, -1);
                
                if (success) {
                    std::cout << "DONE" << std::endl;
                    model->Save("output/" + name + "-" + std::to_string(seed) + ".png");
                    
                    if (auto stmodel = dynamic_cast<SimpleTiledModel*>(model.get())) {
                        bool textOutput = false;
                        if (auto attr = xelem->FindAttribute("textOutput")) textOutput = attr->BoolValue();
                        if (textOutput) {
                            std::ofstream ofs("output/" + name + "-" + std::to_string(seed) + ".txt");
                            ofs << stmodel->TextOutput();
                        }
                    }
                    break;
                } else {
                    std::cout << "CONTRADICTION" << std::endl;
                }
            }
        }
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "time = " << duration.count() << std::endl;
    
    return 0;
}
