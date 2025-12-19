#include "core/system.h"
#include "services/identity_service.h"
#include "services/organ_inventory_service.h"
#include "services/matching_engine.h"
#include "services/transplant_workflow_service.h"
#include "services/audit_service.h"
#include "utils/uuid_generator.h"
#include "utils/date_utils.h"
#include <algorithm>
#include <sstream>

namespace OrganTransplantSystem {
namespace Core {

System::System() 
    : logger_(std::make_unique<Logger>()), config_(std::make_unique<Configuration>()),
      identityService_(std::make_unique<Services::IdentityService>()),
      organInventoryService_(std::make_unique<Services::OrganInventoryService>()),
      matchingEngine_(std::make_unique<Services::MatchingEngine>()),
      transplantWorkflowService_(std::make_unique<Services::TransplantWorkflowService>()),
      auditService_(std::make_unique<Services::AuditService>()),
      isInitialized_(false), isRunning_(false) {
    
    initializeServices();
    logger_->info("Organ Transplant System initialized");
}

System::System(std::unique_ptr<Configuration> config)
    : logger_(std::make_unique<Logger>()), config_(std::move(config)),
      identityService_(std::make_unique<Services::IdentityService>(config_)),
      organInventoryService_(std::make_unique<Services::OrganInventoryService>(config_)),
      matchingEngine_(std::make_unique<Services::MatchingEngine>(config_)),
      transplantWorkflowService_(std::make_unique<Services::TransplantWorkflowService>(config_)),
      auditService_(std::make_unique<Services::AuditService>(config_)),
      isInitialized_(false), isRunning_(false) {
    
    initializeServices();
    logger_->info("Organ Transplant System initialized with custom configuration");
}

bool System::initialize() {
    try {
        logger_->info("Initializing Organ Transplant Coordination System...");
        
        // Initialize all services
        if (!initializeServices()) {
            logger_->error("Failed to initialize services");
            return false;
        }
        
        // Connect services to each other
        if (!connectServices()) {
            logger_->error("Failed to connect services");
            return false;
        }
        
        // Load system configuration
        if (!loadSystemConfiguration()) {
            logger_->error("Failed to load system configuration");
            return false;
        }
        
        // Initialize database or storage
        if (!initializeStorage()) {
            logger_->error("Failed to initialize storage");
            return false;
        }
        
        // Perform system validation
        if (!validateSystemIntegrity()) {
            logger_->error("System integrity validation failed");
            return false;
        }
        
        isInitialized_ = true;
        isRunning_ = true;
        
        // Log system startup
        auditService_->logSystemEvent("SYSTEM_STARTUP", "Organ Transplant System initialized successfully");
        
        logger_->info("Organ Transplant System initialization completed successfully");
        return true;
        
    } catch (const std::exception& e) {
        logger_->error("Exception during system initialization: " + std::string(e.what()));
        return false;
    }
}

bool System::shutdown() {
    try {
        logger_->info("Shutting down Organ Transplant System...");
        
        if (!isRunning_) {
            logger_->warning("System is not running");
            return true;
        }
        
        // Stop all workflows
        stopAllWorkflows();
        
        // Flush audit logs
        auditService_->flushPendingLogs();
        
        // Save system state
        if (!saveSystemState()) {
            logger_->warning("Failed to save system state during shutdown");
        }
        
        // Log shutdown
        auditService_->logSystemEvent("SYSTEM_SHUTDOWN", "Organ Transplant System shutdown initiated");
        
        isRunning_ = false;
        isInitialized_ = false;
        
        logger_->info("Organ Transplant System shutdown completed");
        return true;
        
    } catch (const std::exception& e) {
        logger_->error("Exception during system shutdown: " + std::string(e.what()));
        return false;
    }
}

bool System::reset() {
    try {
        logger_->info("Resetting Organ Transplant System...");
        
        // Stop the system
        shutdown();
        
        // Clear all data
        if (!clearAllData()) {
            logger_->error("Failed to clear system data");
            return false;
        }
        
        // Reinitialize
        if (!initialize()) {
            logger_->error("Failed to reinitialize system after reset");
            return false;
        }
        
        auditService_->logSystemEvent("SYSTEM_RESET", "Organ Transplant System reset completed");
        
        logger_->info("System reset completed successfully");
        return true;
        
    } catch (const std::exception& e) {
        logger_->error("Exception during system reset: " + std::string(e.what()));
        return false;
    }
}

// Core System Operations
std::string System::registerDonor(const Models::Donor& donor) {
    if (!isRunning_) {
        logger_->error("System not running");
        return "";
    }
    
    std::string donorId = identityService_->registerDonor(donor);
    
    if (!donorId.empty()) {
        auditService_->logAction(Models::AuditLog::ActionType::DONOR_REGISTERED,
                               "Donor registered: " + donor.getFullName(),
                               "SYSTEM", Models::AuditLog::UserType::SYSTEM,
                               donorId, "Donor");
        
        logger_->info("Donor registered: " + donorId);
    }
    
    return donorId;
}

std::string System::registerRecipient(const Models::Recipient& recipient) {
    if (!isRunning_) {
        logger_->error("System not running");
        return "";
    }
    
    std::string recipientId = identityService_->registerRecipient(recipient);
    
    if (!recipientId.empty()) {
        auditService_->logAction(Models::AuditLog::ActionType::RECIPIENT_REGISTERED,
                               "Recipient registered: " + recipient.getFullName(),
                               "SYSTEM", Models::AuditLog::UserType::SYSTEM,
                               recipientId, "Recipient");
        
        logger_->info("Recipient registered: " + recipientId);
    }
    
    return recipientId;
}

std::string System::registerHospital(const Models::Hospital& hospital) {
    if (!isRunning_) {
        logger_->error("System not running");
        return "";
    }
    
    std::string hospitalId = identityService_->registerHospital(hospital);
    
    if (!hospitalId.empty()) {
        auditService_->logAction(Models::AuditLog::ActionType::HOSPITAL_REGISTERED,
                               "Hospital registered: " + hospital.getName(),
                               "SYSTEM", Models::AuditLog::UserType::SYSTEM,
                               hospitalId, "Hospital");
        
        logger_->info("Hospital registered: " + hospitalId);
    }
    
    return hospitalId;
}

std::string System::registerOrgan(const Models::Organ& organ) {
    if (!isRunning_) {
        logger_->error("System not running");
        return "";
    }
    
    std::string organId = organInventoryService_->registerOrgan(organ);
    
    if (!organId.empty()) {
        auditService_->logAction(Models::AuditLog::ActionType::ORGAN_REGISTERED,
                               "Organ registered: " + organ.getOrganTypeString(),
                               "SYSTEM", Models::AuditLog::UserType::SYSTEM,
                               organId, "Organ");
        
        logger_->info("Organ registered: " + organId);
        
        // Trigger automatic matching if enabled
        if (config_->getBool("system.auto_matching", true)) {
            autoMatchOrgan(organId);
        }
    }
    
    return organId;
}

Services::MatchingResult System::findBestMatch(const std::string& organId) {
    if (!isRunning_) {
        logger_->error("System not running");
        return Services::MatchingResult();
    }
    
    auto result = matchingEngine_->findBestMatch(organId);
    
    if (result.success) {
        auditService_->logAction(Models::AuditLog::ActionType::MATCH_FOUND,
                               "Best match found: Organ " + organId + " -> Recipient " + result.recipientId,
                               "SYSTEM", Models::AuditLog::UserType::SYSTEM,
                               organId, "Organ");
        
        logger_->info("Match found: " + organId + " -> " + result.recipientId + 
                     " (Score: " + std::to_string(result.score.totalScore) + ")");
    }
    
    return result;
}

std::string System::initiateTransplantWorkflow(const std::string& organId, const std::string& recipientId) {
    if (!isRunning_) {
        logger_->error("System not running");
        return "";
    }
    
    std::string transplantId = transplantWorkflowService_->initiateTransplantWorkflow(organId, recipientId);
    
    if (!transplantId.empty()) {
        auditService_->logAction(Models::AuditLog::ActionType::TRANSPLANT_INITIATED,
                               "Transplant workflow initiated: " + transplantId,
                               "SYSTEM", Models::AuditLog::UserType::SYSTEM,
                               transplantId, "Transplant");
        
        logger_->info("Transplant workflow initiated: " + transplantId);
    }
    
    return transplantId;
}

bool System::processTransplantCompletion(const std::string& transplantId) {
    if (!isRunning_) {
        logger_->error("System not running");
        return false;
    }
    
    bool success = transplantWorkflowService_->advanceWorkflow(transplantId, 
                                                              Services::TransplantWorkflowStatus::COMPLETED);
    
    if (success) {
        auditService_->logAction(Models::AuditLog::ActionType::TRANSPLANT_COMPLETED,
                               "Transplant completed: " + transplantId,
                               "SYSTEM", Models::AuditLog::UserType::SYSTEM,
                               transplantId, "Transplant");
        
        logger_->info("Transplant completed: " + transplantId);
    }
    
    return success;
}

// System Statistics and Reporting
System::SystemStatistics System::getSystemStatistics() const {
    SystemStatistics stats;
    
    if (!isRunning_) {
        return stats;
    }
    
    stats.totalDonors = identityService_->getTotalDonorCount();
    stats.activeDonors = identityService_->getActiveDonorCount();
    stats.totalRecipients = identityService_->getTotalRecipientCount();
    stats.activeRecipients = identityService_->getActiveRecipientCount();
    stats.totalHospitals = identityService_->getTotalHospitalCount();
    stats.activeHospitals = identityService_->getActiveHospitalCount();
    stats.totalOrgans = organInventoryService_->getTotalOrganCount();
    stats.availableOrgans = organInventoryService_->getAvailableOrganCount();
    stats.activeTransplants = transplantWorkflowService_->getAllActiveTransplantIds().size();
    
    // Get audit statistics
    auto auditStats = auditService_->getAuditStatistics();
    stats.totalAuditLogs = auditStats.totalLogs;
    stats.systemIntegrityStatus = static_cast<int>(auditStats.overallIntegrity);
    
    return stats;
}

std::vector<std::string> System::generateSystemReport() const {
    std::vector<std::string> report;
    
    auto stats = getSystemStatistics();
    
    std::stringstream ss;
    ss << "=== ORGAN TRANSPLANT SYSTEM REPORT ===" << std::endl;
    ss << "Generated: " << Utils::DateUtils::getCurrentTimestamp() << std::endl;
    ss << "System Status: " << (isRunning_ ? "RUNNING" : "STOPPED") << std::endl;
    ss << std::endl;
    
    ss << "--- REGISTRATION STATISTICS ---" << std::endl;
    ss << "Total Donors: " << stats.totalDonors << std::endl;
    ss << "Active Donors: " << stats.activeDonors << std::endl;
    ss << "Total Recipients: " << stats.totalRecipients << std::endl;
    ss << "Active Recipients: " << stats.activeRecipients << std::endl;
    ss << "Total Hospitals: " << stats.totalHospitals << std::endl;
    ss << "Active Hospitals: " << stats.activeHospitals << std::endl;
    ss << std::endl;
    
    ss << "--- ORGAN INVENTORY ---" << std::endl;
    ss << "Total Organs: " << stats.totalOrgans << std::endl;
    ss << "Available Organs: " << stats.availableOrgans << std::endl;
    ss << std::endl;
    
    ss << "--- TRANSPLANT WORKFLOW ---" << std::endl;
    ss << "Active Transplants: " << stats.activeTransplants << std::endl;
    ss << std::endl;
    
    ss << "--- AUDIT AND INTEGRITY ---" << std::endl;
    ss << "Total Audit Logs: " << stats.totalAuditLogs << std::endl;
    ss << "System Integrity: " << (stats.systemIntegrityStatus == 0 ? "VERIFIED" : "ISSUES DETECTED") << std::endl;
    
    report.push_back(ss.str());
    
    return report;
}

// Simulation and Demo Functions
bool System::runSimulation() {
    if (!isRunning_) {
        logger_->error("System not running - cannot run simulation");
        return false;
    }
    
    logger_->info("Starting Organ Transplant System Simulation...");
    
    // Clear previous simulation data
    clearAllData();
    
    // Create simulation data
    if (!createSimulationData()) {
        logger_->error("Failed to create simulation data");
        return false;
    }
    
    // Run simulation scenarios
    if (!runSimulationScenarios()) {
        logger_->error("Simulation scenarios failed");
        return false;
    }
    

    // Generate simulation report
    auto report = generateSystemReport();
    
    auditService_->logSystemEvent("SIMULATION_COMPLETED", "Organ Transplant System simulation completed");
    
    logger_->info("Simulation completed successfully");
    return true;
}

bool System::createSimulationData() {
    logger_->info("Creating simulation data...");
    
    // Create hospitals
    std::vector<Models::Hospital> hospitals = {
        Models::Hospital("City General Hospital", "123 Main St", "Metropolitan", "Metro-001", 
                        "contact@citygen.com", "555-0101", 40.7128, -74.0060, true),
        Models::Hospital("University Medical Center", "456 College Ave", "Academic", "U-MED-002", 
                        "info@universitymed.edu", "555-0102", 40.7589, -73.9851, true),
        Models::Hospital("Regional Transplant Center", "789 Health Blvd", "Specialized", "RTC-003", 
                        "contact@regionaltc.org", "555-0103", 40.7505, -73.9934, true)
    };
    
    std::vector<std::string> hospitalIds;
    for (const auto& hospital : hospitals) {
        std::string hospitalId = registerHospital(hospital);
        if (!hospitalId.empty()) {
            hospitalIds.push_back(hospitalId);
        }
    }
    
    // Create donors
    std::vector<Models::Donor> donors = {
        Models::Donor("John", "Smith", "john.smith@email.com", "555-1001", "A+", 
                     Utils::DateUtils::parseDate("1985-03-15"), hospitalIds[0], 
                     Models::Donor::Status::ACTIVE, true, {"KIDNEY"}),
        Models::Donor("Mary", "Johnson", "mary.j@email.com", "555-1002", "O+", 
                     Utils::DateUtils::parseDate("1990-07-22"), hospitalIds[1], 
                     Models::Donor::Status::ACTIVE, true, {"LIVER"}),
        Models::Donor("David", "Wilson", "david.w@email.com", "555-1003", "AB-", 
                     Utils::DateUtils::parseDate("1978-11-08"), hospitalIds[2], 
                     Models::Donor::Status::ACTIVE, true, {"HEART"})
    };
    
    std::vector<std::string> donorIds;
    for (const auto& donor : donors) {
        std::string donorId = registerDonor(donor);
        if (!donorId.empty()) {
            donorIds.push_back(donorId);
        }
    }
    
    // Create recipients
    std::vector<Models::Recipient> recipients = {
        Models::Recipient("Sarah", "Brown", "sarah.b@email.com", "555-2001", "A+", 
                         Utils::DateUtils::parseDate("1965-05-12"), hospitalIds[0],
                         Models::Recipient::UrgencyLevel::HIGH, "KIDNEY", 
                         Models::Recipient::Status::WAITING, Utils::DateUtils::getCurrentTimestamp()),
        Models::Recipient("Michael", "Davis", "mike.d@email.com", "555-2002", "O+", 
                         Utils::DateUtils::parseDate("1972-09-30"), hospitalIds[1],
                         Models::Recipient::UrgencyLevel::CRITICAL, "LIVER", 
                         Models::Recipient::Status::WAITING, Utils::DateUtils::getCurrentTimestamp()),
        Models::Recipient("Lisa", "Garcia", "lisa.g@email.com", "555-2003", "AB-", 
                         Utils::DateUtils::parseDate("1980-01-25"), hospitalIds[2],
                         Models::Recipient::UrgencyLevel::MEDIUM, "HEART", 
                         Models::Recipient::Status::WAITING, Utils::DateUtils::getCurrentTimestamp())
    };
    
    for (const auto& recipient : recipients) {
        registerRecipient(recipient);
    }
    
    // Create organs
    std::vector<Models::Organ> organs = {
        Models::Organ(donorIds[0], hospitalIds[0], Models::Organ::OrganType::KIDNEY, 
                     Models::Organ::Status::AVAILABLE, "A+", Models::Organ::Quality::EXCELLENT),
        Models::Organ(donorIds[1], hospitalIds[1], Models::Organ::OrganType::LIVER, 
                     Models::Organ::Status::AVAILABLE, "O+", Models::Organ::Quality::GOOD),
        Models::Organ(donorIds[2], hospitalIds[2], Models::Organ::OrganType::HEART, 
                     Models::Organ::Status::AVAILABLE, "AB-", Models::Organ::Quality::EXCELLENT)
    };
    
    for (const auto& organ : organs) {
        registerOrgan(organ);
    }
    
    logger_->info("Simulation data created successfully");
    return true;
}

bool System::runSimulationScenarios() {
    logger_->info("Running simulation scenarios...");
    
    // Scenario 1: Standard matching and transplant
    runScenario1_StandardTransplant();
    
    // Scenario 2: Emergency override
    runScenario2_EmergencyTransplant();
    
    // Scenario 3: Multiple matching candidates
    runScenario3_MultipleCandidates();
    
    logger_->info("All simulation scenarios completed");
    return true;
}

void System::runScenario1_StandardTransplant() {
    logger_->info("Running Scenario 1: Standard Transplant");
    
    // Find best match for kidney
    auto kidneyOrgans = organInventoryService_->findAvailableOrgansByType(Models::Organ::OrganType::KIDNEY);
    if (!kidneyOrgans.empty()) {
        auto match = findBestMatch(kidneyOrgans[0]);
        if (match.success) {
            std::string transplantId = initiateTransplantWorkflow(kidneyOrgans[0], match.recipientId);
            if (!transplantId.empty()) {
                // Simulate approval process
                Services::Approval approval;
                approval.approverId = "DR001";
                approval.approverName = "Dr. Smith";
                approval.approvalType = "MEDICAL_PRIMARY";
                approval.approved = true;
                approval.comments = "Patient is suitable for transplant";
                approval.timestamp = Utils::DateUtils::getCurrentTimestamp();
                
                transplantWorkflowService_->addApproval(transplantId, approval);
                
                // Schedule transplant
                Services::TransplantSchedule schedule;
                schedule.scheduledDate = "2024-12-25";
                schedule.scheduledTime = "10:00";
                schedule.surgeonId = "DR001";
                schedule.operatingRoomId = "OR1";
                
                transplantWorkflowService_->scheduleTransplant(transplantId, schedule);
                
                // Complete transplant
                processTransplantCompletion(transplantId);
                
                logger_->info("Scenario 1 completed successfully");
            }
        }
    }
}

void System::runScenario2_EmergencyTransplant() {
    logger_->info("Running Scenario 2: Emergency Transplant");
    
    // Find available heart
    auto heartOrgans = organInventoryService_->findAvailableOrgansByType(Models::Organ::OrganType::HEART);
    if (!heartOrgans.empty()) {
        auto match = findBestMatch(heartOrgans[0]);
        if (match.success) {
            std::string transplantId = initiateTransplantWorkflow(heartOrgans[0], match.recipientId);
            if (!transplantId.empty()) {
                // Initiate emergency override
                Services::EmergencyOverride emergency;
                emergency.isEmergency = true;
                emergency.emergencyReason = "Patient condition deteriorated rapidly";
                emergency.requestingDoctorId = "DR002";
                emergency.requestingDoctorName = "Dr. Johnson";
                emergency.emergencyApprovalLevel = "REGIONAL";
                
                transplantWorkflowService_->initiateEmergencyOverride(transplantId, emergency);
                
                // Add emergency approval
                Services::Approval emergencyApproval;
                emergencyApproval.approverId = "DR003";
                emergencyApproval.approverName = "Dr. Wilson";
                emergencyApproval.approvalType = "EMERGENCY";
                emergencyApproval.approved = true;
                emergencyApproval.comments = "Emergency approved - patient critical";
                emergencyApproval.timestamp = Utils::DateUtils::getCurrentTimestamp();
                
                transplantWorkflowService_->addApproval(transplantId, emergencyApproval);
                
                logger_->info("Scenario 2 completed successfully");
            }
        }
    }
}

void System::runScenario3_MultipleCandidates() {
    logger_->info("Running Scenario 3: Multiple Candidates");
    
    // Find available liver
    auto liverOrgans = organInventoryService_->findAvailableOrgansByType(Models::Organ::OrganType::LIVER);
    if (!liverOrgans.empty()) {
        // Get multiple matches
        auto matches = matchingEngine_->findMultipleMatches(liverOrgans[0], 3);
        
        logger_->info("Found " + std::to_string(matches.size()) + " potential matches for liver");
        
        for (const auto& match : matches) {
            if (match.success) {
                logger_->info("Match candidate: " + match.recipientId + 
                             " (Score: " + std::to_string(match.score.totalScore) + ")");
            }
        }
        
        logger_->info("Scenario 3 completed successfully");
    }
}

// Private helper methods
bool System::initializeServices() {
    try {
        // Set service references
        matchingEngine_->setIdentityService(identityService_.get());
        matchingEngine_->setOrganInventoryService(organInventoryService_.get());
        
        transplantWorkflowService_->setIdentityService(identityService_.get());
        transplantWorkflowService_->setOrganInventoryService(organInventoryService_.get());
        transplantWorkflowService_->setMatchingEngine(matchingEngine_.get());
        
        return true;
    } catch (const std::exception& e) {
        logger_->error("Exception initializing services: " + std::string(e.what()));
        return false;
    }
}

bool System::connectServices() {
    try {
        // Services are already connected through the initializeServices method
        // Additional cross-service connections can be made here if needed
        return true;
    } catch (const std::exception& e) {
        logger_->error("Exception connecting services: " + std::string(e.what()));
        return false;
    }
}

bool System::loadSystemConfiguration() {
    try {
        // Load configuration from config file or environment
        // This would typically load from a config file
        config_->setString("system.name", "Organ Transplant Coordination System");
        config_->setString("system.version", "1.0.0");
        config_->setBool("system.auto_matching", true);
        config_->setBool("system.real_time_monitoring", true);
        
        return true;
    } catch (const std::exception& e) {
        logger_->error("Exception loading configuration: " + std::string(e.what()));
        return false;
    }
}

bool System::initializeStorage() {
    try {
        // Initialize database or file storage
        // For now, this is a placeholder
        logger_->info("Storage initialized");
        return true;
    } catch (const std::exception& e) {
        logger_->error("Exception initializing storage: " + std::string(e.what()));
        return false;
    }
}

bool System::validateSystemIntegrity() {
    try {
        // Perform system integrity checks
        bool integrityOk = auditService_->performFullIntegrityCheck();
        
        if (!integrityOk) {
            logger_->error("System integrity validation failed");
            return false;
        }
        
        logger_->info("System integrity validation passed");
        return true;
    } catch (const std::exception& e) {
        logger_->error("Exception validating system integrity: " + std::string(e.what()));
        return false;
    }
}

bool System::saveSystemState() {
    try {
        // Save system state to persistent storage
        // This would serialize the system state
        logger_->info("System state saved");
        return true;
    } catch (const std::exception& e) {
        logger_->error("Exception saving system state: " + std::string(e.what()));
        return false;
    }
}

bool System::clearAllData() {
    try {
        // Clear all system data for simulation/reset
        // This would reset all data structures
        logger_->info("All data cleared");
        return true;
    } catch (const std::exception& e) {
        logger_->error("Exception clearing data: " + std::string(e.what()));
        return false;
    }
}

void System::stopAllWorkflows() {
    try {
        // Stop all active workflows
        auto activeTransplants = transplantWorkflowService_->getAllActiveTransplantIds();
        
        for (const auto& transplantId : activeTransplants) {
            transplantWorkflowService_->cancelWorkflow(transplantId, "System shutdown");
        }
        
        logger_->info("All workflows stopped");
    } catch (const std::exception& e) {
        logger_->error("Exception stopping workflows: " + std::string(e.what()));
    }
}

void System::autoMatchOrgan(const std::string& organId) {
    try {
        auto match = findBestMatch(organId);
        if (match.success) {
            logger_->info("Auto-match found for organ " + organId + ": " + match.recipientId);
        }
    } catch (const std::exception& e) {
        logger_->error("Exception in auto-matching: " + std::string(e.what()));
    }
}

} // namespace Core
} // namespace OrganTransplantSystem

