#pragma once
#include "BlockMap.h"
#include "CarverManager.h"
#include "LRUCache.h"
#include <string>
#include <vector>
#include <fstream>
#include <cstdint>
#include <memory>

class RecoveryEngine {
public:
    RecoveryEngine(const std::string& imagePath, uint32_t blockSize);
    ~RecoveryEngine();

    bool init();
    void runScan();

    bool readBlock(uint64_t blockIndex, std::vector<uint8_t>& buffer);
    bool readBlocksFromDisk(uint64_t startBlock, size_t numBlocks, std::vector<uint8_t>& buffer);

    // Get total blocks
    uint64_t getTotalBlocks() const { return m_totalBlocks; }

    uint32_t getBlockSize() const { return m_blockSize; }

private:
    void step1ContiguousScan();
    void step2FragmentedScan();
    uint32_t autoDetectBlockSize(uint64_t fileSize);

    std::string m_imagePath;
    uint32_t m_blockSize;
    uint64_t m_totalBlocks;
    std::ifstream m_fileStream;

#ifdef _WIN32
    void* m_win32Handle = nullptr;
#endif

    std::unique_ptr<BlockMap> m_blockMap;
    CarverManager m_carverManager;
    std::unique_ptr<LRUCache> m_cache;
};
