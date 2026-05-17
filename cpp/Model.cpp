#include "Model.h"
#include <cmath>
#include <algorithm>

const int Model::dx[4] = {-1, 0, 1, 0};
const int Model::dy[4] = {0, 1, 0, -1};
const int Model::opposite[4] = {2, 3, 0, 1};

Model::Model(int width, int height, int N, bool periodic, Heuristic heuristic)
    : MX(width), MY(height), N(N), periodic(periodic), heuristic(heuristic) {}

void Model::Init() {
    wave.resize(MX * MY);
    compatible.resize(MX * MY);
    for (int i = 0; i < MX * MY; i++) {
        wave[i].resize(T, true);
        compatible[i].resize(T);
        for (int t = 0; t < T; t++) {
            compatible[i][t].resize(4);
        }
    }
    distribution.resize(T);
    observed.resize(MX * MY, -1);
    
    weightLogWeights.resize(T);
    sumOfWeights = 0;
    sumOfWeightLogWeights = 0;
    
    for (int t = 0; t < T; t++) {
        weightLogWeights[t] = weights[t] * log(weights[t]);
        sumOfWeights += weights[t];
        sumOfWeightLogWeights += weightLogWeights[t];
    }
    
    startingEntropy = log(sumOfWeights) - sumOfWeightLogWeights / sumOfWeights;
    
    sumsOfOnes.resize(MX * MY);
    sumsOfWeights.resize(MX * MY);
    sumsOfWeightLogWeights.resize(MX * MY);
    entropies.resize(MX * MY);
    
    stack.resize(wave.size() * T);
    stacksize = 0;
}

bool Model::Run(int seed, int limit) {
    if (wave.empty()) Init();
    
    Clear();
    std::mt19937 rng(seed);
    
    for (int l = 0; l < limit || limit < 0; l++) {
        int node = NextUnobservedNode(rng);
        if (node >= 0) {
            Observe(node, rng);
            bool success = Propagate();
            if (!success) return false;
        } else {
            for (int i = 0; i < wave.size(); i++) {
                for (int t = 0; t < T; t++) {
                    if (wave[i][t]) {
                        observed[i] = t;
                        break;
                    }
                }
            }
            return true;
        }
    }
    return true;
}

int Model::NextUnobservedNode(std::mt19937& rng) {
    if (heuristic == Heuristic::Scanline) {
        for (int i = observedSoFar; i < (int)wave.size(); i++) {
            if (!periodic && (i % MX + N > MX || i / MX + N > MY)) continue;
            if (sumsOfOnes[i] > 1) {
                observedSoFar = i + 1;
                return i;
            }
        }
        return -1;
    }
    
    double min = 1e4;
    int argmin = -1;
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    
    for (int i = 0; i < (int)wave.size(); i++) {
        if (!periodic && (i % MX + N > MX || i / MX + N > MY)) continue;
        int remainingValues = sumsOfOnes[i];
        double entropy = (heuristic == Heuristic::Entropy) ? entropies[i] : (double)remainingValues;
        
        if (remainingValues > 1 && entropy <= min) {
            double noise = 1e-6 * dist(rng);
            if (entropy + noise < min) {
                min = entropy + noise;
                argmin = i;
            }
        }
    }
    return argmin;
}

void Model::Observe(int node, std::mt19937& rng) {
    auto& w = wave[node];
    for (int t = 0; t < T; t++) {
        distribution[t] = w[t] ? weights[t] : 0.0;
    }
    
    double sum = 0;
    for (int t = 0; t < T; t++) sum += distribution[t];
    std::uniform_real_distribution<double> dist(0.0, sum);
    double threshold = dist(rng);
    
    double partialSum = 0;
    int r = 0;
    for (int t = 0; t < T; t++) {
        partialSum += distribution[t];
        if (partialSum >= threshold) {
            r = t;
            break;
        }
    }
    
    for (int t = 0; t < T; t++) {
        if (w[t] != (t == r)) {
            Ban(node, t);
        }
    }
}

bool Model::Propagate() {
    while (stacksize > 0) {
        auto [i1, t1] = stack[stacksize - 1];
        stacksize--;
        
        int x1 = i1 % MX;
        int y1 = i1 / MX;
        
        for (int d = 0; d < 4; d++) {
            int x2 = x1 + dx[d];
            int y2 = y1 + dy[d];
            
            if (!periodic && (x2 < 0 || y2 < 0 || x2 + N > MX || y2 + N > MY)) continue;
            
            if (x2 < 0) x2 += MX;
            else if (x2 >= MX) x2 -= MX;
            if (y2 < 0) y2 += MY;
            else if (y2 >= MY) y2 -= MY;
            
            int i2 = x2 + y2 * MX;
            auto& p = propagator[d][t1];
            auto& compat = compatible[i2];
            
            for (int l = 0; l < (int)p.size(); l++) {
                int t2 = p[l];
                auto& comp = compat[t2];
                
                comp[d]--;
                if (comp[d] == 0) {
                    Ban(i2, t2);
                }
            }
        }
    }
    return sumsOfOnes[0] > 0;
}

void Model::Ban(int i, int t) {
    wave[i][t] = false;
    
    auto& comp = compatible[i][t];
    for (int d = 0; d < 4; d++) comp[d] = 0;
    stack[stacksize] = {i, t};
    stacksize++;
    
    sumsOfOnes[i] -= 1;
    sumsOfWeights[i] -= weights[t];
    sumsOfWeightLogWeights[i] -= weightLogWeights[t];
    
    double sum = sumsOfWeights[i];
    entropies[i] = log(sum) - sumsOfWeightLogWeights[i] / sum;
}

void Model::Clear() {
    for (int i = 0; i < (int)wave.size(); i++) {
        for (int t = 0; t < T; t++) {
            wave[i][t] = true;
            for (int d = 0; d < 4; d++) {
                compatible[i][t][d] = propagator[opposite[d]][t].size();
            }
        }
        
        sumsOfOnes[i] = (int)weights.size();
        sumsOfWeights[i] = sumOfWeights;
        sumsOfWeightLogWeights[i] = sumOfWeightLogWeights;
        entropies[i] = startingEntropy;
        observed[i] = -1;
    }
    observedSoFar = 0;
    
    for (int y = 0; y < MY; y++) {
        for (int x = 0; x < MX; x++) {
            if (!periodic && (x + N > MX || y + N > MY)) continue;
            
            int i = x + y * MX;
            for (int t = 0; t < T; t++) {
                bool noNeighborsRight = (periodic || x < MX - N) && propagator[2][t].empty();
                bool noNeighborsTop = (periodic || y > 0) && propagator[3][t].empty();
                bool noNeighborsLeft = (periodic || x > 0) && propagator[0][t].empty();
                bool noNeighborsBottom = (periodic || y < MY - N) && propagator[1][t].empty();
                
                if (noNeighborsRight || noNeighborsTop || noNeighborsLeft || noNeighborsBottom) {
                    Ban(i, t);
                }
            }
        }
    }
    
    if (ground) {
        for (int x = 0; x < MX; x++) {
            int bottom = x + (MY - 1) * MX;
            for (int t = 0; t < T - 1; t++) {
                if (wave[bottom][t]) Ban(bottom, t);
            }
            for (int y = 0; y < MY - 1; y++) {
                int i = x + y * MX;
                if (wave[i][T - 1]) Ban(i, T - 1);
            }
        }
    }
    
    if (stacksize > 0) Propagate();
}
