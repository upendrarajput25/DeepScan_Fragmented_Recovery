#include "MathUtils.h"
#include <cmath>
#include <array>

double MathUtils::calculateEntropy(const std::vector<uint8_t>& data) {
    if (data.empty()) return 0.0;

    std::array<size_t, 256> frequencies = {0};
    
    // Count byte frequencies
    for (uint8_t byte : data) {
        frequencies[byte]++;
    }

    double entropy = 0.0;
    double dataSize = static_cast<double>(data.size());

    // Calculate Shannon Entropy
    for (size_t count : frequencies) {
        if (count > 0) {
            double probability = static_cast<double>(count) / dataSize;
            entropy -= probability * std::log2(probability);
        }
    }

    return entropy;
}

void MathUtils::getHistogram(const std::vector<uint8_t>& data, std::array<double, 256>& histogram) {
    histogram.fill(0.0);
    if (data.empty()) return;
    
    for (uint8_t byte : data) {
        histogram[byte] += 1.0;
    }
    
    // Normalize the histogram
    double size = static_cast<double>(data.size());
    for (int i = 0; i < 256; ++i) {
        histogram[i] /= size;
    }
}

double MathUtils::calculateCosineSimilarity(const std::array<double, 256>& histA, const std::array<double, 256>& histB) {
    double dotProduct = 0.0;
    double normA = 0.0;
    double normB = 0.0;
    
    for (int i = 0; i < 256; ++i) {
        dotProduct += histA[i] * histB[i];
        normA += histA[i] * histA[i];
        normB += histB[i] * histB[i];
    }
    
    if (normA == 0.0 || normB == 0.0) return 0.0;
    
    return dotProduct / (std::sqrt(normA) * std::sqrt(normB));
}

uint32_t MathUtils::calculateHistoricalClusterSize(const std::vector<uint64_t>& offsets) {
    if (offsets.size() < 10) return 4096; // Fallback to 4KB if sample size is too small

    // We test common historical cluster sizes from largest to smallest.
    // If a smaller size is used (e.g. 4096), the offsets will naturally also be divisible by 512, 1024, etc.
    // By checking the largest first, we find the true maximum grid size.
    std::vector<uint32_t> candidates = {65536, 32768, 16384, 8192, 4096, 2048, 1024, 512};
    
    for (uint32_t candidate : candidates) {
        int alignedCount = 0;
        for (uint64_t offset : offsets) {
            if (offset % candidate == 0) {
                alignedCount++;
            }
        }
        
        // If 90% or more of the discovered file headers align perfectly to this candidate grid size,
        // it is a statistical near-certainty that this was the original cluster size!
        double alignmentRatio = static_cast<double>(alignedCount) / offsets.size();
        if (alignmentRatio >= 0.90) {
            return candidate;
        }
    }
    
    return 4096; // Fallback
}
