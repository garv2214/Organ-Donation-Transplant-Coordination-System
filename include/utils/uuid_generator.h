#pragma once

#include <string>
#include <chrono>
#include <random>
#include <sstream>
#include <iomanip>
#include <mutex>

namespace OrganTransplantSystem {
namespace Utils {

/**
 * @brief UUID Generator utility
 * Provides thread-safe unique identifier generation
 */
class UUIDGenerator {
private:
    static std::mt19937_64 generator_;
    static std::mutex mutex_;
    static bool initialized_;

public:
    /**
     * @brief Generate a new UUID v4 (random-based)
     * @return UUID string in standard format
     */
    static std::string generateUUID() {
        std::lock_guard<std::mutex> lock(mutex_);
        
        if (!initialized_) {
            std::random_device rd;
            generator_.seed(rd());
            initialized_ = true;
        }

        std::uniform_int_distribution<uint64_t> dist(0, UINT64_MAX);
        uint64_t part1 = dist(generator_);
        uint64_t part2 = dist(generator_);

        std::stringstream ss;
        ss << std::hex << std::setfill('0');
        ss << std::setw(16) << part1;
        ss << "-";
        ss << std::setw(4) << ((part2 >> 48) & 0x0FFF);
        ss << "-";
        ss << std::setw(4) << ((part2 >> 32) & 0x0FFF);
        ss << "-";
        ss << std::setw(4) << ((part2 >> 16) & 0x0FFF);
        ss << "-";
        ss << std::setw(16) << (part2 & 0xFFFF);

        return ss.str();
    }

    /**
     * @brief Generate a short UUID (8 characters)
     * @return Short UUID string
     */
    static std::string generateShortUUID() {
        std::lock_guard<std::mutex> lock(mutex_);
        
        if (!initialized_) {
            std::random_device rd;
            generator_.seed(rd());
            initialized_ = true;
        }

        std::uniform_int_distribution<uint32_t> dist(0, UINT32_MAX);
        uint32_t value = dist(generator_);

        std::stringstream ss;
        ss << std::hex << std::setfill('0') << std::setw(8) << value;
        return ss.str();
    }

    /**
     * @brief Generate an entity-specific ID
     * @param prefix Entity type prefix (e.g., "DON", "REC", "HOS")
     * @param length Total ID length
     * @return Entity ID with prefix
     */
    static std::string generateEntityID(const std::string& prefix, size_t length = 12) {
        std::string uuid = generateShortUUID();
        std::string id = prefix + "_" + uuid;
        
        if (id.length() > length) {
            id = id.substr(0, length);
        }
        
        return id;
    }

    /**
     * @brief Validate UUID format
     * @param uuid UUID string to validate
     * @return true if valid format, false otherwise
     */
    static bool isValidUUID(const std::string& uuid) {
        if (uuid.length() != 36) return false;
        
        const std::string format = "xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx";
        for (size_t i = 0; i < uuid.length(); ++i) {
            if (uuid[i] == '-') {
                if (format[i] != '-') return false;
            } else {
                if (format[i] == '-') return false;
                if (!std::isxdigit(uuid[i])) return false;
            }
        }
        return true;
    }
};

// Static member initialization
std::mt19937_64 UUIDGenerator::generator_;
std::mutex UUIDGenerator::mutex_;
bool UUIDGenerator::initialized_ = false;

} // namespace Utils
} // namespace OrganTransplantSystem

