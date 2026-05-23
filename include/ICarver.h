#pragma once
#include <vector>
#include <cstdint>
#include <string>
#include "BlockMap.h"

class RecoveryEngine; // Forward declaration

enum class ExtractResult {
    None,
    Partial,
    Full
};

class ICarver {
public:
    virtual ~ICarver() = default;

    // Get the file extension this carver handles
    virtual const char* getExtension() const = 0;

    // Check if the given buffer starts with the signature for this file type
    virtual bool checkSignature(const uint8_t* buffer, size_t size) const = 0;

    // Tries to extract a contiguous file starting at the given block
    // Returns true if successfully extracted (and engine should update BlockMap)
    // extractedSizeBlocks will be set to the number of blocks used by the file
    virtual bool extractContiguous(RecoveryEngine* engine, uint64_t startBlock, uint64_t& extractedSizeBlocks) = 0;

    // Tries to reconstruct from fragmented free blocks starting at freeBlocks[startIndex]
    virtual ExtractResult extractFragmented(RecoveryEngine* engine, const FreeBlockList& freeBlocks, size_t startIndex, std::vector<uint64_t>& consumedBlockIds) = 0;
};
