#pragma once
#include <vector>
#include <cstdint>
#include <functional>
#include <mutex>

class LRUCache {
public:
    // Callback function to read a contiguous chunk of blocks directly from the disk
    // Returns true if at least one block was successfully read.
    // The vector 'outData' should be resized to the actual number of bytes read.
    using ReadDiskFunc = std::function<bool(uint64_t startBlock, size_t numBlocks, std::vector<uint8_t>& outData)>;

    LRUCache(size_t numBuffers, size_t blocksPerBuffer, size_t blockSize);
    
    // Reads a single block. Transparently hits the cache or loads a new buffer via readDisk.
    bool readBlock(uint64_t blockIndex, std::vector<uint8_t>& outBuffer, ReadDiskFunc readDisk);

private:
    struct CacheNode {
        uint64_t startBlock = (uint64_t)-1;
        size_t actualSize = 0; // The actual number of bytes successfully read into this buffer
        std::vector<uint8_t> data;
        uint64_t lastAccessTime = 0;
        bool valid = false;
    };

    std::vector<CacheNode> m_buffers;
    size_t m_blocksPerBuffer;
    size_t m_blockSize;
    uint64_t m_accessCounter;
    std::mutex m_mutex;
};
