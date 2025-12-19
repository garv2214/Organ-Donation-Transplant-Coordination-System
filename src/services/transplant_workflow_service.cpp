#include "services/transplant_workflow_service.h"
#include "utils/date_utils.h"
#include "utils/uuid_generator.h"
#include <algorithm>
#include <sstream>
#include <iomanip>

namespace OrganTransplantSystem {
namespace Services {

TransplantWorkflowService::TransplantWorkflowService() 
    : logger_(std::make_unique<Core::Logger>()), config_(std::make_unique<Core::Configuration>()),
      identityService_(nullptr), organInventoryService_(nullptr), matchingEngine_(nullptr) {
    updateWorkflowConfiguration();
    logger_->info("TransplantWorkflowService initialized");
}

TransplantWorkflowService::TransplantWorkflowService(std::unique_ptr<Core::Configuration> config)
    : logger_(std::make_unique<Core::Logger>()), config_(std::move(config)),
      identityService_(nullptr), organInventoryService_(nullptr), matchingEngine_(nullptr) {
    updateWorkflowConfiguration();
    logger_->info("TransplantWorkflowService initialized with custom configuration");
}

std::string TransplantWorkflowService::initiateTransplantWorkflow(const std::string& organId, const std::string& recipientId) {
    try {
        // Validate organ and recipient exist
        auto organ = organInventoryService_->getOrgan(organId);
        auto recipient = identityService_->getRecipient(recipientId);
        
        if (!organ) {
            logger_->error("Organ not found for workflow initiation: " + organId);
            return "";
        }
        
        if (!recipient) {
            logger_->error("Recipient not found for workflow initiation: " + recipientId);
            return "";
        }
        
        // Check organ availability
        if (organ->getStatus() != Models::Organ::Status::AVAILABLE) {
            logger_->error("Organ not available for workflow: " + organId);
            return "";
        }
        
        // Create transplant workflow
        std::string transplantId = generateTransplantId();
        
        // Create a copy of the organ for tracking
        auto organCopy = std::make_unique<Models::Organ>(*organ);
        activeTransplants_[transplantId] = std::move(organCopy);
        
        // Set initial status
        transplantStatus_[transplantId] = TransplantWorkflowStatus::INITIATED;
        
        // Reserve the organ
        organInventoryService_->reserveOrgan(organId, recipientId);
        
        // Create default approval chain based on organ type
        auto requiredApprovals = getDefaultApprovalChain(organ->getOrganType());
        
        // Log the initiation
        logWorkflowEvent(transplantId, "WORKFLOW_INITIATED", 
                        "Transplant workflow initiated: Organ " + organId + " -> Recipient " + recipientId);
        
        // Find best match to confirm compatibility
        auto match = matchingEngine_->findBestMatch(organId);
        if (!match.success) {
            logger_->warning("No match found for organ " + organId + " during workflow initiation");
        } else if (match.recipientId != recipientId) {
            logger_->warning("Match found different recipient for organ " + organId);
        }
        
        logger_->info("Transplant workflow initiated successfully: " + transplantId);
        return transplantId;
        
    } catch (const std::exception& e) {
        logger_->error("Exception during workflow initiation: " + std::string(e.what()));
        return "";
    }
}

bool TransplantWorkflowService::advanceWorkflow(const std::string& transplantId, TransplantWorkflowStatus newStatus) {
    try {
        if (!validateTransplantId(transplantId)) {
            return false;
        }
        
        auto currentStatus = transplantStatus_[transplantId];
        
        // Validate workflow transition
        if (!validateWorkflowTransition(currentStatus, newStatus)) {
            logger_->error("Invalid workflow transition from " + 
                          getStatusString(currentStatus) + " to " + getStatusString(newStatus));
            return false;
        }
        
        // Update status
        transplantStatus_[transplantId] = newStatus;
        
        // Log the transition
        logWorkflowEvent(transplantId, "STATUS_CHANGED", 
                        "Workflow status changed: " + getStatusString(currentStatus) + " -> " + getStatusString(newStatus));
        
        // Update workflow statistics
        updateWorkflowStatistics(currentStatus, false); // Decrement old status
        updateWorkflowStatistics(newStatus, true); // Increment new status
        
        // Handle status-specific actions
        switch (newStatus) {
            case TransplantWorkflowStatus::UNDER_REVIEW:
                // Auto-advance to approved if all approvals are in place
                if (hasRequiredApprovals(transplantId)) {
                    advanceWorkflow(transplantId, TransplantWorkflowStatus::APPROVED);
                }
                break;
                
            case TransplantWorkflowStatus::APPROVED:
                // Send scheduling request
                sendApprovalRequest(transplantId, "COORDINATOR");
                break;
                
            case TransplantWorkflowStatus::SCHEDULED:
                // Send schedule confirmation
                sendScheduleReminder(transplantId);
                break;
                
            case TransplantWorkflowStatus::COMPLETED:
                // Update organ status to transplanted
                auto organIt = activeTransplants_.find(transplantId);
                if (organIt != activeTransplants_.end()) {
                    organInventoryService_->updateOrganStatus(organIt->second->getId(), 
                                                            Models::Organ::Status::TRANSPLANTED);
                }
                break;
                
            case TransplantWorkflowStatus::CANCELLED:
                // Release organ reservation
                auto organIt = activeTransplants_.find(transplantId);
                if (organIt != activeTransplants_.end()) {
                    organInventoryService_->releaseOrgan(organIt->second->getId());
                }
                break;
                
            default:
                break;
        }
        
        updateWorkflowTimestamp(transplantId);
        
        logger_->info("Workflow advanced successfully: " + transplantId + " -> " + getStatusString(newStatus));
        return true;
        
    } catch (const std::exception& e) {
        logger_->error("Exception during workflow advancement: " + std::string(e.what()));
        return false;
    }
}

bool TransplantWorkflowService::addApproval(const std::string& transplantId, const Approval& approval) {
    try {
        if (!validateTransplantId(transplantId)) {
            return false;
        }
        
        auto approvals = transplantApprovals_[transplantId];
        
        // Check if approver already has an approval
        for (auto& existingApproval : approvals) {
            if (existingApproval.approverId == approval.approverId) {
                existingApproval = approval; // Update existing
                logWorkflowEvent(transplantId, "APPROVAL_UPDATED", 
                               "Approval updated by " + approval.approverName);
                return true;
            }
        }
        
        // Add new approval
        approvals.push_back(approval);
        transplantApprovals_[transplantId] = approvals;
        
        logWorkflowEvent(transplantId, "APPROVAL_ADDED", 
                       "Approval added by " + approval.approverName + " (" + approval.approvalType + ")");
        
        // Check if all required approvals are now in place
        if (hasRequiredApprovals(transplantId)) {
            advanceWorkflow(transplantId, TransplantWorkflowStatus::APPROVED);
        }
        
        return true;
        
    } catch (const std::exception& e) {
        logger_->error("Exception adding approval: " + std::string(e.what()));
        return false;
    }
}

bool TransplantWorkflowService::scheduleTransplant(const std::string& transplantId, const TransplantSchedule& schedule) {
    try {
        if (!validateTransplantId(transplantId)) {
            return false;
        }
        
        // Validate schedule requirements
        if (schedule.surgeonId.empty()) {
            logger_->error("Surgeon ID required for scheduling");
            return false;
        }
        
        if (schedule.scheduledDate.empty() || schedule.scheduledTime.empty()) {
            logger_->error("Date and time required for scheduling");
            return false;
        }
        
        // Store schedule
        transplantSchedules_[transplantId] = schedule;
        
        // Advance workflow to scheduled status
        advanceWorkflow(transplantId, TransplantWorkflowStatus::SCHEDULED);
        
        logWorkflowEvent(transplantId, "TRANSPLANT_SCHEDULED", 
                       "Transplant scheduled for " + schedule.scheduledDate + " at " + schedule.scheduledTime);
        
        return true;
        
    } catch (const std::exception& e) {
        logger_->error("Exception scheduling transplant: " + std::string(e.what()));
        return false;
    }
}

bool TransplantWorkflowService::initiateEmergencyOverride(const std::string& transplantId, const EmergencyOverride& emergency) {
    try {
        if (!validateTransplantId(transplantId)) {
            return false;
        }
        
        if (!emergency.isEmergency) {
            logger_->error("Emergency override requested but emergency flag is false");
            return false;
        }
        
        // Store emergency override information
        emergencyOverrides_[transplantId] = emergency;
        
        // Advance workflow immediately to emergency approval
        advanceWorkflow(transplantId, TransplantWorkflowStatus::UNDER_REVIEW);
        
        logWorkflowEvent(transplantId, "EMERGENCY_OVERRIDE_INITIATED", 
                       "Emergency override initiated by " + emergency.requestingDoctorName);
        
        // Send emergency alerts
        sendEmergencyAlert(transplantId);
        
        logger_->info("Emergency override initiated for transplant: " + transplantId);
        return true;
        
    } catch (const std::exception& e) {
        logger_->error("Exception initiating emergency override: " + std::string(e.what()));
        return false;
    }
}

TransplantWorkflowStatus TransplantWorkflowService::getWorkflowStatus(const std::string& transplantId) const {
    auto it = transplantStatus_.find(transplantId);
    if (it != transplantStatus_.end()) {
        return it->second;
    }
    return TransplantWorkflowStatus::CANCELLED; // Default for invalid IDs
}

bool TransplantWorkflowService::hasRequiredApprovals(const std::string& transplantId) const {
    auto organIt = activeTransplants_.find(transplantId);
    if (organIt == activeTransplants_.end()) {
        return false;
    }
    
    auto requiredApprovals = getRequiredApprovalTypes(organIt->second->getOrganType());
    auto existingApprovals = transplantApprovals_.find(transplantId);
    
    if (existingApprovals == transplantApprovals_.end()) {
        return false;
    }
    
    // Check if all required approval types have been approved
    for (const auto& requiredType : requiredApprovals) {
        bool found = false;
        for (const auto& approval : existingApprovals->second) {
            if (approval.approvalType == requiredType && approval.approved) {
                found = true;
                break;
            }
        }
        if (!found) {
            return false;
        }
    }
    
    return true;
}

std::vector<Approval> TransplantWorkflowService::getApprovals(const std::string& transplantId) const {
    auto it = transplantApprovals_.find(transplantId);
    if (it != transplantApprovals_.end()) {
        return it->second;
    }
    return {};
}

void TransplantWorkflowService::updateWorkflowConfiguration() {
    maxReviewTimeHours_ = config_->getInt("workflow.max_review_time", 24);
    maxApprovalTimeHours_ = config_->getInt("workflow.max_approval_time", 12);
    emergencyTimeoutMinutes_ = config_->getInt("workflow.emergency_timeout", 60);
    dualApprovalRequired_ = config_->getBool("workflow.dual_approval_required", true);
}

void TransplantWorkflowService::setIdentityService(IdentityService* service) {
    identityService_ = service;
}

void TransplantWorkflowService::setOrganInventoryService(OrganInventoryService* service) {
    organInventoryService_ = service;
}

void TransplantWorkflowService::setMatchingEngine(MatchingEngine* service) {
    matchingEngine_ = service;
}

std::string TransplantWorkflowService::generateTransplantId() const {
    return Utils::UUIDGenerator::generateEntityId("TRP");
}

bool TransplantWorkflowService::validateTransplantId(const std::string& transplantId) const {
    return activeTransplants_.find(transplantId) != activeTransplants_.end();
}

bool TransplantWorkflowService::validateWorkflowTransition(TransplantWorkflowStatus currentStatus, TransplantWorkflowStatus newStatus) const {
    // Define valid transitions
    std::map<TransplantWorkflowStatus, std::vector<TransplantWorkflowStatus>> validTransitions = {
        {TransplantWorkflowStatus::INITIATED, {TransplantWorkflowStatus::UNDER_REVIEW, TransplantWorkflowStatus::CANCELLED}},
        {TransplantWorkflowStatus::UNDER_REVIEW, {TransplantWorkflowStatus::APPROVED, TransplantWorkflowStatus::CANCELLED, TransplantWorkflowStatus::ON_HOLD}},
        {TransplantWorkflowStatus::APPROVED, {TransplantWorkflowStatus::SCHEDULED, TransplantWorkflowStatus::CANCELLED, TransplantWorkflowStatus::ON_HOLD}},
        {TransplantWorkflowStatus::SCHEDULED, {TransplantWorkflowStatus::IN_PROGRESS, TransplantWorkflowStatus::CANCELLED, TransplantWorkflowStatus::ON_HOLD}},
        {TransplantWorkflowStatus::IN_PROGRESS, {TransplantWorkflowStatus::COMPLETED, TransplantWorkflowStatus::FAILED}},
        {TransplantWorkflowStatus::ON_HOLD, {TransplantWorkflowStatus::UNDER_REVIEW, TransplantWorkflowStatus::CANCELLED}},
        {TransplantWorkflowStatus::COMPLETED, {}},
        {TransplantWorkflowStatus::FAILED, {}},
        {TransplantWorkflowStatus::CANCELLED, {}}
    };
    
    auto it = validTransitions.find(currentStatus);
    if (it == validTransitions.end()) {
        return false;
    }
    
    return std::find(it->second.begin(), it->second.end(), newStatus) != it->second.end();
}

std::vector<std::string> TransplantWorkflowService::getDefaultApprovalChain(Models::Organ::OrganType organType) const {
    switch (organType) {
        case Models::Organ::OrganType::HEART:
        case Models::Organ::OrganType::LIVER:
            return {"MEDICAL_PRIMARY", "MEDICAL_SECONDARY", "ADMINISTRATIVE", "ETHICS"};
        case Models::Organ::OrganType::KIDNEY:
        case Models::Organ::OrganType::LUNG:
            return {"MEDICAL_PRIMARY", "ADMINISTRATIVE"};
        default:
            return {"MEDICAL_PRIMARY", "ADMINISTRATIVE"};
    }
}

void TransplantWorkflowService::logWorkflowEvent(const std::string& transplantId, const std::string& event, 
                                               const std::string& details, const std::string& userId) {
    std::stringstream logMessage;
    logMessage << "Transplant " << transplantId << ": " << event << " - " << details;
    
    if (!userId.empty()) {
        logMessage << " (User: " << userId << ")";
    }
    
    logger_->info(logMessage.str(), "WORKFLOW");
}

void TransplantWorkflowService::updateWorkflowStatistics(TransplantWorkflowStatus status, bool increment) {
    int delta = increment ? 1 : -1;
    workflowStatistics_[status] += delta;
}

void TransplantWorkflowService::updateWorkflowTimestamp(const std::string& transplantId) {
    // In a real implementation, this would update a timestamp tracking system
    // For now, it's a placeholder
}

} // namespace Services
} // namespace OrganTransplantSystem

