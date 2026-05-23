#include <iostream>
#include <string>
#include <chrono>
#include "RecoveryEngine.h"

#include "Logger.h"

void printUsage() {
    std::cout << "Usage: DeepScanRecover <disk_image> [block_size|auto]\n"
              << "Example: DeepScanRecover \\\\.\\F: auto\n";
}

int main(int argc, char** argv) {
    Logger::getInstance().init();

    if (argc < 2) {
        printUsage();
        return 1;
    }

    std::string imagePath = argv[1];
    uint32_t blockSize = 0;
    
    if (argc >= 3) {
        std::string arg2 = argv[2];
        if (arg2 != "auto") {
            try {
                blockSize = std::stoul(arg2);
            } catch (std::exception&) {
                std::cerr << "Invalid block size provided. Use a number or 'auto'.\n";
                return 1;
            }
        }
    }

    // Pass blockSize to engine. If it's 0, the engine will statistically deduce it during init().
    RecoveryEngine engine(imagePath, blockSize);
    if (!engine.init()) {
        std::cerr << "Engine failed to initialize.\n";
        return 1;
    }

    auto startTime = std::chrono::high_resolution_clock::now();
    
    engine.runScan();
    
    auto endTime = std::chrono::high_resolution_clock::now();
    auto durationMs = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
    double durationSec = durationMs / 1000.0;
    
    Logger::getInstance().info("Deep scan completed in " + std::to_string(durationSec) + " seconds.");

    return 0;
}
