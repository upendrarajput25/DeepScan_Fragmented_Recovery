#include "GifCarver.h"
#include "RecoveryEngine.h"
#include "Logger.h"
#include "MathUtils.h"
#include <iostream>
#include <fstream>
#include <algorithm>
#include <thread>
#include <sstream>
#include <cstring>

static bool isValidGifStream(const std::vector<uint8_t>& data, bool& isFinished) {
    if (data.size() < 6) return true; // Need more data
    
    // Check signature
    if (memcmp(data.data(), "GIF87a", 6) != 0 && memcmp(data.data(), "GIF89a", 6) != 0) {
        return false;
    }
    
    if (data.size() < 13) return true; // Header + Logical Screen Descriptor
    
    uint8_t flags = data[10];
    bool hasGCT = (flags & 0x80) != 0;
    int gctSize = hasGCT ? (1 << ((flags & 0x07) + 1)) * 3 : 0;
    
    size_t offset = 13 + gctSize;
    if (offset > data.size()) return true; // Wait for more data
    
    isFinished = false;
    while (offset < data.size()) {
        uint8_t blockType = data[offset];
        
        if (blockType == 0x3B) { // Trailer
            isFinished = true;
            return true;
        } else if (blockType == 0x21) { // Extension
            offset += 2; // blockType + Extension Label
            if (offset > data.size()) return true;
            
            // Read sub-blocks
            while (offset < data.size()) {
                uint8_t blockSize = data[offset++];
                if (blockSize == 0) break;
                offset += blockSize;
                if (offset > data.size()) return true;
            }
        } else if (blockType == 0x2C) { // Image Descriptor
            offset += 10;
            if (offset > data.size()) return true;
            
            uint8_t localFlags = data[offset - 1];
            bool hasLCT = (localFlags & 0x80) != 0;
            int lctSize = hasLCT ? (1 << ((localFlags & 0x07) + 1)) * 3 : 0;
            
            offset += lctSize;
            if (offset > data.size()) return true;
            
            // Image Data
            offset += 1; // LZW Minimum Code Size
            if (offset > data.size()) return true;
            
            // Read sub-blocks
            while (offset < data.size()) {
                uint8_t blockSize = data[offset++];
                if (blockSize == 0) break;
                offset += blockSize;
                if (offset > data.size()) return true;
            }
        } else {
            // Invalid block type encountered (likely garbage appended)
            return false;
        }
    }
    
    return true; // Reached end of currentData without seeing trailer, wait for more
}

bool GifCarver::checkSignature(const uint8_t* buffer, size_t size) const {
    if (size < 6) return false;
    return memcmp(buffer, "GIF87a", 6) == 0 || memcmp(buffer, "GIF89a", 6) == 0;
}

bool GifCarver::extractContiguous(RecoveryEngine* engine, uint64_t startBlock, uint64_t& extractedSizeBlocks) {
    std::vector<uint8_t> currentData;
    std::vector<uint64_t> usedBlocks;
    std::stringstream ss;
    ss << "GifCarver Started at block::" << startBlock;
    Logger::getInstance().info(ss.str());
    
    for (uint64_t i = startBlock; i < engine->getTotalBlocks(); ++i) {
        std::vector<uint8_t> blockData;
        if (!engine->readBlock(i, blockData)) break;
        
        currentData.insert(currentData.end(), blockData.begin(), blockData.end());
        usedBlocks.push_back(i);
        
        bool isFinished = false;
        bool isValid = isValidGifStream(currentData, isFinished);
        
        if (!isValid) {
            return false;
        }
        
        if (isFinished) {
            std::string outPath = "recovered/file_" + std::to_string(startBlock) + ".gif";
            std::ofstream outFile(outPath, std::ios::binary);
            outFile.write(reinterpret_cast<char*>(currentData.data()), currentData.size());
            
            extractedSizeBlocks = usedBlocks.size();
            return true;
        }
        
        if (currentData.size() > 500 * 1024 * 1024) break;
    }
    
    return false;
}

bool GifCarver::dfsReconstruct(RecoveryEngine* engine, const FreeBlockList& freeBlocks, size_t currentIndex,
                               std::vector<uint8_t>& currentData, std::vector<uint64_t>& usedBlocks,
                               int fragmentsCount, int maxFragments,
                               std::vector<uint8_t>& bestPartialData, std::vector<uint64_t>& bestUsedBlocks) 
{
    thread_local uint64_t dfsCounter = 0;
    std::vector<uint8_t> blockData;
    bool isFinished = false;
    bool isValid = false;
    while (true) {
        dfsCounter++;
        //if (dfsCounter % 50000 == 0) {
        std::stringstream ss;
        ss << "[Thread " << std::this_thread::get_id() << "] DFS active | Evals: " << dfsCounter 
           << " | Depth: " << fragmentsCount << " | Current Block: " << freeBlocks[currentIndex];
        Logger::getInstance().info(ss.str());
        //}

        if (!engine->readBlock(freeBlocks[currentIndex], blockData)) return false;
        
        currentData.insert(currentData.end(), blockData.begin(), blockData.end());
        usedBlocks.push_back(freeBlocks[currentIndex]);
        
        isFinished = false;
        isValid = isValidGifStream(currentData, isFinished);
        
        if (isValid) {
            if (currentData.size() > bestPartialData.size()) {
                bestPartialData = currentData;
                bestUsedBlocks = usedBlocks;
            }
            
            if (isFinished) {
                break;
            }
            // Greedy Continuation
            if (currentData.size() <= 100 * 1024 * 1024) {
                if (currentIndex + 1 < freeBlocks.size()) {
                    ++currentIndex;
                } else {
                    break;
                }
            } else {
                break;
            }
        } else {
            break;
        }
    }
    dfsCounter = 0;
    // Backtrack the current block
    if (!isValid) {
        currentData.erase(currentData.end() - blockData.size(), currentData.end());
        usedBlocks.pop_back();
    }
    
    return false;
}

ExtractResult GifCarver::extractFragmented(RecoveryEngine* engine, const FreeBlockList& freeBlocks, size_t startIndex, std::vector<uint64_t>& consumedBlockIds) {
    std::vector<uint8_t> currentData;
    std::vector<uint64_t> usedBlocks;
    std::vector<uint8_t> bestPartialData;
    std::vector<uint64_t> bestUsedBlocks;
    
    // Max 3 fragments (2 gaps)
    bool success = dfsReconstruct(engine, freeBlocks, startIndex, currentData, usedBlocks, 1, 3, bestPartialData, bestUsedBlocks);
    
    if (!success) {
        std::vector<uint8_t> maxCurrentData = bestPartialData;
        std::vector<uint64_t> maxUsedBlocks = bestUsedBlocks;
        
        if (!maxUsedBlocks.empty()) {
            size_t maxPrune = std::min<size_t>(50, maxUsedBlocks.size());
            
            for (size_t prune = 0; prune <= maxPrune && !success; ++prune) {
                currentData.clear();
                usedBlocks.clear();
                
                size_t targetSize = maxUsedBlocks.size() - prune;
                if (targetSize == 0) continue;
                
                for (size_t i = 0; i < targetSize; ++i) {
                    std::vector<uint8_t> blockData;
                    engine->readBlock(maxUsedBlocks[i], blockData);
                    currentData.insert(currentData.end(), blockData.begin(), blockData.end());
                    usedBlocks.push_back(maxUsedBlocks[i]);
                }
                
                size_t currentIndex = freeBlocks.getIndex(usedBlocks[0]) > 0 ? freeBlocks.getIndex(usedBlocks[0]) : 0;
                size_t numOfBlocks = usedBlocks.size();
                
                // UPWARD Traverse
                for (size_t offset = 0; offset < currentIndex; ++offset) {
                    if (std::find(usedBlocks.begin(), usedBlocks.end(), freeBlocks[offset]) == usedBlocks.end()) {
                        if (dfsReconstruct(engine, freeBlocks, offset, currentData, usedBlocks, 1, 3, bestPartialData, bestUsedBlocks)) {
                            success = true;
                            break;
                        }
                    }
                }
                
                if (success) break;
                
                // DOWNWARD Traverse
                currentIndex += numOfBlocks;
                for (size_t offset = currentIndex; offset < freeBlocks.size(); ++offset) {
                    if (std::find(usedBlocks.begin(), usedBlocks.end(), freeBlocks[offset]) == usedBlocks.end()) {
                        if (dfsReconstruct(engine, freeBlocks, offset, currentData, usedBlocks, 1, 3, bestPartialData, bestUsedBlocks)) {
                            success = true;
                            break;
                        }
                    }
                }
            }
        }
    }

    if (success) {
        std::string outPath = "recovered/file_" + std::to_string(freeBlocks[startIndex]) + ".gif";
        std::ofstream outFile(outPath, std::ios::binary);
        outFile.write(reinterpret_cast<char*>(currentData.data()), currentData.size());
        consumedBlockIds = usedBlocks;
        return ExtractResult::Full;
    }
    
    if (bestUsedBlocks.size() > 0) {
        std::string outPath = "recovered/file_" + std::to_string(freeBlocks[startIndex]) + "_partial.gif";
        std::ofstream outFile(outPath, std::ios::binary);
        // Force Trailer
        bestPartialData.push_back(0x3B);
        outFile.write(reinterpret_cast<char*>(bestPartialData.data()), bestPartialData.size());
        
        consumedBlockIds = bestUsedBlocks;
        return ExtractResult::Partial;
    }
    
    return ExtractResult::None;
}
