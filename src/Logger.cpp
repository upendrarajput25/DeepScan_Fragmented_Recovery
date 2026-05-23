#include "Logger.h"
#include <iostream>
#include <filesystem>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <vector>
#include <algorithm>

Logger& Logger::getInstance() {
    static Logger instance;
    return instance;
}

Logger::~Logger() {
    if (m_logFile.is_open()) {
        m_logFile.close();
    }
}

void Logger::init() {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    m_logFilePath = "log_" + std::to_string(timestamp) + ".log";
    
    m_logFile.open(m_logFilePath, std::ios::out | std::ios::app);
    cleanOldLogs();
}

void Logger::cleanOldLogs() {
    std::vector<std::filesystem::path> logFiles;
    for (const auto& entry : std::filesystem::directory_iterator(".")) {
        if (entry.is_regular_file()) {
            std::string filename = entry.path().filename().string();
            if (filename.find("log_") == 0 && filename.find(".log") != std::string::npos) {
                logFiles.push_back(entry.path());
            }
        }
    }
    
    std::sort(logFiles.begin(), logFiles.end());
    
    while (logFiles.size() > 2) {
        std::filesystem::remove(logFiles.front());
        logFiles.erase(logFiles.begin());
    }
}

void Logger::rotateLogIfNeeded() {
    if (m_logFilePath.empty()) return;

    if (std::filesystem::exists(m_logFilePath)) {
        auto fileSize = std::filesystem::file_size(m_logFilePath);
        if (fileSize >= MAX_LOG_SIZE) {
            if (m_logFile.is_open()) {
                m_logFile.close();
            }
            
            auto now = std::chrono::system_clock::now();
            auto timestamp = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
            m_logFilePath = "log_" + std::to_string(timestamp) + ".log";
            
            m_logFile.open(m_logFilePath, std::ios::out | std::ios::app);
            cleanOldLogs();
        }
    }
}

std::string Logger::currentTimestamp() const {
    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
#pragma warning(suppress : 4996) // suppress localtime warning
    ss << "[" << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d %H:%M:%S") << "] ";
    return ss.str();
}

void Logger::logToFileAndConsole(const std::string& level, const std::string& message) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    rotateLogIfNeeded();
    
    std::string timestamp = currentTimestamp();
    std::string fullMessage = timestamp + level + message;
    
    // Print to console
    std::cout << "\n" << fullMessage << std::endl;
    
    // Print to file
    if (m_logFile.is_open()) {
        m_logFile << fullMessage << std::endl;
    }
}

void Logger::info(const std::string& message) {
    logToFileAndConsole("[INFO] ", message);
}

void Logger::success(const std::string& message) {
    logToFileAndConsole("[SUCCESS] ", message);
}

void Logger::warning(const std::string& message) {
    logToFileAndConsole("[WARNING] ", message);
}

void Logger::error(const std::string& message) {
    logToFileAndConsole("[ERROR] ", message);
}

void Logger::progress(const std::string& message) {
    std::lock_guard<std::mutex> lock(m_mutex);
    // Only print to console to prevent massive log file spam
    std::cout << "\r" << currentTimestamp() << message << std::flush;
}
