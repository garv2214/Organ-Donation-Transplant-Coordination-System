#pragma once

#include <string>
#include <map>
#include <memory>
#include "core/logger.h"

namespace OrganTransplantSystem {
namespace Core {

/**
 * @brief System configuration manager
 * Handles all system settings and parameters
 */
class Configuration {
private:
    std::map<std::string, std::string> settings_;
    std::string configFilePath_;
    std::unique_ptr<Logger> logger_;

public:
    Configuration() : logger_(std::make_unique<Logger>()) {
        loadDefaultSettings();
    }

    explicit Configuration(const std::string& configFile) 
        : configFilePath_(configFile), logger_(std::make_unique<Logger>()) {
        loadDefaultSettings();
        loadFromFile();
    }

    void loadDefaultSettings() {
        // Database settings
        settings_["database.type"] = "sqlite";
        settings_["database.name"] = "organ_transplant.db";
        settings_["database.backup_interval"] = "3600"; // seconds
        
        // Security settings
        settings_["security.enable_audit"] = "true";
        settings_["security.enable_encryption"] = "true";
        settings_["security.hash_algorithm"] = "SHA256";
        settings_["security.access_control"] = "rbac";
        
        // Matching algorithm settings
        settings_["matching.max_distance"] = "500"; // km
        settings_["matching.urgency_weight"] = "0.4";
        settings_["matching.waiting_time_weight"] = "0.3";
        settings_["matching.distance_weight"] = "0.2";
        settings_["matching.medical_weight"] = "0.1";
        
        // System settings
        settings_["system.log_level"] = "INFO";
        settings_["system.max_retry_attempts"] = "3";
        settings_["system.emergency_timeout"] = "60"; // minutes
        settings_["system.auto_matching"] = "true";
        
        // Audit settings
        settings_["audit.retention_days"] = "2555"; // 7 years
        settings_["audit.verify_on_startup"] = "true";
    }

    bool loadFromFile() {
        // TODO: Implement JSON/XML configuration file loading
        logger_->info("Configuration file loading not yet implemented, using defaults");
        return true;
    }

    bool saveToFile() const {
        // TODO: Implement configuration file saving
        logger_->info("Configuration file saving not yet implemented");
        return true;
    }

    std::string get(const std::string& key, const std::string& defaultValue = "") const {
        auto it = settings_.find(key);
        return (it != settings_.end()) ? it->second : defaultValue;
    }

    int getInt(const std::string& key, int defaultValue = 0) const {
        std::string value = get(key);
        try {
            return std::stoi(value);
        } catch (const std::exception&) {
            return defaultValue;
        }
    }

    double getDouble(const std::string& key, double defaultValue = 0.0) const {
        std::string value = get(key);
        try {
            return std::stod(value);
        } catch (const std::exception&) {
            return defaultValue;
        }
    }

    bool getBool(const std::string& key, bool defaultValue = false) const {
        std::string value = get(key);
        if (value == "true" || value == "1" || value == "yes") {
            return true;
        } else if (value == "false" || value == "0" || value == "no") {
            return false;
        }
        return defaultValue;
    }

    void set(const std::string& key, const std::string& value) {
        settings_[key] = value;
    }

    void setInt(const std::string& key, int value) {
        set(key, std::to_string(value));
    }

    void setDouble(const std::string& key, double value) {
        set(key, std::to_string(value));
    }

    void setBool(const std::string& key, bool value) {
        set(key, value ? "true" : "false");
    }

    bool hasKey(const std::string& key) const {
        return settings_.find(key) != settings_.end();
    }

    std::map<std::string, std::string> getAllSettings() const {
        return settings_;
    }

private:
    void initializeLogger() {
        logger_ = std::make_unique<Logger>();
        std::string logLevel = get("system.log_level", "INFO");
        if (logLevel == "DEBUG") {
            logger_->setLevel(Logger::Level::DEBUG);
        } else if (logLevel == "WARNING") {
            logger_->setLevel(Logger::Level::WARNING);
        } else if (logLevel == "ERROR") {
            logger_->setLevel(Logger::Level::ERROR);
        } else {
            logger_->setLevel(Logger::Level::INFO);
        }
    }
};

} // namespace Core
} // namespace OrganTransplantSystem

