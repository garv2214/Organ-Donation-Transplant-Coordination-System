#pragma once

#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <map>
#include <chrono>
#include "models/organ.h"
#include "models/recipient.h"
#include "models/hospital.h"
#include "services/matching_engine.h"
#include "services/organ_inventory_service.h"
#include "services/identity_service.h"
#include "core/logger.h"
#include "core/configuration.h"

namespace OrganTransplantSystem {
namespace Services {

/**
 * @brief Transplant Workflow Status
 * Represents the current stage of a transplant process
 */
enum class TransplantWorkflowStatus {
    INITIATED,           // Initial matching and reservation
    UNDER_REVIEW,        // Medical and administrative review
    APPROVED,           // Initial approval obtained
    SCHEDULED,          // Transplant date scheduled
    IN_PROGRESS,        // Transplant surgery in progress
    COMPLETED,          // Transplant successfully completed
    CANCELLED,          // Transplant cancelled
    FAILED,             // Transplant failed
    ON_HOLD            // Temporarily paused
};

/**
 * @brief Approval Structure
 * Contains information about approvals and approvers
 */
struct Approval {
    std::string approverId;
    std::string approverName;
    std::string approvalType; // "MEDICAL", "ADMINISTRATIVE", "EMERGENCY"
    std::string comments;
    std::string timestamp;
    bool approved;
    std::string approvalLevel; // "PRIMARY", "SECONDARY", "EMERGENCY"
};

/**
 * @brief Transplant Schedule Information
 * Contains scheduling details for the transplant
 */
struct TransplantSchedule {
    std::string scheduledDate;
    std::string scheduledTime;
    std::string surgeonId;
    std::string operatingRoomId;
    std::string estimatedDuration; // Duration in minutes
    std::string recoveryRoomId;
    std::vector<std::string> requiredEquipment;
    std::vector<std::string> requiredStaff;
    bool backupSurgeonRequired;
    std::string backupSurgeonId;
};

/**
 * @brief Emergency Override Structure
 * Handles emergency transplant situations
 */
struct EmergencyOverride {
    bool isEmergency;
    std::string emergencyReason;
    std::string requestingDoctorId;
    std::string requestingDoctorName;
    std::string requestingHospitalId;
    std::vector<Approval> emergencyApprovals;
    std::string emergencyApprovalLevel; // "LOCAL", "REGIONAL", "NATIONAL"
    std::string overrideCode;
    std::string overrideTimestamp;
    bool overrideJustified;
    std::string overrideJustification;
};

/**
 * @brief Transplant Workflow Service
 * Manages the complete transplant workflow from matching to completion
 */
class TransplantWorkflowService {
private:

    std::unique_ptr<Core::Logger> logger_;
    std::unique_ptr<Core::Configuration> config_;
    
    // Service references
    IdentityService* identityService_;
    OrganInventoryService* organInventoryService_;
    MatchingEngine* matchingEngine_;
    
    // Active transplants tracking
    std::unordered_map<std::string, std::unique_ptr<Models::Organ>> activeTransplants_;
    std::unordered_map<std::string, TransplantWorkflowStatus> transplantStatus_;
    std::unordered_map<std::string, std::vector<Approval>> transplantApprovals_;
    std::unordered_map<std::string, TransplantSchedule> transplantSchedules_;
    std::unordered_map<std::string, EmergencyOverride> emergencyOverrides_;
    
    // Workflow configuration
    int maxReviewTimeHours_;
    int maxApprovalTimeHours_;
    int emergencyTimeoutMinutes_;
    bool dualApprovalRequired_;
    
    // Statistics
    mutable std::map<TransplantWorkflowStatus, int> workflowStatistics_;
    mutable std::map<std::string, int> dailyWorkflowCounts_;
    
public:
    TransplantWorkflowService();

    explicit TransplantWorkflowService(std::unique_ptr<Core::Configuration> config);
    ~TransplantWorkflowService() = default;

    // Core Workflow Operations
    std::string initiateTransplantWorkflow(const std::string& organId, const std::string& recipientId);
    bool advanceWorkflow(const std::string& transplantId, TransplantWorkflowStatus newStatus);
    bool completeWorkflow(const std::string& transplantId);
    bool cancelWorkflow(const std::string& transplantId, const std::string& reason);
    bool putWorkflowOnHold(const std::string& transplantId, const std::string& reason);
    
    // Workflow Status Management
    TransplantWorkflowStatus getWorkflowStatus(const std::string& transplantId) const;
    bool setWorkflowStatus(const std::string& transplantId, TransplantWorkflowStatus status);
    std::vector<std::string> getTransplantsByStatus(TransplantWorkflowStatus status) const;
    std::vector<std::string> getAllActiveTransplantIds() const;
    std::vector<std::string> getTransplantsByRecipient(const std::string& recipientId) const;
    std::vector<std::string> getTransplantsByOrgan(const std::string& organId) const;
    
    // Approval Management
    bool addApproval(const std::string& transplantId, const Approval& approval);
    bool removeApproval(const std::string& transplantId, const std::string& approverId);
    std::vector<Approval> getApprovals(const std::string& transplantId) const;
    bool hasRequiredApprovals(const std::string& transplantId) const;
    bool isFullyApproved(const std::string& transplantId) const;
    bool requestApproval(const std::string& transplantId, const std::string& approverId, 
                        const std::string& approvalType, const std::string& level);
    
    // Schedule Management
    bool scheduleTransplant(const std::string& transplantId, const TransplantSchedule& schedule);
    bool rescheduleTransplant(const std::string& transplantId, const std::string& newDate, 
                             const std::string& newTime);
    bool cancelScheduledTransplant(const std::string& transplantId);
    TransplantSchedule getSchedule(const std::string& transplantId) const;
    bool updateScheduleDetails(const std::string& transplantId, const TransplantSchedule& schedule);
    
    // Emergency Override Management
    bool initiateEmergencyOverride(const std::string& transplantId, const EmergencyOverride& emergency);
    bool approveEmergencyOverride(const std::string& transplantId, const std::string& approverId, 
                                 bool approved, const std::string& comments);
    bool validateEmergencyOverride(const std::string& transplantId);
    EmergencyOverride getEmergencyOverride(const std::string& transplantId) const;
    bool isEmergencyOverrideActive(const std::string& transplantId) const;
    std::vector<std::string> getEmergencyTransplants() const;
    
    // Medical Coordination
    bool assignSurgeon(const std::string& transplantId, const std::string& surgeonId);
    bool assignOperatingRoom(const std::string& transplantId, const std::string& roomId);
    bool assignRecoveryRoom(const std::string& transplantId, const std::string& roomId);
    bool addRequiredStaff(const std::string& transplantId, const std::vector<std::string>& staffIds);
    bool addRequiredEquipment(const std::string& transplantId, const std::vector<std::string>& equipmentIds);
    
    // Workflow Monitoring and Alerts
    bool checkWorkflowTimeouts();
    std::vector<std::string> getTransplantsAwaitingApproval() const;
    std::vector<std::string> getTransplantsAwaitingScheduling() const;
    std::vector<std::string> getTransplantsOverdueForApproval() const;
    std::vector<std::string> getTransplantsOverdueForScheduling() const;
    
    // Quality Assurance
    bool validateWorkflowIntegrity(const std::string& transplantId) const;
    bool validateApprovalChain(const std::string& transplantId) const;
    bool validateScheduleIntegrity(const std::string& transplantId) const;
    std::vector<std::string> getWorkflowValidationReport(const std::string& transplantId) const;
    
    // Reporting and Analytics
    std::vector<std::string> generateWorkflowReport() const;
    std::vector<std::string> generateApprovalReport() const;
    std::vector<std::string> generateEmergencyReport() const;
    std::vector<std::string> generateSchedulingReport() const;
    
    // Statistics
    std::map<TransplantWorkflowStatus, int> getWorkflowStatistics() const;
    int getTransplantCountToday() const;
    int getTransplantCountThisWeek() const;
    int getTransplantCountThisMonth() const;
    double getAverageWorkflowTime() const;
    std::map<std::string, int> getTransplantsByHospital() const;
    
    // Integration with Matching Engine
    bool initiateAutomaticMatchingWorkflow(const std::string& organId);
    bool processMatchingResult(const std::string& organId, const MatchingResult& match);
    bool updateMatchBasedOnWorkflow(const std::string& transplantId, const MatchingResult& newMatch);
    
    // Service Integration
    void setIdentityService(IdentityService* service);
    void setOrganInventoryService(OrganInventoryService* service);
    void setMatchingEngine(MatchingEngine* service);
    
    // Configuration
    void updateWorkflowConfiguration();
    void setReviewTimeouts(int reviewHours, int approvalHours);
    void setEmergencyTimeout(int emergencyMinutes);
    void setDualApprovalRequired(bool required);
    
    // Workflow Notifications
    bool sendApprovalRequest(const std::string& transplantId, const std::string& approverId);
    bool sendScheduleReminder(const std::string& transplantId);
    bool sendStatusUpdate(const std::string& transplantId, TransplantWorkflowStatus oldStatus, 
                         TransplantWorkflowStatus newStatus);
    bool sendEmergencyAlert(const std::string& transplantId);
    
    // Data Management
    std::string exportWorkflowData() const;
    bool importWorkflowData(const std::string& data);
    bool archiveCompletedWorkflow(const std::string& transplantId);
    
    // Workflow Templates
    bool createWorkflowTemplate(const std::string& organType, const std::vector<std::string>& requiredApprovals);
    std::vector<std::string> getWorkflowTemplate(const std::string& organType) const;
    bool applyWorkflowTemplate(const std::string& transplantId, const std::string& organType);
    
    // Multi-Organ Workflows
    bool initiateMultiOrganWorkflow(const std::vector<std::string>& organIds, const std::string& recipientId);
    bool linkWorkflows(const std::string& primaryTransplantId, const std::string& secondaryTransplantId);
    bool synchronizeMultiOrganWorkflow(const std::string& primaryTransplantId);
    
private:
    // Internal helper methods
    void logWorkflowEvent(const std::string& transplantId, const std::string& event, 
                         const std::string& details, const std::string& userId = "SYSTEM");
    
    std::string generateTransplantId() const;
    void updateWorkflowStatistics(TransplantWorkflowStatus status, bool increment = true);
    void checkAndUpdateTimeoutStatuses();
    
    bool validateTransplantId(const std::string& transplantId) const;
    bool validateWorkflowTransition(TransplantWorkflowStatus currentStatus, TransplantWorkflowStatus newStatus) const;
    
    std::vector<std::string> getRequiredApprovalTypes(Models::Organ::OrganType organType) const;
    std::vector<std::string> getRequiredApprovalTypesByStatus(TransplantWorkflowStatus status) const;
    
    void updateWorkflowTimestamp(const std::string& transplantId);
    std::string getWorkflowTimestamp(const std::string& transplantId) const;
    
    // Template helpers
    std::vector<std::string> getDefaultApprovalChain(Models::Organ::OrganType organType) const;
    std::vector<std::string> getDefaultScheduleRequirements(Models::Organ::OrganType organType) const;
};

} // namespace Services
} // namespace OrganTransplantSystem

