#include "PdfCarver.h"
#include "RecoveryEngine.h"
#include "Logger.h"
#include "MathUtils.h"
#include <iostream>
#include <fstream>
#include <algorithm>
#include <thread>
#include <sstream>
#include <cstring>

static bool isValidPdfStream(const std::vector<uint8_t>& data, bool& isFinished, PdfParserState& state) {
    if (data.size() < 5) return true;
    
    if (memcmp(data.data(), "%PDF-", 5) != 0) {
        return false;
    }
    
    isFinished = false;
    
    // Resume parsing from where we left off to avoid O(N^2) complexity
    size_t startIdx = state.lastParsedIndex;
    if (startIdx > data.size()) startIdx = 0;
    
    size_t endLimit = data.size() > 9 ? data.size() - 9 : 0;
    
    // Fast state-machine to detect if we are inside a stream...endstream block
    // and reject massive binary garbage outside of streams.
    for (size_t i = startIdx; i < endLimit; ++i) {
        if (!state.inStream) {
            // Check for valid text characters
            if ((data[i] >= 32 && data[i] <= 126) || data[i] == '\r' || data[i] == '\n' || data[i] == '\t') {
                state.consecutiveNonAscii = 0;
            } else {
                state.consecutiveNonAscii++;
                if (state.consecutiveNonAscii > 1024) { 
                    // 1024 consecutive binary bytes outside a stream is definitely garbage
                    return false;
                }
            }
            
            if (data[i] == 's' && memcmp(&data[i], "stream", 6) == 0) {
                uint8_t nextChar = data[i + 6];
                if (nextChar == '\r' || nextChar == '\n' || nextChar == ' ') {
                    state.inStream = true;
                    i += 5; // skip rest of "stream"
                    state.consecutiveNonAscii = 0;
                    state.currentStreamSize = 0;
                }
            }
        } else {
            state.currentStreamSize++;
            if (state.currentStreamSize > 50 * 1024 * 1024) {
                // If a stream goes on for 50MB without an endstream, it's likely we attached a massive garbage file
                return false;
            }
            if (data[i] == 'e' && memcmp(&data[i], "endstream", 9) == 0) {
                state.inStream = false;
                i += 8;
            }
        }
    }
    
    // Save state so we don't re-parse these bytes next time
    if (endLimit > startIdx) {
        state.lastParsedIndex = endLimit;
    }
    
    // Check for EOF marker near the end of the data
    if (data.size() > 1024) {
        const uint8_t eofMarker[] = {'%', '%', 'E', 'O', 'F'};
        size_t searchLen = std::min<size_t>(data.size(), 8192); // Search last 8KB
        size_t eofStartIdx = data.size() - searchLen;
        
        for (size_t i = data.size() - 5; i >= eofStartIdx && i < data.size(); --i) {
            if (memcmp(&data[i], eofMarker, 5) == 0) {
                // Verify it's near the actual end (only whitespace after it)
                bool onlyWhitespace = true;
                for (size_t j = i + 5; j < data.size(); ++j) {
                    if (data[j] != '\r' && data[j] != '\n' && data[j] != ' ' && data[j] != '\t' && data[j] != 0) {
                        onlyWhitespace = false;
                        break;
                    }
                }
                if (onlyWhitespace) {
                    isFinished = true;
                    return true;
                }
                break; // Found %%EOF but has trailing non-whitespace. Might be incremental update. Keep going.
            }
        }
    }
    
    return true;
}

bool PdfCarver::checkSignature(const uint8_t* buffer, size_t size) const {
    if (size < 5) return false;
    return memcmp(buffer, "%PDF-", 5) == 0;
}

bool PdfCarver::extractContiguous(RecoveryEngine* engine, uint64_t startBlock, uint64_t& extractedSizeBlocks) {
    std::vector<uint8_t> currentData;
    std::vector<uint64_t> usedBlocks;
    PdfParserState state; // Maintain state for contiguous scan
    std::stringstream ss;
    ss << "PdfCarver Started at block::" << startBlock;
    Logger::getInstance().info(ss.str());
    for (uint64_t i = startBlock; i < engine->getTotalBlocks(); ++i) {
        std::vector<uint8_t> blockData;
        if (!engine->readBlock(i, blockData)) break;
        
        currentData.insert(currentData.end(), blockData.begin(), blockData.end());
        usedBlocks.push_back(i);
        
        bool isFinished = false;
        bool isValid = isValidPdfStream(currentData, isFinished, state);
        
        if (!isValid) {
            return false;
        }
        
        if (isFinished) {
            std::string outPath = "recovered/file_" + std::to_string(startBlock) + ".pdf";
            std::ofstream outFile(outPath, std::ios::binary);
            outFile.write(reinterpret_cast<char*>(currentData.data()), currentData.size());
            
            extractedSizeBlocks = usedBlocks.size();
            return true;
        }
        
        if (currentData.size() > 500 * 1024 * 1024) break; // 500MB limit
    }
    
    return false;
}

// Restored to recursive implementation to properly support DFS backtracking
bool PdfCarver::dfsReconstruct(RecoveryEngine* engine, const FreeBlockList& freeBlocks, size_t currentIndex,
                               std::vector<uint8_t>& currentData, std::vector<uint64_t>& usedBlocks,
                               int fragmentsCount, int maxFragments,
                               std::vector<uint8_t>& bestPartialData, std::vector<uint64_t>& bestUsedBlocks,
                               PdfParserState state) // Passed by value!
{
    thread_local uint64_t dfsCounter = 0;
    bool isFinished = false;
    bool isValid = false;
    std::vector<uint8_t> blockData;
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
        
        bool isFinished = false;
        // state is modified locally. If we backtrack, the caller's state remains unchanged!
        bool isValid = isValidPdfStream(currentData, isFinished, state);
        
        if (isValid) {
            if (currentData.size() > bestPartialData.size()) {
                bestPartialData = currentData;
                bestUsedBlocks = usedBlocks;
            }
            
            if (isFinished) {
                break;
            }
            // Greedy Continuation
            if (currentData.size() <= 500 * 1024 * 1024) {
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
    // Backtrack the current block cleanly
    if (!isValid) {
        currentData.erase(currentData.end() - blockData.size(), currentData.end());
        usedBlocks.pop_back();
    }
    
    return false;
}

ExtractResult PdfCarver::extractFragmented(RecoveryEngine* engine, const FreeBlockList& freeBlocks, size_t startIndex, std::vector<uint64_t>& consumedBlockIds) {
    std::vector<uint8_t> currentData;
    std::vector<uint64_t> usedBlocks;
    std::vector<uint8_t> bestPartialData;
    std::vector<uint64_t> bestUsedBlocks;
    PdfParserState initialState;
    
    // Max 3 fragments (2 gaps)
    bool success = dfsReconstruct(engine, freeBlocks, startIndex, currentData, usedBlocks, 1, 3, bestPartialData, bestUsedBlocks, initialState);
    
    if (!success) {
        std::vector<uint8_t> maxCurrentData = bestPartialData;
        std::vector<uint64_t> maxUsedBlocks = bestUsedBlocks;
        
        if (!maxUsedBlocks.empty()) {
            size_t maxPrune = std::min<size_t>(50, maxUsedBlocks.size());
            
            for (size_t prune = 0; prune <= maxPrune && !success; ++prune) {
                currentData.clear();
                usedBlocks.clear();
                PdfParserState baseState;
                bool isFinished = false;
                
                size_t targetSize = maxUsedBlocks.size() - prune;
                if (targetSize == 0) continue;
                
                for (size_t i = 0; i < targetSize; ++i) {
                    std::vector<uint8_t> blockData;
                    engine->readBlock(maxUsedBlocks[i], blockData);
                    currentData.insert(currentData.end(), blockData.begin(), blockData.end());
                    usedBlocks.push_back(maxUsedBlocks[i]);
                    // Advance parser state up to the pruned size
                    isValidPdfStream(currentData, isFinished, baseState);
                }
                
                size_t currentIndex = freeBlocks.getIndex(usedBlocks[0]) > 0 ? freeBlocks.getIndex(usedBlocks[0]) : 0;
                size_t numOfBlocks = usedBlocks.size();
                
                // Limit search window to local fragmentation (e.g. 5000 blocks = 20MB) to ensure fast scanning
                size_t searchLimitUp = 0;//(currentIndex > 5000) ? currentIndex - 5000 : 0;
                
                // UPWARD Traverses
                for (size_t offset = searchLimitUp; offset < currentIndex; ++offset) {
                    if (std::find(usedBlocks.begin(), usedBlocks.end(), freeBlocks[offset]) == usedBlocks.end()) {
                        if (dfsReconstruct(engine, freeBlocks, offset, currentData, usedBlocks, 1, 3, bestPartialData, bestUsedBlocks, baseState)) {
                            success = true;
                            break;
                        }
                    }
                }
                
                if (success) break;
                
                // DOWNWARD Traverse
                // size_t searchLimitDown = std::min(freeBlocks.size(), currentIndex + numOfBlocks + 5000);
                currentIndex += numOfBlocks;
                for (size_t offset = currentIndex; offset < freeBlocks.size(); ++offset) {
                    if (std::find(usedBlocks.begin(), usedBlocks.end(), freeBlocks[offset]) == usedBlocks.end()) {
                        if (dfsReconstruct(engine, freeBlocks, offset, currentData, usedBlocks, 1, 3, bestPartialData, bestUsedBlocks, baseState)) {
                            success = true;
                            break;
                        }
                    }
                }
            }
        }
    }

    if (success) {
        std::string outPath = "recovered/file_" + std::to_string(freeBlocks[startIndex]) + ".pdf";
        std::ofstream outFile(outPath, std::ios::binary);
        outFile.write(reinterpret_cast<char*>(currentData.data()), currentData.size());
        consumedBlockIds = usedBlocks;
        return ExtractResult::Full;
    }
    
    if (bestUsedBlocks.size() > 0) {
        std::string outPath = "recovered/file_" + std::to_string(freeBlocks[startIndex]) + "_partial.pdf";
        std::ofstream outFile(outPath, std::ios::binary);
        // Force Trailer
        const char* eofStr = "\n%%EOF\n";
        bestPartialData.insert(bestPartialData.end(), eofStr, eofStr + 7);
        outFile.write(reinterpret_cast<char*>(bestPartialData.data()), bestPartialData.size());
        
        consumedBlockIds = bestUsedBlocks;
        return ExtractResult::Partial;
    }
    
    return ExtractResult::None;
}
