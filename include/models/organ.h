#pragma once

#include <string>
#include <vector>
#include <memory>
#include <chrono>
#include <iomanip>
#include <sstream>
#include "utils/uuid_generator.h"
#include "utils/validator.h"

namespace OrganTransplantSystem {
namespace Models {

/**
 * @brief Represents an individual organ in the system
 * Tracks organ lifecycle, compatibility, and matching information
 */
class Organ {
public:
    enum class OrganType {
        HEART,
        LIVER,
        KIDNEY,
        LUNG,
        PANCREAS,
        INTESTINE,
        CORNEA,
        SKIN,
        BONE,
        BONE_MARROW,
        BLOOD,
        TISSUE
    };

    enum class Status {
        AVAILABLE,       // Organ is available for matching
        RESERVED,        // Organ is reserved for a specific recipient
        ALLOCATED,       // Organ has been allocated (transplant scheduled)
        TRANSPLANTED,    // Organ has been transplanted
        EXPIRED,         // Organ has expired (too old for transplant)
        REJECTED,        // Organ was rejected during evaluation
        DISCARDED        // Organ was discarded due to medical issues
    };

    enum class Quality {
        EXCELLENT,       // Optimal condition
        GOOD,            // Good condition
        FAIR,            // Acceptable condition
        POOR,            // Poor condition but usable
        UNACCEPTABLE     // Not suitable for transplant
    };

    enum class HarvestingType {
        LIVING_DONOR,    // Organ harvested from living donor
        DECEASED_DONOR,  // Organ harvested from deceased donor
        BRAIN_DEATH,     // Organ from brain-dead donor
        CIRCULATORY_DEATH // Organ from circulatory death donor
    };

private:
    std::string id_;
    OrganType organType_;
    Status status_;
    Quality quality_;
    HarvestingType harvestingType_;
    std::string donorId_;
    std::string hospitalId_;
    std::chrono::system_clock::time_point harvestingDate_;
    std::chrono::system_clock::time_point expiryDate_;
    std::chrono::system_clock::time_point registrationDate_;
    std::vector<std::string> compatibleRecipients_; // Recipient IDs that are compatible
    std::string recipientId_; // Current recipient if reserved/allocated
    std::vector<std::string> medicalTests_; // Blood type, HIV, Hepatitis, etc.
    double weight_; // Organ weight in grams
    double size_; // Organ size (generic measurement)
    std::string bloodGroup_;
    bool isABOCompatible_;
    bool isCrossMatchPositive_;
    std::vector<std::string> contraindications_;
    std::string notes_;
    std::string harvestedBy_; // Doctor who harvested
    std::string storageLocation_;
    double preservationTime_; // Hours since harvest
    bool requiresSpecialTransport_;
    std::vector<std::string> organSpecificMetrics_;

public:

    // Constructors
    Organ() : organType_(OrganType::KIDNEY), status_(Status::AVAILABLE),
              quality_(Quality::GOOD), harvestingType_(HarvestingType::DECEASED_DONOR),
              weight_(0.0), size_(0.0), bloodGroup_(""), isABOCompatible_(true),
              isCrossMatchPositive_(false), preservationTime_(0.0),
              requiresSpecialTransport_(false) {
        id_ = Utils::UUIDGenerator::generateEntityID("ORG");
        registrationDate_ = Utils::DateUtils::now();
        harvestingDate_ = registrationDate_;
    }

    Organ(OrganType organType, const std::string& donorId, const std::string& hospitalId,
          HarvestingType harvestingType = HarvestingType::DECEASED_DONOR)
        : organType_(organType), donorId_(donorId), hospitalId_(hospitalId),
          harvestingType_(harvestingType), quality_(Quality::GOOD),
          status_(Status::AVAILABLE), weight_(0.0), size_(0.0),
          bloodGroup_(""), isABOCompatible_(true), isCrossMatchPositive_(false),
          preservationTime_(0.0), requiresSpecialTransport_(false) {
        id_ = Utils::UUIDGenerator::generateEntityID("ORG");
        registrationDate_ = Utils::DateUtils::now();
        harvestingDate_ = registrationDate_;
        calculateExpiryDate();
    }

    // Getters
    const std::string& getId() const { return id_; }
    OrganType getOrganType() const { return organType_; }
    Status getStatus() const { return status_; }
    Quality getQuality() const { return quality_; }
    HarvestingType getHarvestingType() const { return harvestingType_; }
    const std::string& getDonorId() const { return donorId_; }
    const std::string& getHospitalId() const { return hospitalId_; }
    std::chrono::system_clock::time_point getHarvestingDate() const { return harvestingDate_; }
    std::chrono::system_clock::time_point getExpiryDate() const { return expiryDate_; }
    std::chrono::system_clock::time_point getRegistrationDate() const { return registrationDate_; }
    const std::vector<std::string>& getCompatibleRecipients() const { return compatibleRecipients_; }

    const std::string& getRecipientId() const { return recipientId_; }
    const std::string& getReservedRecipientId() const { return recipientId_; }
    const std::vector<std::string>& getMedicalTests() const { return medicalTests_; }
    double getWeight() const { return weight_; }
    double getSize() const { return size_; }
    const std::string& getBloodGroup() const { return bloodGroup_; }
    bool isABOCompatible() const { return isABOCompatible_; }
    bool isCrossMatchPositive() const { return isCrossMatchPositive_; }
    const std::vector<std::string>& getContraindications() const { return contraindications_; }
    const std::string& getNotes() const { return notes_; }
    const std::string& getHarvestedBy() const { return harvestedBy_; }
    const std::string& getStorageLocation() const { return storageLocation_; }
    double getPreservationTime() const { return preservationTime_; }
    bool requiresSpecialTransport() const { return requiresSpecialTransport_; }
    const std::vector<std::string>& getOrganSpecificMetrics() const { return organSpecificMetrics_; }

    // Setters
    void setId(const std::string& id) { id_ = id; }
    void setStatus(Status status) { status_ = status; }
    void setQuality(Quality quality) { quality_ = quality; }
    void setBloodGroup(const std::string& bloodGroup) { 
        bloodGroup_ = bloodGroup; 
        updatePreservationTime();
    }
    void setWeight(double weight) { weight_ = weight; }
    void setSize(double size) { size_ = size; }
    void setABOCompatible(bool compatible) { isABOCompatible_ = compatible; }
    void setCrossMatchPositive(bool positive) { isCrossMatchPositive_ = positive; }
    void setHarvestedBy(const std::string& doctor) { harvestedBy_ = doctor; }
    void setStorageLocation(const std::string& location) { storageLocation_ = location; }

    void setSpecialTransport(bool required) { requiresSpecialTransport_ = required; }
    void setNotes(const std::string& notes) { notes_ = notes; }
    void setReservedRecipientId(const std::string& recipientId) { recipientId_ = recipientId; }
    void setReservationTime(const std::string& timestamp) { 
        // Store reservation time as string for now - in production would be time_point
        reservationDate_ = std::chrono::system_clock::now(); 
    }
    void setAllocationTime(const std::string& timestamp) { 
        // Store allocation time as string for now - in production would be time_point
        // Could add a separate allocation time field if needed
    }

    // Medical test management
    void addMedicalTest(const std::string& test) {
        if (!hasMedicalTest(test)) {
            medicalTests_.push_back(test);
        }
    }

    void removeMedicalTest(const std::string& test) {
        auto it = std::find(medicalTests_.begin(), medicalTests_.end(), test);
        if (it != medicalTests_.end()) {
            medicalTests_.erase(it);
        }
    }

    bool hasMedicalTest(const std::string& test) const {
        return std::find(medicalTests_.begin(), medicalTests_.end(), test) != medicalTests_.end();
    }

    // Contraindication management
    void addContraindication(const std::string& contraindication) {
        if (!hasContraindication(contraindication)) {
            contraindications_.push_back(contraindication);
        }
    }

    void removeContraindication(const std::string& contraindication) {
        auto it = std::find(contraindications_.begin(), contraindications_.end(), contraindication);
        if (it != contraindications_.end()) {
            contraindications_.erase(it);
        }
    }

    bool hasContraindication(const std::string& contraindication) const {
        return std::find(contraindications_.begin(), contraindications_.end(), contraindication) != contraindications_.end();
    }

    // Recipient management
    void addCompatibleRecipient(const std::string& recipientId) {
        if (!isRecipientCompatible(recipientId)) {
            compatibleRecipients_.push_back(recipientId);
        }
    }

    void removeCompatibleRecipient(const std::string& recipientId) {
        auto it = std::find(compatibleRecipients_.begin(), compatibleRecipients_.end(), recipientId);
        if (it != compatibleRecipients_.end()) {
            compatibleRecipients_.erase(it);
        }
    }

    bool isRecipientCompatible(const std::string& recipientId) const {
        return std::find(compatibleRecipients_.begin(), compatibleRecipients_.end(), recipientId) != compatibleRecipients_.end();
    }

    void reserveForRecipient(const std::string& recipientId) {
        if (status_ == Status::AVAILABLE) {
            recipientId_ = recipientId;
            status_ = Status::RESERVED;
        }
    }

    void allocateToRecipient(const std::string& recipientId) {
        if (status_ == Status::RESERVED && recipientId_ == recipientId) {
            status_ = Status::ALLOCATED;
        }
    }

    void confirmTransplant() {
        if (status_ == Status::ALLOCATED) {
            status_ = Status::TRANSPLANTED;
        }
    }

    // Organ-specific metric management
    void addOrganSpecificMetric(const std::string& metric) {
        if (!hasOrganSpecificMetric(metric)) {
            organSpecificMetrics_.push_back(metric);
        }
    }

    void removeOrganSpecificMetric(const std::string& metric) {
        auto it = std::find(organSpecificMetrics_.begin(), organSpecificMetrics_.end(), metric);
        if (it != organSpecificMetrics_.end()) {
            organSpecificMetrics_.erase(it);
        }
    }

    bool hasOrganSpecificMetric(const std::string& metric) const {
        return std::find(organSpecificMetrics_.begin(), organSpecificMetrics_.end(), metric) != organSpecificMetrics_.end();
    }

    // Validation
    bool validate() const {
        return !id_.empty() &&
               Utils::Validator::isValidOrganType(getOrganTypeString()) &&
               !donorId_.empty() &&
               !hospitalId_.empty() &&
               !bloodGroup_.empty() &&
               Utils::Validator::isValidBloodGroup(bloodGroup_) &&
               expiryDate_ > registrationDate_ &&
               preservationTime_ >= 0.0;
    }

    // Utility methods
    bool isAvailable() const {
        return status_ == Status::AVAILABLE;
    }


    bool isExpired() const {
        auto now = Utils::DateUtils::now();
        return now > expiryDate_;
    }

    bool isValidForTransplant() const {
        return isAvailable() && 
               !isExpired() && 
               quality_ != Quality::UNACCEPTABLE &&
               quality_ != Quality::POOR &&
               isABOCompatible_ &&
               contraindications_.empty();
    }


    void updatePreservationTime() {
        auto now = Utils::DateUtils::now();
        auto duration = now - harvestingDate_;
        auto hours = std::chrono::duration_cast<std::chrono::hours>(duration).count();
        preservationTime_ = static_cast<double>(hours);
    }

    void calculateExpiryDate() {
        // Different organs have different preservation times
        int preservationHours;
        switch (organType_) {
            case OrganType::HEART:
            case OrganType::LUNG:
                preservationHours = 4; // 4 hours
                break;
            case OrganType::LIVER:
                preservationHours = 8; // 8 hours
                break;
            case OrganType::KIDNEY:
            case OrganType::PANCREAS:
                preservationHours = 24; // 24 hours
                break;
            case OrganType::INTESTINE:
                preservationHours = 6; // 6 hours
                break;
            case OrganType::CORNEA:
                preservationHours = 72; // 3 days
                break;
            default:
                preservationHours = 12; // Default 12 hours
                break;
        }
        
        expiryDate_ = harvestingDate_ + std::chrono::hours(preservationHours);
    }

    int getRemainingHours() const {
        auto now = std::chrono::system_clock::now();
        auto remaining = std::chrono::duration_cast<std::chrono::hours>(expiryDate_ - now);
        return static_cast<int>(remaining.count());
    }

    std::string getOrganTypeString() const {
        switch (organType_) {
            case OrganType::HEART: return "heart";
            case OrganType::LIVER: return "liver";
            case OrganType::KIDNEY: return "kidney";
            case OrganType::LUNG: return "lung";
            case OrganType::PANCREAS: return "pancreas";
            case OrganType::INTESTINE: return "intestine";
            case OrganType::CORNEA: return "cornea";
            case OrganType::SKIN: return "skin";
            case OrganType::BONE: return "bone";
            case OrganType::BONE_MARROW: return "bone_marrow";
            case OrganType::BLOOD: return "blood";
            case OrganType::TISSUE: return "tissue";
            default: return "unknown";
        }
    }


    std::string getStatusString() const {
        switch (status_) {
            case Status::AVAILABLE: return "Available";
            case Status::RESERVED: return "Reserved";
            case Status::ALLOCATED: return "Allocated";
            case Status::TRANSPLANTED: return "Transplanted";
            case Status::EXPIRED: return "Expired";
            case Status::REJECTED: return "Rejected";
            case Status::DISCARDED: return "Discarded";
            default: return "Unknown";
        }
    }

    std::string getStatusString(Status status) const {
        switch (status) {
            case Status::AVAILABLE: return "Available";
            case Status::RESERVED: return "Reserved";
            case Status::ALLOCATED: return "Allocated";
            case Status::TRANSPLANTED: return "Transplanted";
            case Status::EXPIRED: return "Expired";
            case Status::REJECTED: return "Rejected";
            case Status::DISCARDED: return "Discarded";
            default: return "Unknown";
        }
    }

    static std::string organTypeToString(OrganType type) {
        switch (type) {
            case OrganType::HEART: return "heart";
            case OrganType::LIVER: return "liver";
            case OrganType::KIDNEY: return "kidney";
            case OrganType::LUNG: return "lung";
            case OrganType::PANCREAS: return "pancreas";
            case OrganType::INTESTINE: return "intestine";
            case OrganType::CORNEA: return "cornea";
            case OrganType::SKIN: return "skin";
            case OrganType::BONE: return "bone";
            case OrganType::BONE_MARROW: return "bone_marrow";
            case OrganType::BLOOD: return "blood";
            case OrganType::TISSUE: return "tissue";
            default: return "unknown";
        }
    }

    std::string getExpirationTime() const {
        // Return expiration time as string for compatibility with existing code
        auto expiryTime = std::chrono::system_clock::to_time_t(expiryDate_);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&expiryTime), "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }

    std::string getQualityString() const {
        switch (quality_) {
            case Quality::EXCELLENT: return "Excellent";
            case Quality::GOOD: return "Good";
            case Quality::FAIR: return "Fair";
            case Quality::POOR: return "Poor";
            case Quality::UNACCEPTABLE: return "Unacceptable";
            default: return "Unknown";
        }
    }

    std::string getHarvestingTypeString() const {
        switch (harvestingType_) {
            case HarvestingType::LIVING_DONOR: return "Living Donor";
            case HarvestingType::DECEASED_DONOR: return "Deceased Donor";
            case HarvestingType::BRAIN_DEATH: return "Brain Death";
            case HarvestingType::CIRCULATORY_DEATH: return "Circulatory Death";
            default: return "Unknown";
        }
    }

    std::string toString() const {
        std::stringstream ss;
        ss << "Organ[ID: " << id_ 
           << ", Type: " << getOrganTypeString()
           << ", Status: " << getStatusString()
           << ", Quality: " << getQualityString()
           << ", Blood Group: " << bloodGroup_
           << ", Preservation Time: " << std::fixed << std::setprecision(1) << preservationTime_ << "h"
           << ", Remaining Hours: " << getRemainingHours()
           << ", Valid: " << (isValidForTransplant() ? "Yes" : "No") << "]";
        return ss.str();
    }

    // Comparison operators
    bool operator==(const Organ& other) const {
        return id_ == other.id_;
    }

    bool operator!=(const Organ& other) const {
        return !(*this == other);
    }
};

} // namespace Models
} // namespace OrganTransplantSystem

