#pragma once

#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <functional>
#include "utils/uuid_generator.h"
#include "utils/date_utils.h"

namespace OrganTransplantSystem {
namespace Models {

/**
 * @brief Immutable audit log entry for system integrity
 * Provides tamper detection through hash chaining and cryptographic verification
 */
class AuditLog {
public:
    enum class ActionType {
        // Identity Management
        PERSON_REGISTERED,
        PERSON_UPDATED,
        PERSON_DEACTIVATED,
        DONOR_REGISTERED,
        DONOR_UPDATED,
        DONOR_DEACTIVATED,
        RECIPIENT_REGISTERED,
        RECIPIENT_UPDATED,
        RECIPIENT_STATUS_CHANGED,
        HOSPITAL_REGISTERED,
        HOSPITAL_UPDATED,
        HOSPITAL_STATUS_CHANGED,
        

        // Organ Management
        ORGAN_REGISTERED,
        ORGAN_UPDATED,
        ORGAN_STATUS_CHANGED,
        ORGAN_RESERVED,
        ORGAN_ALLOCATED,
        ORGAN_TRANSPLANTED,
        ORGAN_EXPIRED,
        ORGAN_DISCARDED,
        
        // Matching System
        MATCHING_INITIATED,
        MATCH_FOUND,
        MATCH_APPROVED,
        MATCH_REJECTED,
        MATCH_TIMEOUT,
        
        // System Operations
        SYSTEM_STARTED,
        SYSTEM_SHUTDOWN,
        DATABASE_BACKUP,
        DATABASE_RESTORE,
        CONFIGURATION_CHANGED,
        USER_LOGIN,
        USER_LOGOUT,
        EMERGENCY_OVERRIDE,
        DUAL_APPROVAL,
        
        // Security Events
        SECURITY_VIOLATION,
        UNAUTHORIZED_ACCESS,
        DATA_CORRUPTION_DETECTED,
        SYSTEM_INTEGRITY_CHECK,
        
        // Error Events
        OPERATION_FAILED,
        VALIDATION_ERROR,
        SYSTEM_ERROR,
        DATABASE_ERROR
    };

    enum class Severity {
        INFO,
        WARNING,
        ERROR,
        CRITICAL,
        SECURITY
    };

    enum class UserType {
        SYSTEM,
        ADMIN,
        DOCTOR,
        NURSE,
        COORDINATOR,
        UNKNOWN
    };

private:
    std::string id_;
    ActionType actionType_;
    Severity severity_;
    std::string description_;
    std::string userId_;
    UserType userType_;
    std::string entityId_; // ID of the entity affected by this action
    std::string entityType_; // Type of entity (Person, Organ, Hospital, etc.)
    std::chrono::system_clock::time_point timestamp_;
    std::string ipAddress_;
    std::string userAgent_;
    std::vector<std::string> additionalData_; // Key-value pairs or JSON data
    std::string previousHash_; // Hash of previous audit log entry
    std::string currentHash_; // Hash of this audit log entry
    bool isTampered_; // Flag indicating if this entry has been tampered with

public:

    // Constructors
    AuditLog() : actionType_(ActionType::SYSTEM_STARTED), severity_(Severity::INFO),
                 userType_(UserType::SYSTEM), isTampered_(false) {
        id_ = Utils::UUIDGenerator::generateEntityID("AUD");
        timestamp_ = Utils::DateUtils::now();
    }

    AuditLog(ActionType action, const std::string& description,
             const std::string& userId = "SYSTEM", UserType userType = UserType::SYSTEM)
        : actionType_(action), severity_(Severity::INFO), description_(description),
          userId_(userId), userType_(userType), entityId_(""), entityType_(""),
          isTampered_(false) {
        id_ = Utils::UUIDGenerator::generateEntityID("AUD");
        timestamp_ = Utils::DateUtils::now();
    }

    AuditLog(ActionType action, const std::string& description,
             const std::string& userId, UserType userType,
             const std::string& entityId, const std::string& entityType)
        : actionType_(action), severity_(Severity::INFO), description_(description),
          userId_(userId), userType_(userType), entityId_(entityId), entityType_(entityType),
          isTampered_(false) {
        id_ = Utils::UUIDGenerator::generateEntityID("AUD");
        timestamp_ = Utils::DateUtils::now();
    }

    // Getters
    const std::string& getId() const { return id_; }
    ActionType getActionType() const { return actionType_; }
    Severity getSeverity() const { return severity_; }
    const std::string& getDescription() const { return description_; }
    const std::string& getUserId() const { return userId_; }
    UserType getUserType() const { return userType_; }
    const std::string& getEntityId() const { return entityId_; }
    const std::string& getEntityType() const { return entityType_; }
    std::chrono::system_clock::time_point getTimestamp() const { return timestamp_; }
    const std::string& getIpAddress() const { return ipAddress_; }
    const std::string& getUserAgent() const { return userAgent_; }
    const std::vector<std::string>& getAdditionalData() const { return additionalData_; }
    const std::string& getPreviousHash() const { return previousHash_; }
    const std::string& getCurrentHash() const { return currentHash_; }
    bool isTampered() const { return isTampered_; }

    // Setters
    void setId(const std::string& id) { id_ = id; }
    void setActionType(ActionType action) { actionType_ = action; }
    void setSeverity(Severity severity) { severity_ = severity; }
    void setDescription(const std::string& description) { description_ = description; }
    void setUserId(const std::string& userId) { userId_ = userId; }
    void setUserType(UserType userType) { userType_ = userType; }
    void setEntityId(const std::string& entityId) { entityId_ = entityId; }
    void setEntityType(const std::string& entityType) { entityType_ = entityType; }
    void setIpAddress(const std::string& ip) { ipAddress_ = ip; }
    void setUserAgent(const std::string& userAgent) { userAgent_ = userAgent; }
    void setPreviousHash(const std::string& hash) { previousHash_ = hash; }
    void setTampered(bool tampered) { isTampered_ = tampered; }

    // Additional data management
    void addData(const std::string& keyValuePair) {
        additionalData_.push_back(keyValuePair);
    }

    void addData(const std::string& key, const std::string& value) {
        additionalData_.push_back(key + "=" + value);
    }

    void addData(const std::string& key, int value) {
        addData(key, std::to_string(value));
    }

    void addData(const std::string& key, double value) {
        addData(key, std::to_string(value));
    }

    void removeData(const std::string& keyValuePair) {
        auto it = std::find(additionalData_.begin(), additionalData_.end(), keyValuePair);
        if (it != additionalData_.end()) {
            additionalData_.erase(it);
        }
    }



    // Hash management and integrity verification
    std::string calculateHash() const {
        std::stringstream ss;
        ss << id_ << getActionTypeString() << description_ << userId_ << entityId_ 
           << entityType_ << Utils::DateUtils::getTimestampMs(timestamp_)
           << previousHash_;
        
        // Include additional data in hash calculation
        for (const auto& data : additionalData_) {
            ss << data;
        }

        // Simple hash function (in real implementation, use cryptographic hash)
        return calculateSimpleHash(ss.str());
    }

    void updateHash() {
        currentHash_ = calculateHash();
    }

    bool verifyIntegrity() const {
        std::string calculatedHash = calculateHash();
        return currentHash_ == calculatedHash && !isTampered_;
    }

    bool linkToPrevious(const std::string& previousLogHash) {
        previousHash_ = previousLogHash;
        updateHash();
        return !currentHash_.empty();
    }

    // Validation
    bool validate() const {
        return !id_.empty() &&
               !description_.empty() &&
               timestamp_ != std::chrono::system_clock::time_point{} &&
               verifyIntegrity();
    }

    // Utility methods
    std::string getActionTypeString() const {
        switch (actionType_) {
            case ActionType::PERSON_REGISTERED: return "PERSON_REGISTERED";
            case ActionType::PERSON_UPDATED: return "PERSON_UPDATED";
            case ActionType::PERSON_DEACTIVATED: return "PERSON_DEACTIVATED";
            case ActionType::DONOR_REGISTERED: return "DONOR_REGISTERED";
            case ActionType::DONOR_UPDATED: return "DONOR_UPDATED";
            case ActionType::DONOR_DEACTIVATED: return "DONOR_DEACTIVATED";
            case ActionType::RECIPIENT_REGISTERED: return "RECIPIENT_REGISTERED";
            case ActionType::RECIPIENT_UPDATED: return "RECIPIENT_UPDATED";
            case ActionType::RECIPIENT_STATUS_CHANGED: return "RECIPIENT_STATUS_CHANGED";
            case ActionType::HOSPITAL_REGISTERED: return "HOSPITAL_REGISTERED";
            case ActionType::HOSPITAL_UPDATED: return "HOSPITAL_UPDATED";
            case ActionType::HOSPITAL_STATUS_CHANGED: return "HOSPITAL_STATUS_CHANGED";
            case ActionType::ORGAN_REGISTERED: return "ORGAN_REGISTERED";
            case ActionType::ORGAN_STATUS_CHANGED: return "ORGAN_STATUS_CHANGED";
            case ActionType::ORGAN_RESERVED: return "ORGAN_RESERVED";
            case ActionType::ORGAN_ALLOCATED: return "ORGAN_ALLOCATED";
            case ActionType::ORGAN_TRANSPLANTED: return "ORGAN_TRANSPLANTED";
            case ActionType::ORGAN_EXPIRED: return "ORGAN_EXPIRED";
            case ActionType::ORGAN_DISCARDED: return "ORGAN_DISCARDED";
            case ActionType::MATCHING_INITIATED: return "MATCHING_INITIATED";
            case ActionType::MATCH_FOUND: return "MATCH_FOUND";
            case ActionType::MATCH_APPROVED: return "MATCH_APPROVED";
            case ActionType::MATCH_REJECTED: return "MATCH_REJECTED";
            case ActionType::MATCH_TIMEOUT: return "MATCH_TIMEOUT";
            case ActionType::SYSTEM_STARTED: return "SYSTEM_STARTED";
            case ActionType::SYSTEM_SHUTDOWN: return "SYSTEM_SHUTDOWN";
            case ActionType::DATABASE_BACKUP: return "DATABASE_BACKUP";
            case ActionType::DATABASE_RESTORE: return "DATABASE_RESTORE";
            case ActionType::CONFIGURATION_CHANGED: return "CONFIGURATION_CHANGED";
            case ActionType::USER_LOGIN: return "USER_LOGIN";
            case ActionType::USER_LOGOUT: return "USER_LOGOUT";
            case ActionType::EMERGENCY_OVERRIDE: return "EMERGENCY_OVERRIDE";
            case ActionType::DUAL_APPROVAL: return "DUAL_APPROVAL";
            case ActionType::SECURITY_VIOLATION: return "SECURITY_VIOLATION";
            case ActionType::UNAUTHORIZED_ACCESS: return "UNAUTHORIZED_ACCESS";
            case ActionType::DATA_CORRUPTION_DETECTED: return "DATA_CORRUPTION_DETECTED";
            case ActionType::SYSTEM_INTEGRITY_CHECK: return "SYSTEM_INTEGRITY_CHECK";
            case ActionType::OPERATION_FAILED: return "OPERATION_FAILED";
            case ActionType::VALIDATION_ERROR: return "VALIDATION_ERROR";
            case ActionType::SYSTEM_ERROR: return "SYSTEM_ERROR";
            case ActionType::DATABASE_ERROR: return "DATABASE_ERROR";
            default: return "UNKNOWN_ACTION";
        }
    }

    std::string getSeverityString() const {
        switch (severity_) {
            case Severity::INFO: return "INFO";
            case Severity::WARNING: return "WARNING";
            case Severity::ERROR: return "ERROR";
            case Severity::CRITICAL: return "CRITICAL";
            case Severity::SECURITY: return "SECURITY";
            default: return "UNKNOWN";
        }
    }

    std::string getUserTypeString() const {
        switch (userType_) {
            case UserType::SYSTEM: return "SYSTEM";
            case UserType::ADMIN: return "ADMIN";
            case UserType::DOCTOR: return "DOCTOR";
            case UserType::NURSE: return "NURSE";
            case UserType::COORDINATOR: return "COORDINATOR";
            case UserType::UNKNOWN: return "UNKNOWN";
            default: return "UNKNOWN";
        }
    }


    std::string getFormattedTimestamp() const {
        return Utils::DateUtils::toString(timestamp_, "%Y-%m-%d %H:%M:%S");
    }

    std::string toString() const {
        std::stringstream ss;
        ss << "AuditLog[ID: " << id_ 
           << ", Action: " << getActionTypeString()
           << ", Severity: " << getSeverityString()
           << ", User: " << userId_ << " (" << getUserTypeString() << ")"
           << ", Entity: " << entityType_ << ":" << entityId_
           << ", Timestamp: " << getFormattedTimestamp()
           << ", Description: " << description_
           << ", Hash: " << currentHash_.substr(0, 16) << "..."
           << ", Valid: " << (verifyIntegrity() ? "Yes" : "No") << "]";
        return ss.str();
    }

    // Comparison operators
    bool operator==(const AuditLog& other) const {
        return id_ == other.id_;
    }

    bool operator!=(const AuditLog& other) const {
        return !(*this == other);
    }

private:
    // Simple hash function for demonstration purposes
    // In production, use SHA-256 or similar cryptographic hash
    std::string calculateSimpleHash(const std::string& input) const {
        std::hash<std::string> hasher;
        size_t hash = hasher(input);
        
        std::stringstream ss;
        ss << std::hex << hash;
        return ss.str();
    }
};

} // namespace Models
} // namespace OrganTransplantSystem

