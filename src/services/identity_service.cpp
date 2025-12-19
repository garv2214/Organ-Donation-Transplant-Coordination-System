
#include "services/identity_service.h"
#include "utils/date_utils.h"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <chrono>

namespace OrganTransplantSystem {
namespace Services {

IdentityService::IdentityService() 
    : logger_(std::make_unique<Core::Logger>()), config_(std::make_unique<Core::Configuration>()) {
    logger_->info("IdentityService initialized");
}

IdentityService::IdentityService(std::unique_ptr<Core::Configuration> config)
    : logger_(std::make_unique<Core::Logger>()), config_(std::move(config)) {
    logger_->info("IdentityService initialized with custom configuration");
}

std::string IdentityService::registerPerson(const Models::Person& person) {
    try {
        // Validate person
        if (!person.validate()) {
            logger_->error("Invalid person data for registration");
            return "";
        }

        // Check for duplicates
        if (isDuplicatePerson(person)) {
            logger_->warning("Duplicate person detected: " + person.getEmail());
            return "";
        }

        // Create unique ID and copy person
        std::string personId = generateUniqueId("PER");
        auto personCopy = std::make_unique<Models::Person>(person);
        personCopy->setId(personId);

        // Store person
        persons_[personId] = std::move(personCopy);

        // Update indexes
        updateIndexes(personId, person, true);

        // Log audit event
        logAuditEvent(Models::AuditLog::ActionType::PERSON_REGISTERED,
                     "Person registered: " + person.getFullName(),
                     "SYSTEM", personId, "Person");

        logger_->info("Person registered successfully: " + personId);
        return personId;

    } catch (const std::exception& e) {
        logger_->error("Exception during person registration: " + std::string(e.what()));
        return "";
    }
}

bool IdentityService::updatePerson(const std::string& personId, const Models::Person& updatedPerson) {
    try {
        auto it = persons_.find(personId);
        if (it == persons_.end()) {
            logger_->error("Person not found for update: " + personId);
            return false;
        }

        // Validate updated person
        if (!updatedPerson.validate()) {
            logger_->error("Invalid updated person data");
            return false;
        }

        // Store original for audit
        std::string originalName = it->second->getFullName();

        // Update indexes (remove old, add new)
        updateIndexes(personId, *it->second, false);
        updateIndexes(personId, updatedPerson, true);

        // Update person
        auto updatedCopy = std::make_unique<Models::Person>(updatedPerson);
        updatedCopy->setId(personId);
        it->second = std::move(updatedCopy);

        // Log audit event
        logAuditEvent(Models::AuditLog::ActionType::PERSON_UPDATED,
                     "Person updated: " + originalName + " -> " + updatedPerson.getFullName(),
                     "SYSTEM", personId, "Person");

        logger_->info("Person updated successfully: " + personId);
        return true;

    } catch (const std::exception& e) {
        logger_->error("Exception during person update: " + std::string(e.what()));
        return false;
    }
}

bool IdentityService::deactivatePerson(const std::string& personId, const std::string& reason) {
    try {
        auto it = persons_.find(personId);
        if (it == persons_.end()) {
            logger_->error("Person not found for deactivation: " + personId);
            return false;
        }

        it->second->setActive(false);

        // Log audit event
        logAuditEvent(Models::AuditLog::ActionType::PERSON_DEACTIVATED,
                     "Person deactivated: " + it->second->getFullName() + 
                     (reason.empty() ? "" : " Reason: " + reason),
                     "SYSTEM", personId, "Person");

        logger_->info("Person deactivated successfully: " + personId);
        return true;

    } catch (const std::exception& e) {
        logger_->error("Exception during person deactivation: " + std::string(e.what()));
        return false;
    }
}

std::unique_ptr<Models::Person> IdentityService::getPerson(const std::string& personId) const {
    auto it = persons_.find(personId);
    if (it == persons_.end()) {
        logger_->warning("Person not found: " + personId);
        return nullptr;
    }

    // Return a copy
    return std::make_unique<Models::Person>(*it->second);
}

std::vector<std::string> IdentityService::findPersonsByEmail(const std::string& email) const {
    std::vector<std::string> results;
    auto range = emailToPersonId_.equal_range(email);
    
    for (auto it = range.first; it != range.second; ++it) {
        results.push_back(it->second);
    }
    
    return results;
}

std::vector<std::string> IdentityService::findPersonsByPhone(const std::string& phone) const {
    std::vector<std::string> results;
    auto range = phoneToPersonId_.equal_range(phone);
    
    for (auto it = range.first; it != range.second; ++it) {
        results.push_back(it->second);
    }
    
    return results;
}

std::vector<std::string> IdentityService::getAllPersonIds() const {
    std::vector<std::string> ids;
    ids.reserve(persons_.size());
    
    for (const auto& pair : persons_) {
        ids.push_back(pair.first);
    }
    
    return ids;
}

std::string IdentityService::registerDonor(const Models::Donor& donor) {
    try {
        // Validate donor
        if (!donor.validate()) {
            logger_->error("Invalid donor data for registration");
            return "";
        }

        // Check for duplicates
        if (isDuplicateDonor(donor)) {
            logger_->warning("Duplicate donor detected");
            return "";
        }

        // First register the underlying person
        Models::Person person(donor.getFirstName(), donor.getLastName(),
                             donor.getEmail(), donor.getPhone(),
                             donor.getBloodGroup(), donor.getBirthDate());
        std::string personId = registerPerson(person);
        
        if (personId.empty()) {
            logger_->error("Failed to register underlying person for donor");
            return "";
        }

        // Create unique donor ID and copy donor
        std::string donorId = generateUniqueId("DON");
        auto donorCopy = std::make_unique<Models::Donor>(donor);
        donorCopy->setId(donorId);

        // Store donor
        donors_[donorId] = std::move(donorCopy);

        // Log audit event
        logAuditEvent(Models::AuditLog::ActionType::DONOR_REGISTERED,
                     "Donor registered: " + donor.getFullName(),
                     "SYSTEM", donorId, "Donor");

        logger_->info("Donor registered successfully: " + donorId);
        return donorId;

    } catch (const std::exception& e) {
        logger_->error("Exception during donor registration: " + std::string(e.what()));
        return "";
    }
}

bool IdentityService::updateDonor(const std::string& donorId, const Models::Donor& updatedDonor) {
    try {
        auto it = donors_.find(donorId);
        if (it == donors_.end()) {
            logger_->error("Donor not found for update: " + donorId);
            return false;
        }

        // Validate updated donor
        if (!updatedDonor.validate()) {
            logger_->error("Invalid updated donor data");
            return false;
        }

        // Store original for audit
        std::string originalName = it->second->getFullName();

        // Update underlying person
        Models::Person person(updatedDonor.getFirstName(), updatedDonor.getLastName(),
                             updatedDonor.getEmail(), updatedDonor.getPhone(),
                             updatedDonor.getBloodGroup(), updatedDonor.getBirthDate());
        
        // Find the person ID for this donor (assuming donor ID format)
        std::string personId = donorId.substr(0, donorId.find('_'));
        updatePerson(personId, person);

        // Update donor
        auto updatedCopy = std::make_unique<Models::Donor>(updatedDonor);
        updatedCopy->setId(donorId);
        it->second = std::move(updatedCopy);

        // Log audit event
        logAuditEvent(Models::AuditLog::ActionType::DONOR_UPDATED,
                     "Donor updated: " + originalName + " -> " + updatedDonor.getFullName(),
                     "SYSTEM", donorId, "Donor");

        logger_->info("Donor updated successfully: " + donorId);
        return true;

    } catch (const std::exception& e) {
        logger_->error("Exception during donor update: " + std::string(e.what()));
        return false;
    }
}

bool IdentityService::deactivateDonor(const std::string& donorId, const std::string& reason) {
    try {
        auto it = donors_.find(donorId);
        if (it == donors_.end()) {
            logger_->error("Donor not found for deactivation: " + donorId);
            return false;
        }

        it->second->setStatus(Models::Donor::Status::SUSPENDED);
        it->second->setActive(false);

        // Log audit event
        logAuditEvent(Models::AuditLog::ActionType::DONOR_DEACTIVATED,
                     "Donor deactivated: " + it->second->getFullName() + 
                     (reason.empty() ? "" : " Reason: " + reason),
                     "SYSTEM", donorId, "Donor");

        logger_->info("Donor deactivated successfully: " + donorId);
        return true;

    } catch (const std::exception& e) {
        logger_->error("Exception during donor deactivation: " + std::string(e.what()));
        return false;
    }
}

std::unique_ptr<Models::Donor> IdentityService::getDonor(const std::string& donorId) const {
    auto it = donors_.find(donorId);
    if (it == donors_.end()) {
        logger_->warning("Donor not found: " + donorId);
        return nullptr;
    }

    return std::make_unique<Models::Donor>(*it->second);
}

std::vector<std::string> IdentityService::findDonorsByBloodGroup(const std::string& bloodGroup) const {
    std::vector<std::string> results;
    
    for (const auto& pair : donors_) {
        if (pair.second->getBloodGroup() == bloodGroup && pair.second->isActive()) {
            results.push_back(pair.first);
        }
    }
    
    return results;
}

std::vector<std::string> IdentityService::findEligibleDonors(const std::string& organType) const {
    std::vector<std::string> results;
    
    for (const auto& pair : donors_) {
        if (pair.second->isEligibleForDonation() && 
            pair.second->isOrganAvailable(organType)) {
            results.push_back(pair.first);
        }
    }
    
    return results;
}

std::vector<std::string> IdentityService::getAllDonorIds() const {
    std::vector<std::string> ids;
    ids.reserve(donors_.size());
    
    for (const auto& pair : donors_) {
        ids.push_back(pair.first);
    }
    
    return ids;
}

std::string IdentityService::registerRecipient(const Models::Recipient& recipient) {
    try {
        // Validate recipient
        if (!recipient.validate()) {
            logger_->error("Invalid recipient data for registration");
            return "";
        }

        // Check for duplicates
        if (isDuplicateRecipient(recipient)) {
            logger_->warning("Duplicate recipient detected");
            return "";
        }

        // First register the underlying person
        Models::Person person(recipient.getFirstName(), recipient.getLastName(),
                             recipient.getEmail(), recipient.getPhone(),
                             recipient.getBloodGroup(), recipient.getBirthDate());
        std::string personId = registerPerson(person);
        
        if (personId.empty()) {
            logger_->error("Failed to register underlying person for recipient");
            return "";
        }

        // Create unique recipient ID and copy recipient
        std::string recipientId = generateUniqueId("REC");
        auto recipientCopy = std::make_unique<Models::Recipient>(recipient);
        recipientCopy->setId(recipientId);

        // Store recipient
        recipients_[recipientId] = std::move(recipientCopy);

        // Log audit event
        logAuditEvent(Models::AuditLog::ActionType::RECIPIENT_REGISTERED,
                     "Recipient registered: " + recipient.getFullName(),
                     "SYSTEM", recipientId, "Recipient");

        logger_->info("Recipient registered successfully: " + recipientId);
        return recipientId;

    } catch (const std::exception& e) {
        logger_->error("Exception during recipient registration: " + std::string(e.what()));
        return "";
    }
}

std::vector<std::string> IdentityService::getAllRecipientIds() const {
    std::vector<std::string> ids;
    ids.reserve(recipients_.size());
    
    for (const auto& pair : recipients_) {
        ids.push_back(pair.first);
    }
    
    return ids;
}

std::unique_ptr<Models::Recipient> IdentityService::getRecipient(const std::string& recipientId) const {
    auto it = recipients_.find(recipientId);
    if (it == recipients_.end()) {
        logger_->warning("Recipient not found: " + recipientId);
        return nullptr;
    }

    return std::make_unique<Models::Recipient>(*it->second);
}

std::string IdentityService::registerHospital(const Models::Hospital& hospital) {
    try {
        // Validate hospital
        if (!hospital.validate()) {
            logger_->error("Invalid hospital data for registration");
            return "";
        }

        // Check for duplicates
        if (isDuplicateHospital(hospital)) {
            logger_->warning("Duplicate hospital detected: " + hospital.getName());
            return "";
        }

        // Create unique ID and copy hospital
        std::string hospitalId = generateUniqueId("HOS");
        auto hospitalCopy = std::make_unique<Models::Hospital>(hospital);
        hospitalCopy->setId(hospitalId);

        // Store hospital
        hospitals_[hospitalId] = std::move(hospitalCopy);

        // Log audit event
        logAuditEvent(Models::AuditLog::ActionType::HOSPITAL_REGISTERED,
                     "Hospital registered: " + hospital.getName(),
                     "SYSTEM", hospitalId, "Hospital");

        logger_->info("Hospital registered successfully: " + hospitalId);
        return hospitalId;

    } catch (const std::exception& e) {
        logger_->error("Exception during hospital registration: " + std::string(e.what()));
        return "";
    }
}

std::unique_ptr<Models::Hospital> IdentityService::getHospital(const std::string& hospitalId) const {
    auto it = hospitals_.find(hospitalId);
    if (it == hospitals_.end()) {
        logger_->warning("Hospital not found: " + hospitalId);
        return nullptr;
    }

    return std::make_unique<Models::Hospital>(*it->second);
}

int IdentityService::getTotalPersonCount() const {
    return static_cast<int>(persons_.size());
}

int IdentityService::getTotalDonorCount() const {
    return static_cast<int>(donors_.size());
}

int IdentityService::getTotalRecipientCount() const {
    return static_cast<int>(recipients_.size());
}

int IdentityService::getTotalHospitalCount() const {
    return static_cast<int>(hospitals_.size());
}

int IdentityService::getActiveDonorCount() const {
    int count = 0;
    for (const auto& pair : donors_) {
        if (pair.second->isActive() && pair.second->getStatus() == Models::Donor::Status::ACTIVE) {
            count++;
        }
    }
    return count;
}

int IdentityService::getActiveRecipientCount() const {
    int count = 0;
    for (const auto& pair : recipients_) {
        if (pair.second->isActiveOnWaitingList() && 
            pair.second->getStatus() == Models::Recipient::Status::WAITING) {
            count++;
        }
    }
    return count;
}

int IdentityService::getActiveHospitalCount() const {
    int count = 0;
    for (const auto& pair : hospitals_) {
        if (pair.second->isActive()) {
            count++;
        }
    }
    return count;
}

std::map<std::string, int> IdentityService::getDonorCountByBloodGroup() const {
    std::map<std::string, int> counts;
    
    for (const auto& pair : donors_) {
        if (pair.second->isActive()) {
            counts[pair.second->getBloodGroup()]++;
        }
    }
    
    return counts;
}

std::map<std::string, int> IdentityService::getRecipientCountByUrgency() const {
    std::map<std::string, int> counts;
    
    for (const auto& pair : recipients_) {
        if (pair.second->isActiveOnWaitingList()) {
            counts[pair.second->getUrgencyLevelString()]++;
        }
    }
    
    return counts;
}

void IdentityService::logAuditEvent(Models::AuditLog::ActionType action, const std::string& description,
                                   const std::string& userId, const std::string& entityId,
                                   const std::string& entityType) const {
    try {
        Models::AuditLog auditLog(action, description, userId, 
                                 Models::AuditLog::UserType::SYSTEM,
                                 entityId, entityType);
        auditLog.updateHash();
        
        // In a real implementation, this would be stored in the audit system
        logger_->debug("Audit: " + auditLog.toString());
        
    } catch (const std::exception& e) {
        logger_->error("Failed to log audit event: " + std::string(e.what()));
    }
}

void IdentityService::updateIndexes(const std::string& personId, const Models::Person& person, bool add) {
    if (add) {
        emailToPersonId_[person.getEmail()] = personId;
        phoneToPersonId_[person.getPhone()] = personId;
    } else {
        auto emailIt = emailToPersonId_.find(person.getEmail());
        if (emailIt != emailToPersonId_.end() && emailIt->second == personId) {
            emailToPersonId_.erase(emailIt);
        }
        
        auto phoneIt = phoneToPersonId_.find(person.getPhone());
        if (phoneIt != phoneToPersonId_.end() && phoneIt->second == personId) {
            phoneToPersonId_.erase(phoneIt);
        }
    }
}

bool IdentityService::isDuplicatePerson(const Models::Person& person) const {
    // Check by email
    auto emailResults = findPersonsByEmail(person.getEmail());
    if (!emailResults.empty()) return true;
    
    // Check by phone
    auto phoneResults = findPersonsByPhone(person.getPhone());
    if (!phoneResults.empty()) return true;
    
    return false;
}

bool IdentityService::isDuplicateDonor(const Models::Donor& donor) const {
    // Check by underlying person properties
    Models::Person person(donor.getFirstName(), donor.getLastName(),
                         donor.getEmail(), donor.getPhone(),
                         donor.getBloodGroup(), donor.getBirthDate());
    return isDuplicatePerson(person);
}

bool IdentityService::isDuplicateRecipient(const Models::Recipient& recipient) const {
    // Check by underlying person properties
    Models::Person person(recipient.getFirstName(), recipient.getLastName(),
                         recipient.getEmail(), recipient.getPhone(),
                         recipient.getBloodGroup(), recipient.getBirthDate());
    return isDuplicatePerson(person);
}

bool IdentityService::isDuplicateHospital(const Models::Hospital& hospital) const {
    // Check by name
    for (const auto& pair : hospitals_) {
        if (pair.second->getName() == hospital.getName()) {
            return true;
        }
    }
    return false;
}

std::string IdentityService::generateUniqueId(const std::string& prefix) const {
    return Utils::UUIDGenerator::generateEntityID(prefix);
}

} // namespace Services
} // namespace OrganTransplantSystem

