#pragma once

#include <vector>
#include <string>
#include <random>

enum class Heuristic { Entropy, MRV, Scanline };

class Model {
protected:
    std::vector<std::vector<bool>> wave;
    std::vector<std::vector<std::vector<int>>> propagator;
    std::vector<std::vector<std::vector<int>>> compatible;
    std::vector<int> observed;
    
    std::vector<std::pair<int, int>> stack;
    int stacksize, observedSoFar;
    
    int MX, MY, T, N;
    bool periodic, ground;
    
    std::vector<double> weights;
    std::vector<double> weightLogWeights, distribution;
    
    std::vector<int> sumsOfOnes;
    double sumOfWeights, sumOfWeightLogWeights, startingEntropy;
    std::vector<double> sumsOfWeights, sumsOfWeightLogWeights, entropies;
    
    Heuristic heuristic;
    
    void Init();
    int NextUnobservedNode(std::mt19937& rng);
    void Observe(int node, std::mt19937& rng);
    bool Propagate();
    void Ban(int i, int t);
    void Clear();
    
public:
    Model(int width, int height, int N, bool periodic, Heuristic heuristic);
    virtual ~Model() = default;
    
    bool Run(int seed, int limit);
    virtual void Save(const std::string& filename) = 0;
    
    static const int dx[4];
    static const int dy[4];
    static const int opposite[4];
};
