#pragma once

#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <map>
#include <chrono>
#include <functional>
#include <mutex>
#include "models/audit_log.h"
#include "core/logger.h"
#include "core/configuration.h"

namespace OrganTransplantSystem {
namespace Services {

/**
 * @brief Audit Integrity Status
 * Represents the integrity status of audit logs
 */
enum class AuditIntegrityStatus {
    VERIFIED,           // Audit log is intact and verified
    TAMPERED,          // Audit log has been tampered with
    CORRUPTED,         // Audit log is corrupted
    INCOMPLETE,        // Audit log is incomplete
    VERIFICATION_FAILED, // Verification process failed
    UNKNOWN            // Integrity status unknown
};

/**
 * @brief Audit Query Structure
 * For searching and filtering audit logs
 */
struct AuditQuery {
    std::string userId;
    std::string entityId;
    std::string entityType;
    Models::AuditLog::ActionType actionType;
    std::string startDate;
    std::string endDate;
    std::vector<std::string> actionTypes;
    std::string searchText;
    bool includeSystemActions;
    int maxResults;
    int offset;
    
    AuditQuery() : actionType(Models::AuditLog::ActionType::UNKNOWN),
                   includeSystemActions(true),
                   maxResults(100),
                   offset(0) {}
};

/**
 * @brief Audit Statistics
 * Contains audit-related statistics and metrics
 */
struct AuditStatistics {
    int totalLogs;
    int systemLogs;
    int userLogs;
    int warningLogs;
    int errorLogs;
    int verificationFailedLogs;
    std::map<Models::AuditLog::ActionType, int> logsByActionType;
    std::map<std::string, int> logsByUserType;
    std::map<std::string, int> logsByEntityType;
    std::string oldestLogDate;
    std::string newestLogDate;
    double averageLogsPerDay;
    AuditIntegrityStatus overallIntegrity;
};

/**
 * @brief Audit Chain Validation Result
 * Result of hash chain validation
 */
struct ChainValidationResult {
    bool isValid;
    std::string failedLogId;
    std::string expectedHash;
    std::string actualHash;
    std::string validationMessage;
    std::vector<std::string> corruptedLogIds;
    std::vector<std::string> missingLogIds;
    
    ChainValidationResult() : isValid(true), failedLogId(""),
                              expectedHash(""), actualHash("") {}
};

/**
 * @brief Audit & Integrity Service
 * Provides immutable audit logging with hash-based tamper detection
 */
class AuditService {
private:
    std::unique_ptr<Logger> logger_;
    std::unique_ptr<Configuration> config_;
    
    // Audit storage and management
    std::vector<std::unique_ptr<Models::AuditLog>> auditLogs_;
    std::map<std::string, std::vector<std::string>> userIdToLogIds_;
    std::map<std::string, std::string> entityIdToLogId_;
    std::map<Models::AuditLog::ActionType, std::vector<std::string>> actionTypeToLogIds_;
    
    // Hash chain management
    std::string lastHash_;
    std::mutex auditMutex_;
    bool enableHashChain_;
    bool enableRealTimeVerification_;
    int maxAuditLogs_;
    int verificationIntervalMinutes_;
    
    // Verification and integrity checking
    mutable std::map<std::string, AuditIntegrityStatus> logIntegrityStatus_;
    mutable std::string lastVerificationTimestamp_;
    mutable bool lastVerificationResult_;
    
    // Batch operations
    std::vector<std::unique_ptr<Models::AuditLog>> pendingLogs_;
    std::mutex batchMutex_;
    int batchSize_;
    int batchTimeoutSeconds_;
    
public:
    AuditService();
    explicit AuditService(std::unique_ptr<Configuration> config);
    ~AuditService() = default;

    // Core Audit Operations
    bool logAction(Models::AuditLog::ActionType action, const std::string& description,
                   const std::string& userId, Models::AuditLog::UserType userType,
                   const std::string& entityId = "", const std::string& entityType = "");
    
    bool logSystemEvent(const std::string& event, const std::string& details);
    bool logUserAction(const std::string& userId, const std::string& action, const std::string& details);
    bool logDataModification(const std::string& entityId, const std::string& entityType,
                           const std::string& operation, const std::string& oldValue,
                           const std::string& newValue, const std::string& userId);
    bool logSecurityEvent(const std::string& event, const std::string& details, const std::string& userId);
    bool logComplianceEvent(const std::string& regulation, const std::string& action, const std::string& userId);
    
    // Batch Audit Operations
    bool logBatchActions(const std::vector<std::pair<Models::AuditLog, std::string>>& actions);
    bool flushPendingLogs();
    void setBatchSize(int size);
    void setBatchTimeout(int timeoutSeconds);
    
    // Audit Query and Search
    std::vector<std::unique_ptr<Models::AuditLog>> queryLogs(const AuditQuery& query) const;
    std::vector<std::unique_ptr<Models::AuditLog>> getLogsByUser(const std::string& userId) const;
    std::vector<std::unique_ptr<Models::AuditLog>> getLogsByEntity(const std::string& entityId) const;
    std::vector<std::unique_ptr<Models::AuditLog>> getLogsByActionType(Models::AuditLog::ActionType actionType) const;
    std::vector<std::unique_ptr<Models::AuditLog>> getLogsByDateRange(const std::string& startDate, const std::string& endDate) const;
    std::vector<std::unique_ptr<Models::AuditLog>> getRecentLogs(int count = 100) const;
    std::vector<std::unique_ptr<Models::AuditLog>> getSystemLogs() const;
    
    // Audit Filtering and Search
    std::vector<std::unique_ptr<Models::AuditLog>> searchLogs(const std::string& searchText) const;
    std::vector<std::unique_ptr<Models::AuditLog>> filterLogs(const std::vector<Models::AuditLog::ActionType>& actionTypes) const;
    std::vector<std::unique_ptr<Models::AuditLog>> getCriticalLogs() const;
    std::vector<std::unique_ptr<Models::AuditLog>> getWarningLogs() const;
    std::vector<std::unique_ptr<Models::AuditLog>> getErrorLogs() const;
    
    // Integrity Verification
    AuditIntegrityStatus verifyLogIntegrity(const std::string& logId) const;
    ChainValidationResult verifyHashChain() const;
    bool verifySingleLog(const std::string& logId) const;
    std::vector<std::string> verifyAllLogs() const;
    bool performFullIntegrityCheck() const;
    std::vector<std::string> detectTampering() const;
    
    // Hash Chain Management
    std::string calculateLogHash(const Models::AuditLog& log) const;
    bool updateHashChain();
    std::string getLastHash() const;
    bool validateHashChain() const;
    void resetHashChain();
    std::vector<std::string> getHashChainBreakpoints() const;
    
    // Statistics and Reporting
    AuditStatistics getAuditStatistics() const;
    std::vector<std::string> generateAuditReport() const;
    std::vector<std::string> generateIntegrityReport() const;
    std::vector<std::string> generateComplianceReport() const;
    std::vector<std::string> generateSecurityReport() const;
    std::vector<std::string> generateUserActivityReport(const std::string& userId) const;
    std::vector<std::string> generateEntityHistoryReport(const std::string& entityId) const;
    
    // Data Export and Import
    std::string exportAuditLogs() const;
    bool importAuditLogs(const std::string& data);
    std::string exportLogsByDateRange(const std::string& startDate, const std::string& endDate) const;
    bool backupAuditData(const std::string& backupPath) const;
    bool restoreAuditData(const std::string& backupPath);
    
    // Archive and Cleanup
    bool archiveOldLogs(int daysToKeep);
    bool purgeLogsByDate(const std::string& beforeDate);
    bool compressOldLogs(int monthsToKeep);
    bool cleanupCorruptedLogs();
    
    // Compliance and Regulatory
    bool ensureComplianceWithRegulation(const std::string& regulation);
    std::vector<std::string> generateComplianceEvidence() const;
    bool setRetentionPolicy(int retentionDays);
    int getRetentionDays() const;
    bool isRetentionPolicyCompliant() const;
    
    // Real-time Monitoring
    bool enableRealTimeMonitoring(bool enable);
    bool setAlertThresholds(int warningThreshold, int criticalThreshold);
    void checkForSuspiciousActivity() const;
    std::vector<std::string> getAlerts() const;
    bool clearAlerts();
    
    // Configuration
    void updateAuditConfiguration();
    void setHashAlgorithm(const std::string& algorithm);
    void setVerificationInterval(int minutes);
    void setMaxAuditLogs(int max);
    bool isAuditEnabled() const;
    void enableAudit(bool enable);
    
    // Performance and Optimization
    void optimizeAuditStorage();
    void rebuildIndexes();
    void cleanupMemory();
    void setPerformanceMode(bool enable);
    
    // Service Integration
    void setIdentityService(IdentityService* service);
    void setOrganInventoryService(OrganInventoryService* service);
    void setMatchingEngine(MatchingEngine* service);
    void setTransplantWorkflowService(TransplantWorkflowService* service);
    
    // Validation and Testing
    bool validateAuditLog(const Models::AuditLog& log) const;
    bool testAuditIntegrity() const;
    std::vector<std::string> runAuditDiagnostics() const;
    
private:
    // Internal helper methods
    void addLogToIndexes(const std::string& logId, const Models::AuditLog& log);
    void removeLogFromIndexes(const std::string& logId);
    void updateLogIntegrityStatus(const std::string& logId, AuditIntegrityStatus status) const;
    
    std::string generateLogId() const;
    void batchProcessLogs();
    
    template<typename T>
    std::vector<std::unique_ptr<Models::AuditLog>> filterByPredicate(const std::function<bool(const Models::AuditLog&)>& predicate) const;
    
    std::vector<std::string> findLogsMatchingQuery(const AuditQuery& query) const;
    
    // Compliance helpers
    bool checkRetentionCompliance() const;
    bool checkIntegrityCompliance() const;
    bool checkAccessibilityCompliance() const;
    bool checkCompletenessCompliance() const;
    
    // Performance helpers
    void cleanupExpiredIndexes();
    void compactAuditStorage();
    void optimizeHashStorage();
};

} // namespace Services
} // namespace OrganTransplantSystem

