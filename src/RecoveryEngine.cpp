#include "RecoveryEngine.h"
#include "MathUtils.h"
#include "Logger.h"
#include <iostream>
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#include <winioctl.h>
#endif

#include "Logger.h"
#include "ThreadPool.h"
#include <thread>
#include <sstream>

RecoveryEngine::RecoveryEngine(const std::string& imagePath, uint32_t blockSize)
    : m_imagePath(imagePath), m_blockSize(blockSize), m_totalBlocks(0)
{
#ifdef _WIN32
    m_win32Handle = nullptr;
#endif
}

RecoveryEngine::~RecoveryEngine() {
    if (m_fileStream.is_open()) {
        m_fileStream.close();
    }
#ifdef _WIN32
    if (m_win32Handle) {
        CloseHandle((HANDLE)m_win32Handle);
    }
#endif
}

uint32_t RecoveryEngine::autoDetectBlockSize(uint64_t fileSize) {
    Logger::getInstance().info("Starting Statistical Offset Analysis (Sampling Phase)...");
    
    std::vector<uint64_t> detectedOffsets;
    size_t chunkSize = 1024 * 1024 * 4; // 4 MB chunk
    std::vector<uint8_t> buffer(chunkSize);
    
    uint64_t bytesScanned = 0;
    uint64_t maxScanBytes = 2ULL * 1024 * 1024 * 1024; // Scan up to 2 GB
    if (fileSize < maxScanBytes) maxScanBytes = fileSize;
    
    while (bytesScanned < maxScanBytes && detectedOffsets.size() < 100) {
        size_t bytesToRead = chunkSize;
        if (bytesScanned + chunkSize > maxScanBytes) {
            bytesToRead = maxScanBytes - bytesScanned;
        }
        
#ifdef _WIN32
        if (m_win32Handle) {
            LARGE_INTEGER offset;
            offset.QuadPart = bytesScanned;
            SetFilePointerEx((HANDLE)m_win32Handle, offset, NULL, FILE_BEGIN);
            DWORD bytesRead = 0;
            ReadFile((HANDLE)m_win32Handle, buffer.data(), (DWORD)bytesToRead, &bytesRead, NULL);
            if (bytesRead < bytesToRead) break;
        } else {
#endif
            if (!m_fileStream.is_open()) break;
            m_fileStream.seekg(bytesScanned, std::ios::beg);
            m_fileStream.read(reinterpret_cast<char*>(buffer.data()), bytesToRead);
            if (m_fileStream.gcount() >= 0 && static_cast<size_t>(m_fileStream.gcount()) < bytesToRead) break;
#ifdef _WIN32
        }
#endif

        for (size_t i = 0; i < bytesToRead; i += 512) { // Step by 512-byte physical sectors
            auto matches = m_carverManager.findMatches(buffer.data() + i, 512);
            if (!matches.empty()) {
                detectedOffsets.push_back(bytesScanned + i);
            }
        }
        
        bytesScanned += bytesToRead;
    }
    
    Logger::getInstance().info("Sampling complete. Found " + std::to_string(detectedOffsets.size()) + " file headers.");
    return MathUtils::calculateHistoricalClusterSize(detectedOffsets);
}

bool RecoveryEngine::init() {
    uint64_t fileSize = 0;

#ifdef _WIN32
    if (m_imagePath.find("\\\\.\\") == 0) {
        HANDLE hDevice = CreateFileA(m_imagePath.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
        if (hDevice == INVALID_HANDLE_VALUE) {
            Logger::getInstance().error("Failed to open raw volume: " + m_imagePath + ". Error: " + std::to_string(GetLastError()));
            return false;
        }
        m_win32Handle = hDevice;
        
        GET_LENGTH_INFORMATION lengthInfo;
        DWORD bytesReturned = 0;
        if (DeviceIoControl(hDevice, IOCTL_DISK_GET_LENGTH_INFO, NULL, 0, &lengthInfo, sizeof(lengthInfo), &bytesReturned, NULL)) {
            fileSize = lengthInfo.Length.QuadPart;
        } else {
            // Fallback for logical drives like F:
            ULARGE_INTEGER freeBytes, totalBytes, totalFreeBytes;
            std::string rootPath = m_imagePath.substr(4) + "\\";
            if (GetDiskFreeSpaceExA(rootPath.c_str(), &freeBytes, &totalBytes, &totalFreeBytes)) {
                fileSize = totalBytes.QuadPart;
            } else {
                Logger::getInstance().warning("Could not determine raw disk size. Error: " + std::to_string(GetLastError()));
            }
        }
    } else {
#endif
        m_fileStream.open(m_imagePath, std::ios::binary | std::ios::in);
        if (!m_fileStream.is_open()) {
            Logger::getInstance().error("Failed to open image file: " + m_imagePath);
            return false;
        }
        m_fileStream.seekg(0, std::ios::end);
        fileSize = m_fileStream.tellg();
        m_fileStream.seekg(0, std::ios::beg);
#ifdef _WIN32
    }
#endif
    
    if (fileSize == 0 || fileSize == (uint64_t)-1) {
        Logger::getInstance().error("Calculated file size is 0 bytes or failed.");
        return false;
    }

    if (m_blockSize == 0) {
        m_blockSize = autoDetectBlockSize(fileSize);
        Logger::getInstance().info("Statistically deduced block size: " + std::to_string(m_blockSize) + " bytes");
    }

    m_totalBlocks = fileSize / m_blockSize;
    if (fileSize % m_blockSize != 0) {
        m_totalBlocks++; // Handle partial block at end
    }

    m_blockMap = std::make_unique<BlockMap>(m_totalBlocks);
    m_cache = std::make_unique<LRUCache>(16, 512, m_blockSize); // 16 buffers, 512 blocks (2MB) each

    // Create recovered directory
    std::filesystem::create_directories("recovered");

    Logger::getInstance().info("Engine initialized. Total blocks: " + std::to_string(m_totalBlocks) + " (Size: " + std::to_string(fileSize / (1024*1024)) + " MB)");
    return true;
}

bool RecoveryEngine::readBlock(uint64_t blockIndex, std::vector<uint8_t>& buffer) {
    if (blockIndex >= m_totalBlocks) return false;
    
    // Bind readBlocksFromDisk to be called by the cache if there's a cache miss
    auto readFunc = [this](uint64_t startBlock, size_t numBlocks, std::vector<uint8_t>& outData) {
        return this->readBlocksFromDisk(startBlock, numBlocks, outData);
    };

    return m_cache->readBlock(blockIndex, buffer, readFunc);
}

bool RecoveryEngine::readBlocksFromDisk(uint64_t startBlock, size_t numBlocks, std::vector<uint8_t>& buffer) {
    if (startBlock >= m_totalBlocks) return false;
    
    // Cap numBlocks to not exceed m_totalBlocks
    if (startBlock + numBlocks > m_totalBlocks) {
        numBlocks = m_totalBlocks - startBlock;
    }
    
    size_t bytesToRead = numBlocks * m_blockSize;
    buffer.resize(bytesToRead);

#ifdef _WIN32
    if (m_win32Handle) {
        LARGE_INTEGER offset;
        offset.QuadPart = startBlock * m_blockSize;
        if (!SetFilePointerEx((HANDLE)m_win32Handle, offset, NULL, FILE_BEGIN)) return false;
        
        DWORD bytesRead = 0;
        if (!ReadFile((HANDLE)m_win32Handle, buffer.data(), (DWORD)bytesToRead, &bytesRead, NULL)) return false;
        
        if (bytesRead < bytesToRead) buffer.resize(bytesRead);
        return bytesRead > 0;
    }
#endif

    if (!m_fileStream.is_open()) return false;
    m_fileStream.seekg(startBlock * m_blockSize, std::ios::beg);
    m_fileStream.read(reinterpret_cast<char*>(buffer.data()), bytesToRead);
    
    std::streamsize bytesRead = m_fileStream.gcount();
    if (bytesRead >= 0 && static_cast<size_t>(bytesRead) < bytesToRead) buffer.resize(static_cast<size_t>(bytesRead));
    
    return bytesRead > 0;
}

void RecoveryEngine::runScan() {
    Logger::getInstance().info("Starting Step 1: Contiguous Scan...");
    step1ContiguousScan();

    Logger::getInstance().info("Starting Step 2: Fragmented Scan...");
    step2FragmentedScan();
    
    Logger::getInstance().info("Recovery completed. Check the 'recovered' directory.");
}

void RecoveryEngine::step1ContiguousScan() {
    uint64_t reportInterval = m_totalBlocks / 100;
    if (reportInterval == 0) reportInterval = 1;

    for (uint64_t i = 0; i < m_totalBlocks; ++i) {
        if (i % reportInterval == 0) {
            std::string progressMsg = "Step 1 Progress: " + std::to_string(i * 100 / m_totalBlocks) + "% (" + std::to_string(i) + " / " + std::to_string(m_totalBlocks) + " blocks)";
            Logger::getInstance().progress(progressMsg);
        }

        if (!m_blockMap->isFree(i)) continue;

        std::vector<uint8_t> buffer;
        if (!readBlock(i, buffer)) continue;

        auto matches = m_carverManager.findMatches(buffer.data(), buffer.size());
        for (auto* carver : matches) {
            uint64_t extractedBlocks = 0;
            if (carver->extractContiguous(this, i, extractedBlocks)) {
                Logger::getInstance().success("Contiguous file recovered at block " + std::to_string(i) + " [" + carver->getExtension() + "], size: " + std::to_string(extractedBlocks) + " blocks");
                m_blockMap->markAllocated(i, extractedBlocks);
                i += (extractedBlocks > 0) ? (extractedBlocks - 1) : 0; 
                break; 
            }
        }
    }
    Logger::getInstance().info("Step 1 Completed.");
}

void RecoveryEngine::step2FragmentedScan() {
    FreeBlockList freeBlocks = m_blockMap->getFreeBlocks();
    Logger::getInstance().info("Unallocated blocks left: " + std::to_string(freeBlocks.size()));
    
    if (freeBlocks.size() == 0) return;

    uint64_t totalFree = freeBlocks.size();
    uint64_t reportInterval = totalFree / 100;
    if (reportInterval == 0) reportInterval = 1;

    size_t numThreads = std::thread::hardware_concurrency();
    if (numThreads == 0) numThreads = 4;
    Logger::getInstance().info("Starting ThreadPool with " + std::to_string(numThreads/2) + " threads.");
    
    ThreadPool pool(numThreads/2); //numThreads

    for (size_t i = 0; i < freeBlocks.size(); ++i) {
        if (i % reportInterval == 0) {
            std::string progressMsg = "Step 2 Progress: " + std::to_string(i * 100 / totalFree) + "% (" + std::to_string(i) + " / " + std::to_string(totalFree) + " blocks)";
            Logger::getInstance().progress(progressMsg);
        }

        pool.enqueue([this, i, &freeBlocks]() {
            std::stringstream ss;
            ss << "[Thread " << std::this_thread::get_id() << "] Picked up task for free block index " << i << " (Physical Offset: " << freeBlocks[i] << ")";
            Logger::getInstance().info(ss.str());

            // Fast check: if another thread already consumed this block, abort early
            if (!m_blockMap->isFree(freeBlocks[i])) {
                std::stringstream ss2;
                ss2 << "[Thread " << std::this_thread::get_id() << "] Block " << freeBlocks[i] << " already allocated. Skipping.";
                Logger::getInstance().info(ss2.str());
                return;
            }

            std::vector<uint8_t> buffer;
            if (!readBlock(freeBlocks[i], buffer)) {
                std::stringstream ssEnd;
                ssEnd << "[Thread " << std::this_thread::get_id() << "] Finished task for block " << freeBlocks[i] << " (Read failed)";
                Logger::getInstance().info(ssEnd.str());
                return;
            }

            auto matches = m_carverManager.findMatches(buffer.data(), buffer.size());
            for (auto* carver : matches) {
                std::vector<uint64_t> consumedBlockIds;
                ExtractResult result = carver->extractFragmented(this, freeBlocks, i, consumedBlockIds);
                
                if (result != ExtractResult::None) {
                    // Attempt to claim the blocks atomically
                    if (m_blockMap->markAllocatedIfFree(consumedBlockIds)) {
                        if (result == ExtractResult::Full) {
                            Logger::getInstance().success("Full fragmented file recovered starting at block " + std::to_string(freeBlocks[i]) + " [" + carver->getExtension() + "], blocks used: " + std::to_string(consumedBlockIds.size()));
                        } else if (result == ExtractResult::Partial) {
                            Logger::getInstance().warning("Partial fragmented file recovered starting at block " + std::to_string(freeBlocks[i]) + " [" + carver->getExtension() + "], blocks used: " + std::to_string(consumedBlockIds.size()));
                        }
                        break; // Move to next unallocated block in the free block pool
                    } else {
                        // Collision! Another thread stole one of our blocks while we were reconstructing.
                        // We gracefully discard this false-positive result.
                    }
                }
            }
            
            std::stringstream ssEnd;
            ssEnd << "[Thread " << std::this_thread::get_id() << "] Finished task for block " << freeBlocks[i];
            Logger::getInstance().info(ssEnd.str());
        });
    }

    pool.waitAll();
    Logger::getInstance().info("Step 2 Completed.");
}
