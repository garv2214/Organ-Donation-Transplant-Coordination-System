
#include "services/organ_inventory_service.h"
#include "utils/date_utils.h"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <chrono>

namespace OrganTransplantSystem {
namespace Services {

OrganInventoryService::OrganInventoryService() 
    : logger_(std::make_unique<Core::Logger>()), config_(std::make_unique<Core::Configuration>()) {
    logger_->info("OrganInventoryService initialized");
}

OrganInventoryService::OrganInventoryService(std::unique_ptr<Core::Configuration> config)
    : logger_(std::make_unique<Core::Logger>()), config_(std::move(config)) {
    logger_->info("OrganInventoryService initialized with custom configuration");
}

std::string OrganInventoryService::registerOrgan(const Models::Organ& organ) {
    try {
        // Validate organ
        if (!organ.validate()) {
            logger_->error("Invalid organ data for registration");
            return "";
        }

        // Check for duplicates
        if (isDuplicateOrgan(organ)) {
            logger_->warning("Duplicate organ detected");
            return "";
        }

        // Create unique ID and copy organ
        std::string organId = generateOrganId();
        auto organCopy = std::make_unique<Models::Organ>(organ);
        organCopy->setId(organId);

        // Store organ
        organs_[organId] = std::move(organCopy);

        // Update indexes
        updateIndexes(organId, organ, true);


        // Log audit event
        logAuditEvent(Models::AuditLog::ActionType::ORGAN_REGISTERED,
                     "Organ registered: " + organ.getOrganTypeString(),
                     "SYSTEM", Models::AuditLog::UserType::SYSTEM,
                     organId, "Organ");

        logger_->info("Organ registered successfully: " + organId);
        return organId;

    } catch (const std::exception& e) {
        logger_->error("Exception during organ registration: " + std::string(e.what()));
        return "";
    }
}

bool OrganInventoryService::updateOrgan(const std::string& organId, const Models::Organ& updatedOrgan) {
    try {
        auto it = organs_.find(organId);
        if (it == organs_.end()) {
            logger_->error("Organ not found for update: " + organId);
            return false;
        }

        // Validate updated organ
        if (!updatedOrgan.validate()) {
            logger_->error("Invalid updated organ data");
            return false;
        }

        // Update indexes (remove old, add new)
        updateIndexes(organId, *it->second, false);
        updateIndexes(organId, updatedOrgan, true);

        // Update organ
        auto updatedCopy = std::make_unique<Models::Organ>(updatedOrgan);
        updatedCopy->setId(organId);
        it->second = std::move(updatedCopy);


        // Log audit event
        logAuditEvent(Models::AuditLog::ActionType::ORGAN_UPDATED,
                     "Organ updated: " + organId,
                     "SYSTEM", Models::AuditLog::UserType::SYSTEM,
                     organId, "Organ");

        logger_->info("Organ updated successfully: " + organId);
        return true;

    } catch (const std::exception& e) {
        logger_->error("Exception during organ update: " + std::string(e.what()));
        return false;
    }
}

bool OrganInventoryService::updateOrganStatus(const std::string& organId, Models::Organ::Status status) {
    try {
        auto it = organs_.find(organId);
        if (it == organs_.end()) {
            logger_->error("Organ not found for status update: " + organId);
            return false;
        }

        Models::Organ::Status oldStatus = it->second->getStatus();
        it->second->setStatus(status);

        // Update indexes
        updateIndexes(organId, *it->second, false);
        updateIndexes(organId, *it->second, true);


        // Log audit event
        logAuditEvent(Models::AuditLog::ActionType::ORGAN_STATUS_CHANGED,
                     "Organ status changed: " + organId + " " + 
                     it->second->getStatusString(oldStatus) + " -> " + 
                     it->second->getStatusString(status),
                     "SYSTEM", Models::AuditLog::UserType::SYSTEM,
                     organId, "Organ");

        logger_->info("Organ status updated successfully: " + organId + " -> " + 
                     it->second->getStatusString(status));
        return true;

    } catch (const std::exception& e) {
        logger_->error("Exception during organ status update: " + std::string(e.what()));
        return false;
    }
}

bool OrganInventoryService::reserveOrgan(const std::string& organId, const std::string& recipientId) {
    try {
        auto it = organs_.find(organId);
        if (it == organs_.end()) {
            logger_->error("Organ not found for reservation: " + organId);
            return false;
        }

        if (it->second->getStatus() != Models::Organ::Status::AVAILABLE) {
            logger_->error("Organ not available for reservation: " + organId);
            return false;
        }

        it->second->setStatus(Models::Organ::Status::RESERVED);
        it->second->setReservedRecipientId(recipientId);
        it->second->setReservationTime(Utils::DateUtils::getCurrentTimestamp());


        // Log audit event
        logAuditEvent(Models::AuditLog::ActionType::ORGAN_RESERVED,
                     "Organ reserved: " + organId + " for recipient: " + recipientId,
                     "SYSTEM", Models::AuditLog::UserType::SYSTEM,
                     organId, "Organ");

        logger_->info("Organ reserved successfully: " + organId);
        return true;

    } catch (const std::exception& e) {
        logger_->error("Exception during organ reservation: " + std::string(e.what()));
        return false;
    }
}

bool OrganInventoryService::allocateOrgan(const std::string& organId, const std::string& recipientId) {
    try {
        auto it = organs_.find(organId);
        if (it == organs_.end()) {
            logger_->error("Organ not found for allocation: " + organId);
            return false;
        }

        if (it->second->getStatus() != Models::Organ::Status::RESERVED) {
            logger_->error("Organ not reserved for allocation: " + organId);
            return false;
        }

        if (it->second->getReservedRecipientId() != recipientId) {
            logger_->error("Organ reserved for different recipient: " + organId);
            return false;
        }

        it->second->setStatus(Models::Organ::Status::ALLOCATED);
        it->second->setAllocationTime(Utils::DateUtils::getCurrentTimestamp());


        // Log audit event
        logAuditEvent(Models::AuditLog::ActionType::ORGAN_ALLOCATED,
                     "Organ allocated: " + organId + " to recipient: " + recipientId,
                     "SYSTEM", Models::AuditLog::UserType::SYSTEM,
                     organId, "Organ");

        logger_->info("Organ allocated successfully: " + organId);
        return true;

    } catch (const std::exception& e) {
        logger_->error("Exception during organ allocation: " + std::string(e.what()));
        return false;
    }
}

std::unique_ptr<Models::Organ> OrganInventoryService::getOrgan(const std::string& organId) const {
    auto it = organs_.find(organId);
    if (it == organs_.end()) {
        logger_->warning("Organ not found: " + organId);
        return nullptr;
    }

    return std::make_unique<Models::Organ>(*it->second);
}

std::vector<std::string> OrganInventoryService::findAvailableOrgansByType(Models::Organ::OrganType organType) const {
    std::vector<std::string> results;
    
    auto it = organTypeToOrganIds_.find(Models::Organ::organTypeToString(organType));
    if (it != organTypeToOrganIds_.end()) {
        for (const auto& organId : it->second) {
            auto organIt = organs_.find(organId);
            if (organIt != organs_.end() && 
                organIt->second->getStatus() == Models::Organ::Status::AVAILABLE) {
                results.push_back(organId);
            }
        }
    }
    
    return results;
}

std::vector<std::string> OrganInventoryService::findExpiringOrgans(int hoursThreshold) const {
    std::vector<std::string> results;
    auto currentTime = Utils::DateUtils::getCurrentTimestamp();
    
    for (const auto& pair : organs_) {
        auto expirationTime = pair.second->getExpirationTime();
        if (!expirationTime.empty()) {
            auto timeDiff = Utils::DateUtils::getTimeDifferenceHours(currentTime, expirationTime);
            if (timeDiff <= hoursThreshold && timeDiff >= 0) {
                results.push_back(pair.first);
            }
        }
    }
    
    return results;
}

std::vector<std::string> OrganInventoryService::getAllOrganIds() const {
    std::vector<std::string> ids;
    ids.reserve(organs_.size());
    
    for (const auto& pair : organs_) {
        ids.push_back(pair.first);
    }
    
    return ids;
}

std::vector<std::string> OrganInventoryService::getAvailableOrganIds() const {
    std::vector<std::string> results;
    
    for (const auto& pair : organs_) {
        if (pair.second->getStatus() == Models::Organ::Status::AVAILABLE) {
            results.push_back(pair.first);
        }
    }
    
    return results;
}

int OrganInventoryService::getTotalOrganCount() const {
    return static_cast<int>(organs_.size());
}

int OrganInventoryService::getAvailableOrganCount() const {
    int count = 0;
    for (const auto& pair : organs_) {
        if (pair.second->getStatus() == Models::Organ::Status::AVAILABLE) {
            count++;
        }
    }
    return count;
}

std::map<Models::Organ::OrganType, int> OrganInventoryService::getOrganCountByType() const {
    std::map<Models::Organ::OrganType, int> counts;
    
    for (const auto& pair : organs_) {
        counts[pair.second->getOrganType()]++;
    }
    
    return counts;
}

void OrganInventoryService::logAuditEvent(Models::AuditLog::ActionType action, const std::string& description,
                                         const std::string& userId, const std::string& entityId,
                                         const std::string& entityType) const {
    try {
        Models::AuditLog auditLog(action, description, userId, 
                                 Models::AuditLog::UserType::SYSTEM,
                                 entityId, entityType);
        auditLog.updateHash();
        
        logger_->debug("Audit: " + auditLog.toString());
        
    } catch (const std::exception& e) {
        logger_->error("Failed to log audit event: " + std::string(e.what()));
    }
}

void OrganInventoryService::updateIndexes(const std::string& organId, const Models::Organ& organ, bool add) {
    if (add) {
        organTypeToOrganIds_[organ.getOrganTypeString()].push_back(organId);
        hospitalIdToOrganIds_[organ.getHospitalId()].push_back(organId);
        donorIdToOrganIds_[organ.getDonorId()].push_back(organId);
        statusToOrganIds_[organ.getStatusString()].push_back(organId);
        bloodGroupToOrganIds_[organ.getBloodGroup()].push_back(organId);
    } else {
        // Remove from indexes (simplified - in production would be more thorough)
        // This is a placeholder for index management
    }
}

bool OrganInventoryService::isDuplicateOrgan(const Models::Organ& organ) const {
    // Check if same organ from same donor already exists
    for (const auto& pair : organs_) {
        if (pair.second->getDonorId() == organ.getDonorId() &&
            pair.second->getOrganType() == organ.getOrganType()) {
            return true;
        }
    }
    return false;
}

std::string OrganInventoryService::generateOrganId() const {
    return Utils::UUIDGenerator::generateEntityID("ORG");
}

} // namespace Services
} // namespace OrganTransplantSystem

