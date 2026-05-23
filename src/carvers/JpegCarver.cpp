#include "JpegCarver.h"
#include "RecoveryEngine.h"
#include "Logger.h"
#include "MathUtils.h"
#include <jpeglib.h>
#include <setjmp.h>
#include <iostream>
#include <fstream>
#include <algorithm>
#include <thread>
#include <sstream>

struct my_error_mgr {
    struct jpeg_error_mgr pub;
    jmp_buf setjmp_buffer;
};

static void my_jpeg_error(j_common_ptr cinfo) {
    my_error_mgr* myerr = (my_error_mgr*)cinfo->err;
    longjmp(myerr->setjmp_buffer, 1);
}

struct my_src_mgr {
    struct jpeg_source_mgr pub;
    const JOCTET* buffer;
    size_t bufsize;
};

static void init_source(j_decompress_ptr cinfo) {}

static boolean fill_input_buffer(j_decompress_ptr cinfo) {
    return FALSE; // Return FALSE to suspend instead of throwing EOF error
}

static void skip_input_data(j_decompress_ptr cinfo, long num_bytes) {
    my_src_mgr* src = (my_src_mgr*)cinfo->src;
    if (num_bytes > 0) {
        while (num_bytes > (long)src->pub.bytes_in_buffer) {
            num_bytes -= (long)src->pub.bytes_in_buffer;
            if (!fill_input_buffer(cinfo)) return; 
        }
        src->pub.next_input_byte += (size_t)num_bytes;
        src->pub.bytes_in_buffer -= (size_t)num_bytes;
    }
}

static void term_source(j_decompress_ptr cinfo) {}

static void my_jpeg_mem_src(j_decompress_ptr cinfo, const unsigned char* buffer, size_t size) {
    my_src_mgr* src;
    if (cinfo->src == NULL) {
        cinfo->src = (struct jpeg_source_mgr*)
            (*cinfo->mem->alloc_small)((j_common_ptr)cinfo, JPOOL_PERMANENT, sizeof(my_src_mgr));
    }
    src = (my_src_mgr*)cinfo->src;
    src->pub.init_source = init_source;
    src->pub.fill_input_buffer = fill_input_buffer;
    src->pub.skip_input_data = skip_input_data;
    src->pub.resync_to_restart = jpeg_resync_to_restart;
    src->pub.term_source = term_source;
    src->pub.bytes_in_buffer = size;
    src->pub.next_input_byte = (const JOCTET*)buffer;
}

static void my_emit_message(j_common_ptr cinfo, int msg_level) {
    if (msg_level < 0) {
        cinfo->err->num_warnings++;
    }
}

static bool isValidJpegStream(const std::vector<uint8_t>& data, bool& isFinished) {
    struct jpeg_decompress_struct cinfo;
    struct my_error_mgr jerr;
    
    cinfo.err = jpeg_std_error(&jerr.pub);
    jerr.pub.error_exit = my_jpeg_error;
    jerr.pub.emit_message = my_emit_message; 
    jerr.pub.num_warnings = 0;

    if (setjmp(jerr.setjmp_buffer)) {
        jpeg_destroy_decompress(&cinfo);
        return false;
    }

    jpeg_create_decompress(&cinfo);
    my_jpeg_mem_src(&cinfo, data.data(), data.size());

    // Enable buffered_image to force libjpeg to consume and validate the actual Huffman image data
    cinfo.buffered_image = TRUE;

    int ret = jpeg_read_header(&cinfo, TRUE);
    if (ret == JPEG_SUSPENDED) {
        isFinished = false;
        jpeg_destroy_decompress(&cinfo);
        return true;
    }

    if (jpeg_start_decompress(&cinfo)) {
        int ret2;
        while (!jpeg_input_complete(&cinfo)) {
            ret2 = jpeg_consume_input(&cinfo);
            if (ret2 == JPEG_SUSPENDED) break;
            if (ret2 == JPEG_REACHED_EOI) break;
        }
        isFinished = jpeg_input_complete(&cinfo);
    } else {
        isFinished = false;
    }

    // If libjpeg emitted ANY warnings (like "Corrupt JPEG data"), it means we appended garbage!
    if (jerr.pub.num_warnings > 0) {
        jpeg_destroy_decompress(&cinfo);
        return false;
    }

    // Relaxed EOI check to handle padding bytes
    if (!isFinished && data.size() >= 2) {
        size_t searchLimit = (data.size() > 100) ? data.size() - 100 : 0;
        for (size_t i = data.size() - 2; i >= searchLimit && i < data.size(); --i) {
            if (data[i] == 0xFF && data[i+1] == 0xD9) {
                isFinished = true;
                break;
            }
        }
    }

    jpeg_destroy_decompress(&cinfo);
    return true;
}

bool JpegCarver::checkSignature(const uint8_t* buffer, size_t size) const {
    if (size < 3) return false;
    return buffer[0] == 0xFF && buffer[1] == 0xD8 && buffer[2] == 0xFF;
}

bool JpegCarver::extractContiguous(RecoveryEngine* engine, uint64_t startBlock, uint64_t& extractedSizeBlocks) {
    std::vector<uint8_t> currentData;
    std::vector<uint64_t> usedBlocks;
    std::stringstream ss;
    ss << "JpegCarver Started at block::" << startBlock;
    Logger::getInstance().info(ss.str());
    for (uint64_t i = startBlock; i < engine->getTotalBlocks(); ++i) {
        std::vector<uint8_t> blockData;
        if (!engine->readBlock(i, blockData)) break;
        
        currentData.insert(currentData.end(), blockData.begin(), blockData.end());
        usedBlocks.push_back(i);
        
        bool isFinished = false;
        bool isValid = isValidJpegStream(currentData, isFinished);
        
        if (!isValid) {
            // Broke before finishing, so it's not contiguous!
            return false;
        }
        
        if (isFinished) {
            std::string outPath = "recovered/file_" + std::to_string(startBlock) + ".jpg";
            std::ofstream outFile(outPath, std::ios::binary);
            outFile.write(reinterpret_cast<char*>(currentData.data()), currentData.size());
            
            extractedSizeBlocks = usedBlocks.size();
            return true;
        }
        
        if (currentData.size() > 100 * 1024 * 1024) break;
    }
    
    return false;
}

bool JpegCarver::dfsReconstruct(RecoveryEngine* engine, const FreeBlockList& freeBlocks, size_t currentIndex,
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

        if (!engine->readBlock(freeBlocks[currentIndex], blockData)) return false;
        
        currentData.insert(currentData.end(), blockData.begin(), blockData.end());
        usedBlocks.push_back(freeBlocks[currentIndex]);
        
        isFinished = false;
        isValid = isValidJpegStream(currentData, isFinished);
        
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

ExtractResult JpegCarver::extractFragmented(RecoveryEngine* engine, const FreeBlockList& freeBlocks, size_t startIndex, std::vector<uint64_t>& consumedBlockIds) {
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
                
                // Limit search window to local fragmentation (e.g. 5000 blocks = 20MB) to ensure fast scanning
                size_t searchLimitUp = 0;//(currentIndex > 5000) ? currentIndex - 5000 : 0;
                
                // UPWARD Traverse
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
    }

    if (success) {
        std::string outPath = "recovered/file_" + std::to_string(freeBlocks[startIndex]) + ".jpg";
        std::ofstream outFile(outPath, std::ios::binary);
        outFile.write(reinterpret_cast<char*>(currentData.data()), currentData.size());
        consumedBlockIds = usedBlocks;
        return ExtractResult::Full;
    }
    
    if (bestUsedBlocks.size() > 0) {
        std::string outPath = "recovered/file_" + std::to_string(freeBlocks[startIndex]) + "_partial.jpg";
        std::ofstream outFile(outPath, std::ios::binary);
        // Force EOI marker
        bestPartialData.push_back(0xFF);
        bestPartialData.push_back(0xD9);
        outFile.write(reinterpret_cast<char*>(bestPartialData.data()), bestPartialData.size());
        
        consumedBlockIds = bestUsedBlocks;
        return ExtractResult::Partial;
    }
    
    return ExtractResult::None;
}
