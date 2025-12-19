#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include <unordered_map>
#include "models/person.h"
#include "models/donor.h"
#include "models/recipient.h"
#include "models/hospital.h"
#include "models/audit_log.h"
#include "core/logger.h"
#include "core/configuration.h"

namespace OrganTransplantSystem {
namespace Services {

/**
 * @brief Identity and Registration Service
 * Manages registration and lifecycle of all entities: persons, donors, recipients, hospitals
 */
class IdentityService {
private:

    std::unique_ptr<Core::Logger> logger_;

    std::unique_ptr<Core::Configuration> config_;

    // Storage containers
    std::unordered_map<std::string, std::unique_ptr<Models::Person>> persons_;
    std::unordered_map<std::string, std::unique_ptr<Models::Donor>> donors_;
    std::unordered_map<std::string, std::unique_ptr<Models::Recipient>> recipients_;
    std::unordered_map<std::string, std::unique_ptr<Models::Hospital>> hospitals_;

    // Lookup indexes for efficient searching
    std::map<std::string, std::string> emailToPersonId_;
    std::map<std::string, std::string> phoneToPersonId_;
    std::map<std::string, std::string> mrnToPersonId_; // Medical Record Number

public:
    IdentityService();

    explicit IdentityService(std::unique_ptr<Core::Configuration> config);
    ~IdentityService() = default;

    // Person Management
    std::string registerPerson(const Models::Person& person);
    bool updatePerson(const std::string& personId, const Models::Person& updatedPerson);
    bool deactivatePerson(const std::string& personId, const std::string& reason = "");
    std::unique_ptr<Models::Person> getPerson(const std::string& personId) const;
    std::vector<std::string> findPersonsByEmail(const std::string& email) const;
    std::vector<std::string> findPersonsByPhone(const std::string& phone) const;
    std::vector<std::string> getAllPersonIds() const;

    // Donor Management
    std::string registerDonor(const Models::Donor& donor);
    bool updateDonor(const std::string& donorId, const Models::Donor& updatedDonor);
    bool deactivateDonor(const std::string& donorId, const std::string& reason = "");
    bool reactivateDonor(const std::string& donorId);
    std::unique_ptr<Models::Donor> getDonor(const std::string& donorId) const;
    std::vector<std::string> findDonorsByBloodGroup(const std::string& bloodGroup) const;
    std::vector<std::string> findEligibleDonors(const std::string& organType) const;
    std::vector<std::string> getAllDonorIds() const;

    // Recipient Management
    std::string registerRecipient(const Models::Recipient& recipient);
    bool updateRecipient(const std::string& recipientId, const Models::Recipient& updatedRecipient);
    bool updateRecipientStatus(const std::string& recipientId, Models::Recipient::Status status);
    bool deactivateRecipient(const std::string& recipientId, const std::string& reason = "");
    bool reactivateRecipient(const std::string& recipientId);
    std::unique_ptr<Models::Recipient> getRecipient(const std::string& recipientId) const;
    std::vector<std::string> findRecipientsByBloodGroup(const std::string& bloodGroup) const;
    std::vector<std::string> findRecipientsByUrgency(Models::Recipient::UrgencyLevel urgency) const;
    std::vector<std::string> findRecipientsByOrgan(const std::string& organType) const;
    std::vector<std::string> findActiveRecipients() const;
    std::vector<std::string> getAllRecipientIds() const;

    // Hospital Management
    std::string registerHospital(const Models::Hospital& hospital);
    bool updateHospital(const std::string& hospitalId, const Models::Hospital& updatedHospital);
    bool updateHospitalStatus(const std::string& hospitalId, Models::Hospital::Status status);
    bool deactivateHospital(const std::string& hospitalId, const std::string& reason = "");
    std::unique_ptr<Models::Hospital> getHospital(const std::string& hospitalId) const;
    std::vector<std::string> findHospitalsByCity(const std::string& city) const;
    std::vector<std::string> findHospitalsByCapability(Models::Hospital::TransplantCapability capability) const;
    std::vector<std::string> findHospitalsHandlingOrgan(const std::string& organType) const;
    std::vector<std::string> findActiveHospitals() const;
    std::vector<std::string> getAllHospitalIds() const;

    // Doctor Management (extends Person)
    std::string registerDoctor(const Models::Person& doctor, const std::string& hospitalId);
    bool updateDoctor(const std::string& doctorId, const Models::Person& updatedDoctor);
    std::unique_ptr<Models::Person> getDoctor(const std::string& doctorId) const;
    std::vector<std::string> findDoctorsByHospital(const std::string& hospitalId) const;

    // Batch Operations
    std::vector<std::string> registerMultiplePersons(const std::vector<Models::Person>& persons);
    std::vector<std::string> registerMultipleDonors(const std::vector<Models::Donor>& donors);
    std::vector<std::string> registerMultipleRecipients(const std::vector<Models::Recipient>& recipients);
    std::vector<std::string> registerMultipleHospitals(const std::vector<Models::Hospital>& hospitals);

    // Statistics and Analytics
    int getTotalPersonCount() const;
    int getTotalDonorCount() const;
    int getTotalRecipientCount() const;
    int getTotalHospitalCount() const;
    int getActiveDonorCount() const;
    int getActiveRecipientCount() const;
    int getActiveHospitalCount() const;
    
    std::map<std::string, int> getDonorCountByBloodGroup() const;
    std::map<std::string, int> getRecipientCountByUrgency() const;
    std::map<std::string, int> getHospitalCountByCity() const;

    // Search and Filter
    std::vector<std::string> searchPersons(const std::string& query) const;
    std::vector<std::string> searchDonors(const std::string& query) const;
    std::vector<std::string> searchRecipients(const std::string& query) const;
    std::vector<std::string> searchHospitals(const std::string& query) const;

    // Validation and Integrity
    bool validatePersonId(const std::string& personId) const;
    bool validateDonorId(const std::string& donorId) const;
    bool validateRecipientId(const std::string& recipientId) const;
    bool validateHospitalId(const std::string& hospitalId) const;
    bool personExists(const std::string& personId) const;
    bool donorExists(const std::string& donorId) const;
    bool recipientExists(const std::string& recipientId) const;
    bool hospitalExists(const std::string& hospitalId) const;

    // Data Export/Import
    std::string exportAllData() const;
    bool importData(const std::string& data);
    
    // Cleanup and Maintenance
    int cleanupExpiredRecords();
    bool validateAllRecords() const;
    void generateSystemReport() const;

private:
    // Internal helper methods
    void logAuditEvent(Models::AuditLog::ActionType action, const std::string& description,
                       const std::string& userId = "SYSTEM", const std::string& entityId = "",
                       const std::string& entityType = "") const;
    
    void updateIndexes(const std::string& personId, const Models::Person& person, bool add = true);
    void updateDoctorHospitalAssociation(const std::string& doctorId, const std::string& hospitalId, bool add = true);
    
    bool isDuplicatePerson(const Models::Person& person) const;
    bool isDuplicateDonor(const Models::Donor& donor) const;
    bool isDuplicateRecipient(const Models::Recipient& recipient) const;
    bool isDuplicateHospital(const Models::Hospital& hospital) const;

    std::string generateUniqueId(const std::string& prefix) const;
    
    template<typename T>
    std::vector<std::string> searchByAttribute(const std::unordered_map<std::string, std::unique_ptr<T>>& container,
                                              const std::string& query,
                                              const std::function<std::string(const T&)>& getAttribute) const;
};

} // namespace Services
} // namespace OrganTransplantSystem

