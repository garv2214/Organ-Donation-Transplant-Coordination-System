#include "services/audit_service.h"
#include "utils/uuid_generator.h"
#include "utils/date_utils.h"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <openssl/sha.h>

namespace OrganTransplantSystem {
namespace Services {

AuditService::AuditService() 
    : logger_(std::make_unique<Core::Logger>()), config_(std::make_unique<Core::Configuration>()),
      enableHashChain_(true), enableRealTimeVerification_(false),
      maxAuditLogs_(100000), verificationIntervalMinutes_(60),
      batchSize_(50), batchTimeoutSeconds_(30),
      lastVerificationResult_(false) {
    updateAuditConfiguration();
    logger_->info("AuditService initialized");
}

AuditService::AuditService(std::unique_ptr<Core::Configuration> config)
    : logger_(std::make_unique<Core::Logger>()), config_(std::move(config)),
      enableHashChain_(true), enableRealTimeVerification_(false),
      maxAuditLogs_(100000), verificationIntervalMinutes_(60),
      batchSize_(50), batchTimeoutSeconds_(30),
      lastVerificationResult_(false) {
    updateAuditConfiguration();
    logger_->info("AuditService initialized with custom configuration");
}

bool AuditService::logAction(Models::AuditLog::ActionType action, const std::string& description,
                           const std::string& userId, Models::AuditLog::UserType userType,
                           const std::string& entityId, const std::string& entityType) {
    try {
        std::lock_guard<std::mutex> lock(auditMutex_);
        
        // Create audit log entry
        Models::AuditLog auditLog(action, description, userId, userType, entityId, entityType);
        
        // Add to hash chain if enabled
        if (enableHashChain_) {
            auditLog.setPreviousHash(lastHash_);
            auditLog.updateHash();
            lastHash_ = auditLog.getHash();
        }
        
        // Generate log ID
        std::string logId = generateLogId();
        auditLog.setId(logId);
        
        // Store audit log
        auditLogs_.push_back(std::make_unique<Models::AuditLog>(auditLog));
        
        // Update indexes
        addLogToIndexes(logId, auditLog);
        
        // Add to batch for processing
        if (batchSize_ > 1) {
            pendingLogs_.push_back(std::make_unique<Models::AuditLog>(auditLog));
            if (pendingLogs_.size() >= static_cast<size_t>(batchSize_)) {
                flushPendingLogs();
            }
        }
        
        // Real-time verification if enabled
        if (enableRealTimeVerification_) {
            verifyLogIntegrity(logId);
        }
        
        logger_->debug("Audit action logged: " + Models::AuditLog::actionTypeToString(action) + " by " + userId);
        return true;
        
    } catch (const std::exception& e) {
        logger_->error("Exception logging audit action: " + std::string(e.what()));
        return false;
    }
}

bool AuditService::logSystemEvent(const std::string& event, const std::string& details) {
    return logAction(Models::AuditLog::ActionType::SYSTEM_EVENT, details, "SYSTEM", 
                    Models::AuditLog::UserType::SYSTEM, "", "SYSTEM");
}

bool AuditService::logUserAction(const std::string& userId, const std::string& action, const std::string& details) {
    return logAction(Models::AuditLog::ActionType::USER_ACTION, details, userId, 
                    Models::AuditLog::UserType::USER, "", "USER");
}

bool AuditService::logDataModification(const std::string& entityId, const std::string& entityType,
                                     const std::string& operation, const std::string& oldValue,
                                     const std::string& newValue, const std::string& userId) {
    std::stringstream description;
    description << operation << " on " << entityType << " (" << entityId << ")";
    if (!oldValue.empty() && !newValue.empty()) {
        description << ": " << oldValue << " -> " << newValue;
    }
    
    return logAction(Models::AuditLog::ActionType::DATA_MODIFICATION, description.str(), 
                    userId, Models::AuditLog::UserType::USER, entityId, entityType);
}

bool AuditService::logSecurityEvent(const std::string& event, const std::string& details, const std::string& userId) {
    return logAction(Models::AuditLog::ActionType::SECURITY_EVENT, details, userId, 
                    Models::AuditLog::UserType::USER, "", "SECURITY");
}

bool AuditService::logComplianceEvent(const std::string& regulation, const std::string& action, const std::string& userId) {
    std::stringstream description;
    description << "Compliance action: " << action << " under " << regulation;
    
    return logAction(Models::AuditLog::ActionType::COMPLIANCE_ACTION, description.str(), 
                    userId, Models::AuditLog::UserType::ADMIN, "", "COMPLIANCE");
}

std::vector<std::unique_ptr<Models::AuditLog>> AuditService::getRecentLogs(int count) const {
    std::vector<std::unique_ptr<Models::AuditLog>> recentLogs;
    
    if (count <= 0) {
        return recentLogs;
    }
    
    std::lock_guard<std::mutex> lock(auditMutex_);
    
    int startIndex = std::max(0, static_cast<int>(auditLogs_.size()) - count);
    
    for (int i = startIndex; i < static_cast<int>(auditLogs_.size()); ++i) {
        recentLogs.push_back(std::make_unique<Models::AuditLog>(*auditLogs_[i]));
    }
    
    return recentLogs;
}

std::vector<std::unique_ptr<Models::AuditLog>> AuditService::getLogsByUser(const std::string& userId) const {
    std::vector<std::unique_ptr<Models::AuditLog>> userLogs;
    
    std::lock_guard<std::mutex> lock(auditMutex_);
    
    auto it = userIdToLogIds_.find(userId);
    if (it != userIdToLogIds_.end()) {
        for (const auto& logId : it->second) {
            // Find the log by ID
            for (const auto& log : auditLogs_) {
                if (log->getId() == logId) {
                    userLogs.push_back(std::make_unique<Models::AuditLog>(*log));
                    break;
                }
            }
        }
    }
    
    return userLogs;
}

std::vector<std::unique_ptr<Models::AuditLog>> AuditService::getLogsByEntity(const std::string& entityId) const {
    std::vector<std::unique_ptr<Models::AuditLog>> entityLogs;
    
    std::lock_guard<std::mutex> lock(auditMutex_);
    
    auto it = entityIdToLogId_.find(entityId);
    if (it != entityIdToLogId_.end()) {
        // Find the log by ID
        for (const auto& log : auditLogs_) {
            if (log->getId() == it->second) {
                entityLogs.push_back(std::make_unique<Models::AuditLog>(*log));
                break;
            }
        }
    }
    
    return entityLogs;
}

AuditIntegrityStatus AuditService::verifyLogIntegrity(const std::string& logId) const {
    std::lock_guard<std::mutex> lock(auditMutex_);
    
    // Find the log
    for (const auto& log : auditLogs_) {
        if (log->getId() == logId) {
            // Verify hash
            std::string calculatedHash = calculateLogHash(*log);
            if (calculatedHash == log->getHash()) {
                updateLogIntegrityStatus(logId, AuditIntegrityStatus::VERIFIED);
                return AuditIntegrityStatus::VERIFIED;
            } else {
                updateLogIntegrityStatus(logId, AuditIntegrityStatus::TAMPERED);
                return AuditIntegrityStatus::TAMPERED;
            }
        }
    }
    
    return AuditIntegrityStatus::UNKNOWN;
}

ChainValidationResult AuditService::verifyHashChain() const {
    ChainValidationResult result;
    
    std::lock_guard<std::mutex> lock(auditMutex_);
    
    if (auditLogs_.size() <= 1) {
        result.validationMessage = "Insufficient logs for chain validation";
        return result;
    }
    
    // Validate hash chain
    for (size_t i = 0; i < auditLogs_.size(); ++i) {
        const auto& currentLog = auditLogs_[i];
        
        // Check hash
        std::string calculatedHash = calculateLogHash(*currentLog);
        if (calculatedHash != currentLog->getHash()) {
            result.isValid = false;
            result.failedLogId = currentLog->getId();
            result.expectedHash = calculatedHash;
            result.actualHash = currentLog->getHash();
            result.validationMessage = "Hash mismatch for log " + currentLog->getId();
            return result;
        }
        
        // Check chain continuity (except for first log)
        if (i > 0) {
            const auto& previousLog = auditLogs_[i-1];
            if (currentLog->getPreviousHash() != previousLog->getHash()) {
                result.isValid = false;
                result.failedLogId = currentLog->getId();
                result.validationMessage = "Chain break between logs " + previousLog->getId() + " and " + currentLog->getId();
                return result;
            }
        }
    }
    
    result.validationMessage = "Hash chain validation successful";
    return result;
}

AuditStatistics AuditService::getAuditStatistics() const {
    AuditStatistics stats;
    
    std::lock_guard<std::mutex> lock(auditMutex_);
    
    stats.totalLogs = static_cast<int>(auditLogs_.size());
    
    // Calculate statistics
    for (const auto& log : auditLogs_) {
        // Count by user type
        std::string userType = Models::AuditLog::userTypeToString(log->getUserType());
        stats.logsByUserType[userType]++;
        
        // Count by action type
        std::string actionType = Models::AuditLog::actionTypeToString(log->getActionType());
        stats.logsByActionType[log->getActionType()]++;
        
        // Count by entity type
        if (!log->getEntityType().empty()) {
            stats.logsByEntityType[log->getEntityType()]++;
        }
        
        // Count system logs
        if (log->getUserType() == Models::AuditLog::UserType::SYSTEM) {
            stats.systemLogs++;
        }
        
        // Check for warnings and errors in description
        std::string desc = log->getDescription();
        if (desc.find("WARNING") != std::string::npos || desc.find("warning") != std::string::npos) {
            stats.warningLogs++;
        }
        if (desc.find("ERROR") != std::string::npos || desc.find("error") != std::string::npos) {
            stats.errorLogs++;
        }
    }
    
    // Calculate integrity status
    bool allVerified = true;
    for (const auto& log : auditLogs_) {
        if (verifyLogIntegrity(log->getId()) != AuditIntegrityStatus::VERIFIED) {
            allVerified = false;
            stats.verificationFailedLogs++;
        }
    }
    
    stats.overallIntegrity = allVerified ? AuditIntegrityStatus::VERIFIED : 
                                          AuditIntegrityStatus::CORRUPTED;
    
    return stats;
}

bool AuditService::flushPendingLogs() {
    std::lock_guard<std::mutex> lock(batchMutex_);
    
    if (pendingLogs_.empty()) {
        return true;
    }
    
    // Process pending logs (in a real implementation, this would write to persistent storage)
    for (auto& log : pendingLogs_) {
        // Process log batch
        logger_->debug("Processing batch audit log: " + log->getId());
    }
    
    pendingLogs_.clear();
    return true;
}

std::string AuditService::calculateLogHash(const Models::AuditLog& log) const {
    // Simple hash calculation for demonstration
    // In production, use a proper cryptographic hash function
    std::stringstream ss;
    ss << log.getTimestamp() << log.getActionType() << log.getDescription() 
       << log.getUserId() << log.getUserType() << log.getEntityId() 
       << log.getEntityType() << log.getPreviousHash();
    
    std::string data = ss.str();
    
    // Use SHA256 if available, otherwise simple hash
    #ifdef USE_OPENSSL
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256(reinterpret_cast<const unsigned char*>(data.c_str()), data.length(), hash);
    
    std::stringstream hashSS;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i) {
        hashSS << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
    }
    return hashSS.str();
    #else
    // Simple hash fallback
    size_t hash = 0;
    for (char c : data) {
        hash = hash * 31 + c;
    }
    return std::to_string(hash);
    #endif
}

void AuditService::updateAuditConfiguration() {
    enableHashChain_ = config_->getBool("audit.enable_hash_chain", true);
    enableRealTimeVerification_ = config_->getBool("audit.real_time_verification", false);
    maxAuditLogs_ = config_->getInt("audit.max_logs", 100000);
    verificationIntervalMinutes_ = config_->getInt("audit.verification_interval", 60);
    batchSize_ = config_->getInt("audit.batch_size", 50);
    batchTimeoutSeconds_ = config_->getInt("audit.batch_timeout", 30);
}

void AuditService::addLogToIndexes(const std::string& logId, const Models::AuditLog& log) {
    userIdToLogIds_[log.getUserId()].push_back(logId);
    
    if (!log.getEntityId().empty()) {
        entityIdToLogId_[log.getEntityId()] = logId;
    }
    
    actionTypeToLogIds_[log.getActionType()].push_back(logId);
}

void AuditService::updateLogIntegrityStatus(const std::string& logId, AuditIntegrityStatus status) const {
    logIntegrityStatus_[logId] = status;
}

std::string AuditService::generateLogId() const {
    return Utils::UUIDGenerator::generateEntityID("AUD");
}

} // namespace Services
} // namespace OrganTransplantSystem

