
#pragma once

#include <string>
#include <chrono>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include <iostream>
#include <optional>

namespace OrganTransplantSystem {
namespace Utils {

/**
 * @brief Date and time utilities
 * Provides various date/time operations and formatting functions
 */
class DateUtils {
public:
    using TimePoint = std::chrono::system_clock::time_point;
    using Duration = std::chrono::seconds;

    /**
     * @brief Get current system time
     * @return Current time point
     */
    static TimePoint now() {
        return std::chrono::system_clock::now();
    }

    /**
     * @brief Convert time point to string
     * @param timePoint Time point to convert
     * @param format Date format (default: "YYYY-MM-DD HH:MM:SS")
     * @return Formatted date string
     */
    static std::string toString(const TimePoint& timePoint, 
                                const std::string& format = "%Y-%m-%d %H:%M:%S") {
        auto time_t = std::chrono::system_clock::to_time_t(timePoint);
        std::tm tm_buf;
        localtime_r(&time_t, &tm_buf);

        std::stringstream ss;
        ss << std::put_time(&tm_buf, format.c_str());
        return ss.str();
    }

    /**
     * @brief Convert string to time point
     * @param dateString Date string to parse
     * @param format Expected date format
     * @return Time point or nullopt if parsing fails
     */
    static std::optional<TimePoint> fromString(const std::string& dateString,
                                               const std::string& format = "%Y-%m-%d %H:%M:%S") {
        std::tm tm_buf{};
        std::istringstream ss(dateString);
        ss >> std::get_time(&tm_buf, format.c_str());

        if (ss.fail()) {
            return std::nullopt;
        }

        time_t time_t = std::mktime(&tm_buf);
        return std::chrono::system_clock::from_time_t(time_t);
    }


    /**
     * @brief Calculate age from birth date
     * @param birthDate Birth date time point
     * @return Age in years
     */
    static int calculateAge(const TimePoint& birthDate) {
        auto current = now();
        auto duration = current - birthDate;
        auto hours = std::chrono::duration_cast<std::chrono::hours>(duration);
        return static_cast<int>(hours.count() / (365 * 24));
    }


    /**
     * @brief Calculate waiting time from registration date
     * @param registrationDate Registration date time point
     * @return Waiting time in days
     */
    static int calculateWaitingDays(const TimePoint& registrationDate) {
        auto current = now();
        auto duration = current - registrationDate;
        auto hours = std::chrono::duration_cast<std::chrono::hours>(duration);
        return static_cast<int>(hours.count() / 24);
    }

    /**
     * @brief Add days to a time point
     * @param timePoint Base time point
     * @param days Number of days to add
     * @return New time point
     */
    static TimePoint addDays(const TimePoint& timePoint, int days) {
        return timePoint + std::chrono::hours(24 * days);
    }

    /**
     * @brief Check if a date is in the past
     * @param timePoint Time point to check
     * @return true if date is in the past
     */
    static bool isInPast(const TimePoint& timePoint) {
        return timePoint < now();
    }

    /**
     * @brief Check if a date is today
     * @param timePoint Time point to check
     * @return true if date is today
     */
    static bool isToday(const TimePoint& timePoint) {
        auto current = now();
        auto current_t = std::chrono::system_clock::to_time_t(current);
        auto point_t = std::chrono::system_clock::to_time_t(timePoint);
        
        std::tm current_tm, point_tm;
        localtime_r(&current_t, &current_tm);
        localtime_r(&point_t, &point_tm);
        
        return current_tm.tm_year == point_tm.tm_year &&
               current_tm.tm_mon == point_tm.tm_mon &&
               current_tm.tm_mday == point_tm.tm_mday;
    }

    /**
     * @brief Get timestamp in milliseconds
     * @param timePoint Time point
     * @return Milliseconds since epoch
     */
    static long long getTimestampMs(const TimePoint& timePoint) {
        auto duration = timePoint.time_since_epoch();
        return std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
    }


    /**
     * @brief Format duration in human readable format
     * @param duration Duration in seconds
     * @return Formatted duration string
     */
    static std::string formatDuration(long long duration) {
        if (duration < 60) {
            return std::to_string(duration) + " seconds";
        } else if (duration < 3600) {
            return std::to_string(duration / 60) + " minutes";
        } else if (duration < 86400) {
            return std::to_string(duration / 3600) + " hours";
        } else {
            return std::to_string(duration / 86400) + " days";
        }
    }

    /**
     * @brief Get current timestamp as string
     * @return Current timestamp in "YYYY-MM-DD HH:MM:SS" format
     */
    static std::string getCurrentTimestamp() {
        return toString(now(), "%Y-%m-%d %H:%M:%S");
    }

    /**
     * @brief Parse a date string (alternative method name)
     * @param dateString Date string to parse
     * @return Time point or nullopt if parsing fails
     */
    static std::optional<TimePoint> parseDate(const std::string& dateString) {
        return fromString(dateString, "%Y-%m-%d");
    }

    /**
     * @brief Calculate time difference in hours between two timestamps
     * @param timestamp1 First timestamp
     * @param timestamp2 Second timestamp  
     * @return Time difference in hours
     */
    static double getTimeDifferenceHours(const std::string& timestamp1, const std::string& timestamp2) {
        auto time1 = fromString(timestamp1);
        auto time2 = fromString(timestamp2);
        
        if (!time1.has_value() || !time2.has_value()) {
            return 0.0;
        }
        
        auto duration = time2.value() - time1.value();
        return std::chrono::duration<double, std::chrono::hours::period>(duration).count();
    }
};

} // namespace Utils
} // namespace OrganTransplantSystem

