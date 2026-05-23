#pragma once
#include <string>
#include <fstream>
#include <mutex>

class Logger {
public:
    static Logger& getInstance();

    // Initialize the logger (creates log_<timestamp>.log, handles rotation)
    void init();

    // Logging methods
    void info(const std::string& message);
    void success(const std::string& message);
    void warning(const std::string& message);
    void error(const std::string& message);
    
    // Progress update (only prints to console, does NOT write to file to avoid spam)
    void progress(const std::string& message);

private:
    Logger() = default;
    ~Logger();
    
    // Non-copyable
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    void logToFileAndConsole(const std::string& level, const std::string& message);
    void rotateLogIfNeeded();
    void cleanOldLogs();
    std::string currentTimestamp() const;

    std::string m_logFilePath;
    std::ofstream m_logFile;
    std::mutex m_mutex;
    const size_t MAX_LOG_SIZE = 5 * 1024 * 1024; // 5 MB
};
