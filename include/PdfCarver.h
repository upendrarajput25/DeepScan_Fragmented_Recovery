#pragma once
#include "ICarver.h"
#include <vector>
#include <cstdint>

struct PdfParserState {
    size_t lastParsedIndex = 0;
    bool inStream = false;
    int consecutiveNonAscii = 0;
    size_t currentStreamSize = 0;
};

class PdfCarver : public ICarver {
public:
    const char* getExtension() const override { return "pdf"; }
    bool checkSignature(const uint8_t* buffer, size_t size) const override;
    bool extractContiguous(RecoveryEngine* engine, uint64_t startBlock, uint64_t& extractedSizeBlocks) override;
    ExtractResult extractFragmented(RecoveryEngine* engine, const FreeBlockList& freeBlocks, size_t startIndex, std::vector<uint64_t>& consumedBlockIds) override;

private:
    bool dfsReconstruct(RecoveryEngine* engine, const FreeBlockList& freeBlocks, size_t currentIndex,
                        std::vector<uint8_t>& currentData, std::vector<uint64_t>& usedBlocks,
                        int fragmentsCount, int maxFragments,
                        std::vector<uint8_t>& bestPartialData, std::vector<uint64_t>& bestUsedBlocks,
                        PdfParserState state);
};
