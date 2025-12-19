#pragma once

#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <map>
#include "models/organ.h"
#include "models/donor.h"
#include "models/hospital.h"
#include "models/audit_log.h"
#include "core/logger.h"
#include "core/configuration.h"

namespace OrganTransplantSystem {
namespace Services {

/**
 * @brief Organ Inventory Service
 * Manages organ lifecycle, availability, and storage
 */
class OrganInventoryService {
private:

    std::unique_ptr<Core::Logger> logger_;
    std::unique_ptr<Core::Configuration> config_;

    // Storage containers
    std::unordered_map<std::string, std::unique_ptr<Models::Organ>> organs_;
    
    // Indexes for efficient searching
    std::map<std::string, std::vector<std::string>> organTypeToOrganIds_;
    std::map<std::string, std::vector<std::string>> hospitalIdToOrganIds_;
    std::map<std::string, std::vector<std::string>> donorIdToOrganIds_;
    std::map<std::string, std::vector<std::string>> statusToOrganIds_;
    std::map<std::string, std::vector<std::string>> bloodGroupToOrganIds_;

public:
    OrganInventoryService();

    explicit OrganInventoryService(std::unique_ptr<Core::Configuration> config);
    ~OrganInventoryService() = default;

    // Organ Management
    std::string registerOrgan(const Models::Organ& organ);
    bool updateOrgan(const std::string& organId, const Models::Organ& updatedOrgan);
    bool updateOrganStatus(const std::string& organId, Models::Organ::Status status);
    bool expireOrgan(const std::string& organId);
    bool discardOrgan(const std::string& organId, const std::string& reason);
    std::unique_ptr<Models::Organ> getOrgan(const std::string& organId) const;
    bool deleteOrgan(const std::string& organId);

    // Organ Lifecycle Management
    bool reserveOrgan(const std::string& organId, const std::string& recipientId);
    bool allocateOrgan(const std::string& organId, const std::string& recipientId);
    bool confirmTransplant(const std::string& organId);
    bool releaseOrgan(const std::string& organId); // Release from reservation

    // Search and Filtering
    std::vector<std::string> findAvailableOrgansByType(Models::Organ::OrganType organType) const;
    std::vector<std::string> findAvailableOrgansByHospital(const std::string& hospitalId) const;
    std::vector<std::string> findOrgansByBloodGroup(const std::string& bloodGroup) const;
    std::vector<std::string> findExpiringOrgans(int hoursThreshold = 24) const;
    std::vector<std::string> findOrgansByDonor(const std::string& donorId) const;
    std::vector<std::string> findOrgansByStatus(Models::Organ::Status status) const;
    std::vector<std::string> getAllOrganIds() const;
    std::vector<std::string> getAvailableOrganIds() const;

    // Quality and Compatibility Management
    bool setOrganQuality(const std::string& organId, Models::Organ::Quality quality);
    bool addMedicalTest(const std::string& organId, const std::string& test);
    bool addContraindication(const std::string& organId, const std::string& contraindication);
    bool setABOCompatibility(const std::string& organId, bool compatible);
    bool setCrossMatchResult(const std::string& organId, bool positive);

    // Storage and Logistics
    bool setStorageLocation(const std::string& organId, const std::string& location);
    bool setPreservationDetails(const std::string& organId, const std::string& details);
    bool setTransportRequirements(const std::string& organId, bool specialTransport);
    void updatePreservationTimes(); // Update all organs' preservation time

    // Statistics and Analytics
    int getTotalOrganCount() const;
    int getAvailableOrganCount() const;
    int getReservedOrganCount() const;
    int getTransplantedOrganCount() const;
    int getExpiredOrganCount() const;
    
    std::map<Models::Organ::OrganType, int> getOrganCountByType() const;
    std::map<Models::Organ::Status, int> getOrganCountByStatus() const;
    std::map<std::string, int> getOrganCountByHospital() const;
    std::map<std::string, int> getOrganCountByBloodGroup() const;
    
    std::vector<std::string> getExpiringOrgansReport(int hoursThreshold = 24) const;
    std::vector<std::string> getQualityReport() const;
    std::vector<std::string> getCompatibilityReport() const;

    // Batch Operations
    std::vector<std::string> registerMultipleOrgans(const std::vector<Models::Organ>& organs);
    std::vector<std::string> expireMultipleOrgans(const std::vector<std::string>& organIds);
    bool cleanupExpiredOrgans();

    // Validation and Integrity
    bool validateOrganId(const std::string& organId) const;
    bool organExists(const std::string& organId) const;
    bool validateOrganIntegrity(const std::string& organId) const;
    bool validateAllOrgans() const;

    // Data Export/Import
    std::string exportAllOrgans() const;
    bool importOrgans(const std::string& data);
    
    // Reporting
    void generateInventoryReport() const;
    void generateCompatibilityMatrix() const;
    void generateExpiringReport() const;

private:
    // Internal helper methods
    void logAuditEvent(Models::AuditLog::ActionType action, const std::string& description,
                       const std::string& userId = "SYSTEM", const std::string& entityId = "",
                       const std::string& entityType = "Organ") const;
    
    void updateIndexes(const std::string& organId, const Models::Organ& organ, bool add = true);
    void removeFromIndexes(const std::string& organId);
    
    bool isDuplicateOrgan(const Models::Organ& organ) const;
    std::string generateOrganId() const;
    
    void checkAndExpireOrgans(); // Background task to expire organs
    
    template<typename T>
    std::vector<std::string> searchByAttribute(const std::unordered_map<std::string, std::unique_ptr<Models::Organ>>& container,
                                              const T& searchValue,
                                              const std::function<bool(const Models::Organ&, const T&)>& predicate) const;
};

} // namespace Services
} // namespace OrganTransplantSystem

