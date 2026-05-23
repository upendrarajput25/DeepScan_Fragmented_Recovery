#pragma once
#include <vector>
#include <cstdint>
#include <mutex>
#include <algorithm>
#include <stdexcept>

class FreeBlockList {
public:
    void addExtent(uint64_t startBlock, uint64_t count) {
        if (count == 0) return;
        m_extents.push_back({startBlock, count});
        m_totalFreeBlocks += count;
        m_cumulativeSizes.push_back(m_totalFreeBlocks);
    }
    
    size_t size() const { return m_totalFreeBlocks; }
    
    uint64_t operator[](size_t index) const {
        if (index >= m_totalFreeBlocks) throw std::out_of_range("FreeBlockList index out of bounds");
        
        // Binary search to find the extent
        auto it = std::upper_bound(m_cumulativeSizes.begin(), m_cumulativeSizes.end(), index);
        size_t extentIdx = std::distance(m_cumulativeSizes.begin(), it);
        
        uint64_t indexInExtent = index - (extentIdx == 0 ? 0 : m_cumulativeSizes[extentIdx - 1]);
        return m_extents[extentIdx].first + indexInExtent;
    }

    int64_t getIndex(uint64_t offset) const {
        auto it = std::upper_bound(m_extents.begin(), m_extents.end(), offset, 
            [](uint64_t val, const std::pair<uint64_t, uint64_t>& extent) {
                return val < extent.first;
            });
            
        if (it == m_extents.begin()) return -1;
        --it;
        
        uint64_t extentStart = it->first;
        uint64_t extentCount = it->second;
        if (offset >= extentStart && offset < extentStart + extentCount) {
            size_t extentIdx = std::distance(m_extents.begin(), it);
            uint64_t baseIndex = (extentIdx == 0) ? 0 : m_cumulativeSizes[extentIdx - 1];
            return baseIndex + (offset - extentStart);
        }
        return -1;
    }

private:
    std::vector<std::pair<uint64_t, uint64_t>> m_extents;
    std::vector<uint64_t> m_cumulativeSizes;
    uint64_t m_totalFreeBlocks = 0;
};

class BlockMap {
public:
    BlockMap(uint64_t totalBlocks);

    // Mark blocks as allocated (recovered as contiguous file)
    void markAllocated(uint64_t startBlock, uint64_t count);

    // Check if a block is free
    bool isFree(uint64_t blockIndex) const;

    // Get a highly optimized list of all free block indices
    FreeBlockList getFreeBlocks() const;

    uint64_t getTotalBlocks() const { return m_totalBlocks; }

    // Mutex for thread-safe access
    std::mutex& getMutex() { return m_mutex; }
    
    // Thread-safe allocation of multiple blocks. Returns true if all were free and are now allocated.
    bool markAllocatedIfFree(const std::vector<uint64_t>& blocks);

private:
    uint64_t m_totalBlocks;
    std::vector<bool> m_map; // true = allocated, false = free
    mutable std::mutex m_mutex;
};
