#include "BlockMap.h"

BlockMap::BlockMap(uint64_t totalBlocks) : m_totalBlocks(totalBlocks) {
    m_map.resize(totalBlocks, false);
}

void BlockMap::markAllocated(uint64_t startBlock, uint64_t count) {
    std::lock_guard<std::mutex> lock(m_mutex);
    for (uint64_t i = 0; i < count; ++i) {
        if (startBlock + i < m_totalBlocks) {
            m_map[startBlock + i] = true;
        }
    }
}

bool BlockMap::isFree(uint64_t blockIndex) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (blockIndex >= m_totalBlocks) return false;
    return !m_map[blockIndex];
}

FreeBlockList BlockMap::getFreeBlocks() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    FreeBlockList freeBlocks;
    uint64_t currentExtentStart = 0;
    uint64_t currentExtentCount = 0;
    
    for (uint64_t i = 0; i < m_totalBlocks; ++i) {
        if (!m_map[i]) {
            if (currentExtentCount == 0) {
                currentExtentStart = i;
            }
            currentExtentCount++;
        } else {
            if (currentExtentCount > 0) {
                freeBlocks.addExtent(currentExtentStart, currentExtentCount);
                currentExtentCount = 0;
            }
        }
    }
    
    // Add the final extent if the disk ends with free space
    if (currentExtentCount > 0) {
        freeBlocks.addExtent(currentExtentStart, currentExtentCount);
    }
    
    return freeBlocks;
}

bool BlockMap::markAllocatedIfFree(const std::vector<uint64_t>& blocks) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    // First, verify all are free
    for (uint64_t blockId : blocks) {
        if (blockId >= m_totalBlocks || m_map[blockId]) {
            return false; // Collision! Another thread stole a block.
        }
    }
    
    // All free, safe to allocate
    for (uint64_t blockId : blocks) {
        m_map[blockId] = true;
    }
    
    return true;
}
