#include "GenericCarver.h"
#include "RecoveryEngine.h" // Needed for engine->readBlock
#include <iostream>
#include <fstream>
#include <filesystem>

GenericCarver::GenericCarver(const std::string& extension, 
                             const std::vector<uint8_t>& header, 
                             const std::vector<uint8_t>& footer,
                             uint64_t maxSizeBytes,
                             size_t headerOffset,
                             const std::vector<uint8_t>& secondaryHeader,
                             size_t secondaryHeaderOffset)
    : m_extension(extension), m_header(header), m_footer(footer), 
      m_maxSizeBytes(maxSizeBytes), m_headerOffset(headerOffset),
      m_secondaryHeader(secondaryHeader), m_secondaryHeaderOffset(secondaryHeaderOffset)
{
}

bool GenericCarver::checkSignature(const uint8_t* buffer, size_t size) const {
    if (size < m_headerOffset + m_header.size()) return false;
    for (size_t i = 0; i < m_header.size(); ++i) {
        if (buffer[m_headerOffset + i] != m_header[i]) return false;
    }
    
    if (!m_secondaryHeader.empty()) {
        if (size < m_secondaryHeaderOffset + m_secondaryHeader.size()) return false;
        for (size_t i = 0; i < m_secondaryHeader.size(); ++i) {
            if (buffer[m_secondaryHeaderOffset + i] != m_secondaryHeader[i]) return false;
        }
    }
    return true;
}

bool GenericCarver::findSequence(const std::vector<uint8_t>& sequence, const uint8_t* buffer, size_t size, size_t& foundOffset) const {
    if (sequence.empty() || size < sequence.size()) return false;
    for (size_t i = 0; i <= size - sequence.size(); ++i) {
        bool match = true;
        for (size_t j = 0; j < sequence.size(); ++j) {
            if (buffer[i + j] != sequence[j]) {
                match = false;
                break;
            }
        }
        if (match) {
            foundOffset = i;
            return true;
        }
    }
    return false;
}

bool GenericCarver::extractContiguous(RecoveryEngine* engine, uint64_t startBlock, uint64_t& extractedSizeBlocks) {
    uint32_t blockSize = engine->getBlockSize();
    uint64_t maxBlocks = (m_maxSizeBytes + blockSize - 1) / blockSize;
    
    std::string outPath = "recovered/file_" + std::to_string(startBlock) + "." + m_extension;
    std::ofstream outFile(outPath, std::ios::binary);
    if (!outFile) return false;

    uint64_t currentBlock = startBlock;
    uint64_t blocksWritten = 0;
    bool footerFound = false;

    while (blocksWritten < maxBlocks && currentBlock < engine->getTotalBlocks()) {
        std::vector<uint8_t> buffer;
        if (!engine->readBlock(currentBlock, buffer)) break;

        size_t footerOffset = 0;
        if (!m_footer.empty() && findSequence(m_footer, buffer.data(), buffer.size(), footerOffset)) {
            // Write up to the footer inclusive
            outFile.write(reinterpret_cast<char*>(buffer.data()), footerOffset + m_footer.size());
            footerFound = true;
            blocksWritten++;
            break;
        }

        outFile.write(reinterpret_cast<char*>(buffer.data()), buffer.size());
        blocksWritten++;
        currentBlock++;
    }

    outFile.close();
    
    if (!footerFound && !m_footer.empty()) {
        // If we strictly needed a footer and didn't find one, we might discard or save as partial.
        // For simplicity, we just keep it if we hit EOF/max size.
    }

    extractedSizeBlocks = blocksWritten;
    return true;
}

ExtractResult GenericCarver::extractFragmented(RecoveryEngine* engine, const FreeBlockList& freeBlocks, size_t startIndex, std::vector<uint64_t>& consumedBlockIds) {
    if (startIndex >= freeBlocks.size()) return ExtractResult::None;
    
    std::vector<uint8_t> buffer;
    if (!engine->readBlock(freeBlocks[startIndex], buffer)) return ExtractResult::None;
    
    if (!checkSignature(buffer.data(), buffer.size())) return ExtractResult::None;
    
    std::string outPath = "recovered/partial_" + std::to_string(freeBlocks[startIndex]) + "." + m_extension;
    std::ofstream outFile(outPath, std::ios::binary);
    if (!outFile) return ExtractResult::None;
    
    outFile.write(reinterpret_cast<char*>(buffer.data()), buffer.size());
    consumedBlockIds.push_back(freeBlocks[startIndex]);
    
    bool footerFound = false;
    uint64_t bytesWritten = buffer.size();
    
    for (size_t j = startIndex + 1; j < freeBlocks.size() && bytesWritten < m_maxSizeBytes; ++j) {
        std::vector<uint8_t> nextBuffer;
        if (!engine->readBlock(freeBlocks[j], nextBuffer)) break;
        
        size_t footerOffset = 0;
        if (!m_footer.empty() && findSequence(m_footer, nextBuffer.data(), nextBuffer.size(), footerOffset)) {
            outFile.write(reinterpret_cast<char*>(nextBuffer.data()), footerOffset + m_footer.size());
            footerFound = true;
            consumedBlockIds.push_back(freeBlocks[j]);
            break;
        } else {
            outFile.write(reinterpret_cast<char*>(nextBuffer.data()), nextBuffer.size());
            bytesWritten += nextBuffer.size();
            consumedBlockIds.push_back(freeBlocks[j]);
        }
    }
    outFile.close();
    return footerFound ? ExtractResult::Full : ExtractResult::Partial;
}
