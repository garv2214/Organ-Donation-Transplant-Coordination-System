
#pragma once

#include <memory>
#include <vector>
#include <string>
#include <unordered_map>
#include "core/logger.h"
#include "core/configuration.h"
#include "services/identity_service.h"
#include "services/organ_inventory_service.h"
#include "services/matching_engine.h"
#include "services/transplant_workflow_service.h"
#include "services/audit_service.h"
#include "models/donor.h"
#include "models/recipient.h"
#include "models/hospital.h"
#include "models/organ.h"

namespace OrganTransplantSystem {
namespace Core {

/**
 * @brief System Statistics Structure
 * Contains comprehensive system statistics
 */
struct SystemStatistics {
    int totalDonors;
    int activeDonors;
    int totalRecipients;
    int activeRecipients;
    int totalHospitals;
    int activeHospitals;
    int totalOrgans;
    int availableOrgans;
    int activeTransplants;
    int totalAuditLogs;
    int systemIntegrityStatus; // 0 = VERIFIED, >0 = ISSUES DETECTED
    
    SystemStatistics() : totalDonors(0), activeDonors(0), totalRecipients(0), activeRecipients(0),
                        totalHospitals(0), activeHospitals(0), totalOrgans(0), availableOrgans(0),
                        activeTransplants(0), totalAuditLogs(0), systemIntegrityStatus(0) {}
};

/**
 * @brief Main system coordinator class
 * Manages the entire application lifecycle and coordinates between modules
 */
class System {
private:
    std::unique_ptr<Logger> logger_;
    std::unique_ptr<Configuration> config_;
    std::unique_ptr<Services::IdentityService> identityService_;
    std::unique_ptr<Services::OrganInventoryService> organInventoryService_;
    std::unique_ptr<Services::MatchingEngine> matchingEngine_;
    std::unique_ptr<Services::TransplantWorkflowService> transplantWorkflowService_;
    std::unique_ptr<Services::AuditService> auditService_;
    bool isInitialized_;
    bool isRunning_;

public:
    System();
    explicit System(std::unique_ptr<Configuration> config);

    ~System() {
        shutdown();
    }


    /**
     * @brief Initialize the system
     * @return true if initialization successful, false otherwise
     */
    bool initialize();

    /**
     * @brief Shutdown the system gracefully
     */
    void shutdown();

    /**
     * @brief Reset the system to initial state
     * @return true if reset successful, false otherwise
     */
    bool reset();

    // Core System Operations
    std::string registerDonor(const Models::Donor& donor);
    std::string registerRecipient(const Models::Recipient& recipient);
    std::string registerHospital(const Models::Hospital& hospital);
    std::string registerOrgan(const Models::Organ& organ);
    Services::MatchingResult findBestMatch(const std::string& organId);
    std::string initiateTransplantWorkflow(const std::string& organId, const std::string& recipientId);
    bool processTransplantCompletion(const std::string& transplantId);

    // System Statistics and Reporting
    SystemStatistics getSystemStatistics() const;
    std::vector<std::string> generateSystemReport() const;

    // Simulation and Demo Functions
    bool runSimulation();

    // Getter methods for services
    Services::IdentityService& getIdentityService() { return *identityService_; }
    Services::OrganInventoryService& getOrganInventoryService() { return *organInventoryService_; }
    Services::MatchingEngine& getMatchingEngine() { return *matchingEngine_; }
    Services::TransplantWorkflowService& getTransplantWorkflowService() { return *transplantWorkflowService_; }
    Services::AuditService& getAuditService() { return *auditService_; }

    // Configuration methods
    Configuration& getConfiguration() { return *config_; }
    Logger& getLogger() { return *logger_; }

private:
    // Simulation helper methods
    bool createSimulationData();
    bool runSimulationScenarios();
    void runScenario1_StandardTransplant();
    void runScenario2_EmergencyTransplant();
    void runScenario3_MultipleCandidates();

    // Internal helper methods
    bool initializeServices();
    bool connectServices();
    bool loadSystemConfiguration();
    bool initializeStorage();
    bool validateSystemIntegrity();
    bool saveSystemState();
    bool clearAllData();
    void stopAllWorkflows();
    void autoMatchOrgan(const std::string& organId);
};

} // namespace Core
} // namespace OrganTransplantSystem

