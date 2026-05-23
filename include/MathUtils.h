#pragma once

#include <vector>
#include <cstdint>
#include <array>

class MathUtils {
public:
    // Calculates the Shannon Entropy of a given byte buffer.
    // Returns a value between 0.0 (minimum entropy/zeros) and 8.0 (maximum entropy/random).
    static double calculateEntropy(const std::vector<uint8_t>& data);

    // Generates a 256-bin histogram for a byte buffer
    static void getHistogram(const std::vector<uint8_t>& data, std::array<double, 256>& histogram);

    // Calculates the Cosine Similarity between two histograms. 
    // Returns a value between 0.0 (completely different) and 1.0 (identical).
    static double calculateCosineSimilarity(const std::array<double, 256>& histA, const std::array<double, 256>& histB);

    // Deduces the historical cluster size from a sample of file signature offsets
    static uint32_t calculateHistoricalClusterSize(const std::vector<uint64_t>& offsets);
};
