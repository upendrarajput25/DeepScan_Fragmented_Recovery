#include "PngCarver.h"
#include "RecoveryEngine.h"
#include "Logger.h"
#include "MathUtils.h"
#include <png.h>
#include <setjmp.h>
#include <iostream>
#include <fstream>
#include <algorithm>
#include <thread>
#include <sstream>

struct PngParseState {
    bool error = false;
    bool finished = false;
};

static void my_png_error(png_structp png_ptr, png_const_charp error_msg) {
    PngParseState* state = (PngParseState*)png_get_error_ptr(png_ptr);
    if (state) state->error = true;
    longjmp(png_jmpbuf(png_ptr), 1);
}

static void my_png_warning(png_structp png_ptr, png_const_charp warning_msg) {
    // Ignore warnings
}

static void my_png_info(png_structp png_ptr, png_infop info_ptr) {
}

static void user_end_callback(png_structp png_ptr, png_infop info_ptr) {
    PngParseState* state = (PngParseState*)png_get_progressive_ptr(png_ptr);
    if (state) state->finished = true;
}

static void user_row_callback(png_structp png_ptr, png_bytep new_row, png_uint_32 row_num, int pass) {}

static int user_chunk_callback(png_structp png_ptr, png_unknown_chunkp chunk) {
    for (int i = 0; i < 4; i++) {
        if (!std::isalpha(chunk->name[i])) {
            png_error(png_ptr, "Invalid chunk name detected (garbage data)");
            return -1;
        }
    }
    return 0;
}

static bool isValidPngStream(const std::vector<uint8_t>& data, bool& isFinished) {
    png_structp png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    if (!png_ptr) return false;
    
    png_infop info_ptr = png_create_info_struct(png_ptr);
    if (!info_ptr) {
        png_destroy_read_struct(&png_ptr, nullptr, nullptr);
        return false;
    }

    PngParseState state;
    png_set_progressive_read_fn(png_ptr, &state, my_png_info, user_row_callback, user_end_callback);
    png_set_keep_unknown_chunks(png_ptr, PNG_HANDLE_CHUNK_IF_SAFE, nullptr, 0);
    png_set_read_user_chunk_fn(png_ptr, nullptr, user_chunk_callback);
    png_set_error_fn(png_ptr, &state, my_png_error, my_png_warning);

    bool success = true;
    if (setjmp(png_jmpbuf(png_ptr))) {
        success = false;
    } else {
        png_process_data(png_ptr, info_ptr, (png_bytep)data.data(), data.size());
    }

    isFinished = state.finished;
    png_destroy_read_struct(&png_ptr, &info_ptr, nullptr);
    return success;
}

bool PngCarver::checkSignature(const uint8_t* buffer, size_t size) const {
    if (size < 8) return false;
    return png_sig_cmp(buffer, 0, 8) == 0;
}

bool PngCarver::extractContiguous(RecoveryEngine* engine, uint64_t startBlock, uint64_t& extractedSizeBlocks) {
    std::vector<uint8_t> currentData;
    std::vector<uint64_t> usedBlocks;
    std::stringstream ss;
    ss << "PngCarver Started at block::" << startBlock;
    Logger::getInstance().info(ss.str());
    for (uint64_t i = startBlock; i < engine->getTotalBlocks(); ++i) {
        std::vector<uint8_t> blockData;
        if (!engine->readBlock(i, blockData)) break;
        
        currentData.insert(currentData.end(), blockData.begin(), blockData.end());
        usedBlocks.push_back(i);
        
        bool isFinished = false;
        bool isValid = isValidPngStream(currentData, isFinished);
        
        if (!isValid && !isFinished) {
            // Broke before finishing, so it's not contiguous!
            return false;
        }
        
        if (isFinished) {
            std::string outPath = "recovered/file_" + std::to_string(startBlock) + ".png";
            std::ofstream outFile(outPath, std::ios::binary);
            outFile.write(reinterpret_cast<char*>(currentData.data()), currentData.size());
            
            extractedSizeBlocks = usedBlocks.size();
            return true;
        }
        
        if (currentData.size() > 500 * 1024 * 1024) break;
    }
    
    return false;
}

bool PngCarver::dfsReconstruct(RecoveryEngine* engine, const FreeBlockList& freeBlocks, size_t currentIndex,
                               std::vector<uint8_t>& currentData, std::vector<uint64_t>& usedBlocks,
                               int fragmentsCount, int maxFragments,
                               std::vector<uint8_t>& bestPartialData, std::vector<uint64_t>& bestUsedBlocks) 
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

        blockData.clear();
        if (!engine->readBlock(freeBlocks[currentIndex], blockData)) return false;
        
        currentData.insert(currentData.end(), blockData.begin(), blockData.end());
        usedBlocks.push_back(freeBlocks[currentIndex]);
        
        isFinished = false;
        isValid = isValidPngStream(currentData, isFinished);
        
        if (isValid || isFinished) {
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
    // Backtrack the current block
    if (!isValid) {
        currentData.erase(currentData.end() - blockData.size(), currentData.end());
        usedBlocks.pop_back();
    }
    
    return isFinished;
}

ExtractResult PngCarver::extractFragmented(RecoveryEngine* engine, const FreeBlockList& freeBlocks, size_t startIndex, std::vector<uint64_t>& consumedBlockIds) {
    std::vector<uint8_t> currentData;
    std::vector<uint64_t> usedBlocks;
    std::vector<uint8_t> bestPartialData;
    std::vector<uint64_t> bestUsedBlocks;
    
    // Max 3 fragments (2 gaps)
    bool success = dfsReconstruct(engine, freeBlocks, startIndex, currentData, usedBlocks, 1, 3, bestPartialData, bestUsedBlocks);
    
    if (!success) {
        std::vector<uint8_t> maxCurrentData = currentData;
        std::vector<uint64_t> maxUsedBlocks = usedBlocks;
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
            
            // Limit search window to local fragmentation (e.g. 5000 blocks = 20MB) to ensure fast scanning
            size_t searchLimitUp = 0; //(currentIndex > 5000) ? currentIndex - 5000 : 0;
            
            // UPWARD Traverses
            for (size_t offset = searchLimitUp; offset < currentIndex; ++offset) {
                if (std::find(usedBlocks.begin(), usedBlocks.end(), freeBlocks[offset]) == usedBlocks.end()) {
                    size_t originalDataSize = currentData.size();
                    size_t originalUsedBlocksSize = usedBlocks.size();
                    
                    if (dfsReconstruct(engine, freeBlocks, offset, currentData, usedBlocks, 1, 3, bestPartialData, bestUsedBlocks)) {
                        success = true;
                        break;
                    }
                    
                    // Revert state if this offset didn't complete the file
                    currentData.resize(originalDataSize);
                    usedBlocks.resize(originalUsedBlocksSize);
                }
            }
            
            if (success) break;
            
            // DOWNWARD Traverse
            // size_t searchLimitDown = std::min(freeBlocks.size(), currentIndex + numOfBlocks + 5000);
            currentIndex += numOfBlocks;
            for (size_t offset = currentIndex; offset < freeBlocks.size(); ++offset) {
                if (std::find(usedBlocks.begin(), usedBlocks.end(), freeBlocks[offset]) == usedBlocks.end()) {
                    size_t originalDataSize = currentData.size();
                    size_t originalUsedBlocksSize = usedBlocks.size();
                    
                    if (dfsReconstruct(engine, freeBlocks, offset, currentData, usedBlocks, 1, 3, bestPartialData, bestUsedBlocks)) {
                        success = true;
                        break;
                    }
                    
                    // Revert state if this offset didn't complete the file
                    currentData.resize(originalDataSize);
                    usedBlocks.resize(originalUsedBlocksSize);
                }
            }
        }
    }
    
    if (success) {
        std::string outPath = "recovered/file_" + std::to_string(freeBlocks[startIndex]) + ".png";
        std::ofstream outFile(outPath, std::ios::binary);
        outFile.write(reinterpret_cast<char*>(currentData.data()), currentData.size());
        consumedBlockIds = usedBlocks;
        return ExtractResult::Full;
    } 
    
    if (bestUsedBlocks.size() > 0) {
        std::string outPath = "recovered/file_" + std::to_string(freeBlocks[startIndex]) + "_partial.png";
        std::ofstream outFile(outPath, std::ios::binary);
        const uint8_t iend[] = {0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4E, 0x44, 0xAE, 0x42, 0x60, 0x82};
        bestPartialData.insert(bestPartialData.end(), std::begin(iend), std::end(iend));
        outFile.write(reinterpret_cast<char*>(bestPartialData.data()), bestPartialData.size());
        
        consumedBlockIds = bestUsedBlocks;
        return ExtractResult::Partial;
    }
    
    return ExtractResult::None;
}
