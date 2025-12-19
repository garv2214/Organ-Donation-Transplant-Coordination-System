#pragma once

#include <string>
#include <regex>
#include <vector>
#include <algorithm>
#include <cctype>

namespace OrganTransplantSystem {
namespace Utils {

/**
 * @brief Input validation utility
 * Provides various validation functions for system inputs
 */
class Validator {
public:
    /**
     * @brief Validate email format
     * @param email Email string to validate
     * @return true if valid email format
     */
    static bool isValidEmail(const std::string& email) {
        if (email.empty() || email.length() > 254) return false;
        
        const std::regex emailRegex(R"([a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,})");
        return std::regex_match(email, emailRegex);
    }

    /**
     * @brief Validate phone number format
     * @param phone Phone number string
     * @return true if valid phone format
     */
    static bool isValidPhone(const std::string& phone) {
        if (phone.empty()) return false;
        
        // Remove all non-digit characters
        std::string digits;
        std::copy_if(phone.begin(), phone.end(), std::back_inserter(digits),
                    [](char c) { return std::isdigit(c); });
        
        // Check length (10-15 digits)
        return digits.length() >= 10 && digits.length() <= 15;
    }

    /**
     * @brief Validate blood group format
     * @param bloodGroup Blood group string
     * @return true if valid blood group
     */
    static bool isValidBloodGroup(const std::string& bloodGroup) {
        if (bloodGroup.empty()) return false;
        
        static const std::vector<std::string> validGroups = {
            "A+", "A-", "B+", "B-", "AB+", "AB-", "O+", "O-"
        };
        
        return std::find(validGroups.begin(), validGroups.end(), bloodGroup) != validGroups.end();
    }

    /**
     * @brief Validate organ type
     * @param organType Organ type string
     * @return true if valid organ type
     */
    static bool isValidOrganType(const std::string& organType) {
        if (organType.empty()) return false;
        
        static const std::vector<std::string> validOrgans = {
            "heart", "liver", "kidney", "lung", "pancreas", "intestine", "cornea", "skin", "bone"
        };
        
        std::string lower = organType;
        std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
        
        return std::find(validOrgans.begin(), validOrgans.end(), lower) != validOrgans.end();
    }

    /**
     * @brief Validate medical record number
     * @param mrn Medical record number
     * @return true if valid MRN format
     */
    static bool isValidMedicalRecordNumber(const std::string& mrn) {
        if (mrn.empty() || mrn.length() > 20) return false;
        
        // MRN should contain only alphanumeric characters
        return std::all_of(mrn.begin(), mrn.end(), [](char c) {
            return std::isalnum(c);
        });
    }

    /**
     * @brief Validate name format
     * @param name Name string
     * @return true if valid name format
     */
    static bool isValidName(const std::string& name) {
        if (name.empty() || name.length() > 100) return false;
        
        // Name should contain only letters, spaces, hyphens, and apostrophes
        return std::all_of(name.begin(), name.end(), [](char c) {
            return std::isalpha(c) || c == ' ' || c == '-' || c == '\'';
        });
    }

    /**
     * @brief Validate age range
     * @param age Age value
     * @param minAge Minimum allowed age
     * @param maxAge Maximum allowed age
     * @return true if age is within range
     */
    static bool isValidAge(int age, int minAge = 0, int maxAge = 120) {
        return age >= minAge && age <= maxAge;
    }

    /**
     * @brief Sanitize string input
     * @param input String to sanitize
     * @return Sanitized string
     */
    static std::string sanitizeString(const std::string& input) {
        std::string result;
        result.reserve(input.length());
        
        for (char c : input) {
            if (std::isprint(static_cast<unsigned char>(c))) {
                result += c;
            }
        }
        
        return result;
    }

    /**
     * @brief Validate hospital ID format
     * @param hospitalId Hospital ID string
     * @return true if valid hospital ID
     */
    static bool isValidHospitalId(const std::string& hospitalId) {
        if (hospitalId.empty() || hospitalId.length() > 20) return false;
        
        // Hospital ID should be alphanumeric with optional hyphens
        return std::all_of(hospitalId.begin(), hospitalId.end(), [](char c) {
            return std::isalnum(c) || c == '-';
        });
    }

    /**
     * @brief Validate urgency level
     * @param urgency Urgency level string
     * @return true if valid urgency level
     */
    static bool isValidUrgencyLevel(const std::string& urgency) {
        if (urgency.empty()) return false;
        
        static const std::vector<std::string> validLevels = {
            "low", "medium", "high", "critical", "emergency"
        };
        
        std::string lower = urgency;
        std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
        
        return std::find(validLevels.begin(), validLevels.end(), lower) != validLevels.end();
    }

    /**
     * @brief Validate geographic coordinates
     * @param lat Latitude
     * @param lon Longitude
     * @return true if coordinates are valid
     */
    static bool isValidCoordinates(double lat, double lon) {
        return lat >= -90.0 && lat <= 90.0 && lon >= -180.0 && lon <= 180.0;
    }

    /**
     * @brief Validate date string format
     * @param dateString Date string
     * @param format Expected format (default: YYYY-MM-DD)
     * @return true if valid date format
     */
    static bool isValidDateFormat(const std::string& dateString, const std::string& format = "%Y-%m-%d") {
        try {
            // This is a basic format validation
            if (dateString.length() != format.length()) return false;
            
            // Check for valid separators and digit patterns
            for (size_t i = 0; i < dateString.length(); ++i) {
                if (format[i] == '-' || format[i] == '/' || format[i] == ' ') {
                    if (dateString[i] != format[i]) return false;
                } else if (format[i] == 'Y' || format[i] == 'M' || format[i] == 'D') {
                    if (!std::isdigit(dateString[i])) return false;
                }
            }
            
            return true;
        } catch (...) {
            return false;
        }
    }
};

} // namespace Utils
} // namespace OrganTransplantSystem

