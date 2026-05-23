#pragma once
#include "ICarver.h"
#include <vector>
#include <memory>
#include <cstdint>

class CarverManager {
public:
    CarverManager();
    ~CarverManager() = default;

    // Register all supported carvers
    void registerDefaultCarvers();

    // Find carvers that match the signature in the block
    std::vector<ICarver*> findMatches(const uint8_t* buffer, size_t size) const;

    const std::vector<std::unique_ptr<ICarver>>& getAllCarvers() const { return m_carvers; }

private:
    std::vector<std::unique_ptr<ICarver>> m_carvers;
};
