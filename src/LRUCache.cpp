#include "LRUCache.h"
#include <cstring>
#include <algorithm>

LRUCache::LRUCache(size_t numBuffers, size_t blocksPerBuffer, size_t blockSize)
    : m_blocksPerBuffer(blocksPerBuffer), m_blockSize(blockSize), m_accessCounter(0) 
{
    m_buffers.resize(numBuffers);
    for (auto& buf : m_buffers) {
        buf.data.reserve(blocksPerBuffer * blockSize);
    }
}

bool LRUCache::readBlock(uint64_t blockIndex, std::vector<uint8_t>& outBuffer, ReadDiskFunc readDisk) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_accessCounter++;
    outBuffer.resize(m_blockSize);

    // 1. Check if the block is already in the cache
    for (auto& buf : m_buffers) {
        if (buf.valid && blockIndex >= buf.startBlock && blockIndex < buf.startBlock + m_blocksPerBuffer) {
            uint64_t offsetBlocks = blockIndex - buf.startBlock;
            size_t byteOffset = offsetBlocks * m_blockSize;
            
            // If the block is beyond what was actually read (e.g. end of disk), fail
            if (byteOffset >= buf.actualSize) return false;
            
            // If the block is partially read (last block on disk)
            size_t bytesToCopy = m_blockSize;
            if (byteOffset + m_blockSize > buf.actualSize) {
                bytesToCopy = buf.actualSize - byteOffset;
                outBuffer.resize(bytesToCopy);
            }
            
            std::memcpy(outBuffer.data(), buf.data.data() + byteOffset, bytesToCopy);
            buf.lastAccessTime = m_accessCounter;
            return true;
        }
    }

    // 2. Cache Miss: Find the LRU buffer to evict
    size_t lruIndex = 0;
    uint64_t oldestTime = (uint64_t)-1;
    for (size_t i = 0; i < m_buffers.size(); ++i) {
        if (!m_buffers[i].valid) {
            lruIndex = i;
            break; // Empty buffer is the best choice
        }
        if (m_buffers[i].lastAccessTime < oldestTime) {
            oldestTime = m_buffers[i].lastAccessTime;
            lruIndex = i;
        }
    }

    // 3. Align the fetch to the start of a chunk boundary for maximum efficiency
    // This ensures that sequential reading doesn't overlap loads.
    uint64_t chunkStartBlock = (blockIndex / m_blocksPerBuffer) * m_blocksPerBuffer;
    
    // 4. Fetch from disk
    auto& targetBuf = m_buffers[lruIndex];
    if (!readDisk(chunkStartBlock, m_blocksPerBuffer, targetBuf.data)) {
        targetBuf.valid = false;
        return false;
    }
    
    targetBuf.startBlock = chunkStartBlock;
    targetBuf.actualSize = targetBuf.data.size();
    targetBuf.lastAccessTime = m_accessCounter;
    targetBuf.valid = true;

    // 5. Try again recursively or inline. We'll do it inline.
    uint64_t offsetBlocks = blockIndex - targetBuf.startBlock;
    size_t byteOffset = offsetBlocks * m_blockSize;
    
    if (byteOffset >= targetBuf.actualSize) return false;
    
    size_t bytesToCopy = m_blockSize;
    if (byteOffset + m_blockSize > targetBuf.actualSize) {
        bytesToCopy = targetBuf.actualSize - byteOffset;
        outBuffer.resize(bytesToCopy);
    }
    
    std::memcpy(outBuffer.data(), targetBuf.data.data() + byteOffset, bytesToCopy);
    return true;
}
