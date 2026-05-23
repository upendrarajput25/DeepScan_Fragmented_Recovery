#pragma once
#include "ICarver.h"
#include <vector>
#include <string>

class GenericCarver : public ICarver {
public:
    GenericCarver(const std::string& extension, 
                  const std::vector<uint8_t>& header, 
                  const std::vector<uint8_t>& footer = {},
                  uint64_t maxSizeBytes = 1024 * 1024 * 10, // Default 10MB limit if no footer
                  size_t headerOffset = 0,
                  const std::vector<uint8_t>& secondaryHeader = {},
                  size_t secondaryHeaderOffset = 0);

    const char* getExtension() const override { return m_extension.c_str(); }

    bool checkSignature(const uint8_t* buffer, size_t size) const override;

    bool extractContiguous(RecoveryEngine* engine, uint64_t startBlock, uint64_t& extractedSizeBlocks) override;

    ExtractResult extractFragmented(RecoveryEngine* engine, const FreeBlockList& freeBlocks, size_t startIndex, std::vector<uint64_t>& consumedBlockIds) override;

private:
    std::string m_extension;
    std::vector<uint8_t> m_header;
    std::vector<uint8_t> m_footer;
    uint64_t m_maxSizeBytes;
    size_t m_headerOffset;
    std::vector<uint8_t> m_secondaryHeader;
    size_t m_secondaryHeaderOffset;

    // Helper to find sequence in buffer
    bool findSequence(const std::vector<uint8_t>& sequence, const uint8_t* buffer, size_t size, size_t& foundOffset) const;
};
