
#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <fstream>
#include <sstream>
#include <iomanip>

namespace OrganTransplantSystem {
namespace Core {

/**
 * @brief System logger for centralized logging
 * Provides different log levels and file output capabilities
 */
class Logger {
public:
    enum class Level {
        DEBUG,
        INFO,
        WARNING,
        ERROR,
        CRITICAL
    };

private:
    Level currentLevel_;
    std::string logFilePath_;
    bool consoleOutput_;
    bool fileOutput_;

public:
    Logger(Level level = Level::INFO, const std::string& logFile = "system.log")
        : currentLevel_(level), logFilePath_(logFile), consoleOutput_(true), fileOutput_(true) {}

    void setLevel(Level level) { currentLevel_ = level; }
    void setLogFile(const std::string& path) { logFilePath_ = path; }
    void enableConsoleOutput(bool enable) { consoleOutput_ = enable; }
    void enableFileOutput(bool enable) { fileOutput_ = enable; }

    void log(Level level, const std::string& message, const std::string& component = "SYSTEM") {
        if (level < currentLevel_) return;

        std::string timestamp = getCurrentTimestamp();
        std::string levelStr = levelToString(level);
        
        std::stringstream logEntry;
        logEntry << "[" << timestamp << "] [" << levelStr << "] [" << component << "] " << message;

        std::string logMessage = logEntry.str();

        if (consoleOutput_) {
            std::cout << logMessage << std::endl;
        }

        if (fileOutput_) {
            writeToFile(logMessage);
        }
    }

    void debug(const std::string& message, const std::string& component = "SYSTEM") {
        log(Level::DEBUG, message, component);
    }

    void info(const std::string& message, const std::string& component = "SYSTEM") {
        log(Level::INFO, message, component);
    }

    void warning(const std::string& message, const std::string& component = "SYSTEM") {
        log(Level::WARNING, message, component);
    }

    void error(const std::string& message, const std::string& component = "SYSTEM") {
        log(Level::ERROR, message, component);
    }

    void critical(const std::string& message, const std::string& component = "SYSTEM") {
        log(Level::CRITICAL, message, component);
    }

private:
    std::string getCurrentTimestamp() {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()) % 1000;
        
        std::stringstream ss;
        ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        ss << "." << std::setfill('0') << std::setw(3) << ms.count();
        return ss.str();
    }

    std::string levelToString(Level level) {
        switch (level) {
            case Level::DEBUG: return "DEBUG";
            case Level::INFO: return "INFO";
            case Level::WARNING: return "WARNING";
            case Level::ERROR: return "ERROR";
            case Level::CRITICAL: return "CRITICAL";
            default: return "UNKNOWN";
        }
    }

    void writeToFile(const std::string& message) {
        std::ofstream file(logFilePath_, std::ios::app);
        if (file.is_open()) {
            file << message << std::endl;
            file.close();
        }
    }
};

} // namespace Core
} // namespace OrganTransplantSystem

