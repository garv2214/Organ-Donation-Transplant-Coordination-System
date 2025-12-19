#pragma once


#include "person.h"
#include <vector>
#include <chrono>
#include <string>
#include <memory>
#include <iomanip>
#include <sstream>
#include <map>

namespace OrganTransplantSystem {
namespace Models {

/**
 * @brief Represents an organ recipient
 * Extends Person with recipient-specific attributes and behaviors
 */
class Recipient : public Person {
public:
    enum class UrgencyLevel {
        LOW,        // Can wait indefinitely
        MEDIUM,     // 6-12 months
        HIGH,       // 3-6 months
        CRITICAL,   // 1-3 months
        EMERGENCY   // Hours to days
    };

    enum class Status {
        WAITING,        // Actively waiting for transplant
        MATCHED,        // Organ match found, awaiting approval
        RESERVED,       // Organ reserved, awaiting transplant
        TRANSPLANTED,   // Transplant completed
        SUSPENDED,      // Temporarily suspended
        EXPIRED,        // Removed from waiting list
        DECEASED        // Recipient passed away
    };

    enum class BloodGroupCompatibility {
        UNIVERSAL_DONOR,    // O- can donate to anyone
        UNIVERSAL_RECIPIENT, // AB+ can receive from anyone
        COMPATIBLE,          // Standard compatibility
        INCOMPATIBLE         // No compatibility
    };

private:
    UrgencyLevel urgencyLevel_;
    Status status_;
    std::vector<std::string> neededOrgans_;
    std::vector<std::string> compatibleDonorBloodTypes_;
    std::string medicalRecordNumber_;
    std::string primaryDoctorId_;
    std::string hospitalId_;
    std::chrono::system_clock::time_point registrationDate_;
    std::chrono::system_clock::time_point lastUpdate_;
    std::vector<std::string> medicalConditions_;
    std::vector<std::string> allergies_;
    std::vector<std::string> medications_;
    double weight_; // in kg
    double height_; // in cm
    double priorityScore_; // System-calculated priority
    std::vector<std::string> previousTransplants_;
    bool isActiveOnList_;
    std::string waitingListPosition_;
    int estimatedWaitTimeDays_;
    std::vector<std::string> rejectionReasons_;

public:

    // Constructors
    Recipient() : Person(), urgencyLevel_(UrgencyLevel::LOW), status_(Status::WAITING),
                  medicalRecordNumber_(""), primaryDoctorId_(""), hospitalId_(""),
                  weight_(0.0), height_(0.0), priorityScore_(0.0), isActiveOnList_(true),
                  estimatedWaitTimeDays_(0) {
        lastUpdate_ = Utils::DateUtils::now();
    }

    Recipient(const std::string& firstName, const std::string& lastName,
              const std::string& email, const std::string& phone,
              const std::string& bloodGroup, const std::chrono::system_clock::time_point& birthDate,
              UrgencyLevel urgency = UrgencyLevel::MEDIUM)
        : Person(firstName, lastName, email, phone, bloodGroup, birthDate),
          urgencyLevel_(urgency), status_(Status::WAITING),
          medicalRecordNumber_(""), primaryDoctorId_(""), hospitalId_(""),
          weight_(0.0), height_(0.0), priorityScore_(0.0), isActiveOnList_(true),
          estimatedWaitTimeDays_(0) {
        registrationDate_ = Utils::DateUtils::now();
        lastUpdate_ = Utils::DateUtils::now();
        updatePriorityScore();
    }

    // Getters
    UrgencyLevel getUrgencyLevel() const { return urgencyLevel_; }
    Status getStatus() const { return status_; }
    const std::vector<std::string>& getNeededOrgans() const { return neededOrgans_; }
    const std::vector<std::string>& getCompatibleDonorBloodTypes() const { return compatibleDonorBloodTypes_; }
    const std::string& getMedicalRecordNumber() const { return medicalRecordNumber_; }
    const std::string& getPrimaryDoctorId() const { return primaryDoctorId_; }
    const std::string& getHospitalId() const { return hospitalId_; }
    std::chrono::system_clock::time_point getRegistrationDate() const { return registrationDate_; }
    std::chrono::system_clock::time_point getLastUpdate() const { return lastUpdate_; }
    const std::vector<std::string>& getMedicalConditions() const { return medicalConditions_; }
    const std::vector<std::string>& getAllergies() const { return allergies_; }
    const std::vector<std::string>& getMedications() const { return medications_; }
    double getWeight() const { return weight_; }
    double getHeight() const { return height_; }
    double getPriorityScore() const { return priorityScore_; }
    const std::vector<std::string>& getPreviousTransplants() const { return previousTransplants_; }
    bool isActiveOnWaitingList() const { return isActiveOnList_; }
    const std::string& getWaitingListPosition() const { return waitingListPosition_; }
    int getEstimatedWaitTimeDays() const { return estimatedWaitTimeDays_; }
    const std::vector<std::string>& getRejectionReasons() const { return rejectionReasons_; }


    // Setters
    void setUrgencyLevel(UrgencyLevel level) { 
        urgencyLevel_ = level; 
        lastUpdate_ = Utils::DateUtils::now();
        updatePriorityScore(); 
    }

    void setStatus(Status status) { 
        status_ = status; 
        lastUpdate_ = Utils::DateUtils::now(); 
    }
    void setMedicalRecordNumber(const std::string& mrn) { medicalRecordNumber_ = mrn; }
    void setPrimaryDoctorId(const std::string& doctorId) { primaryDoctorId_ = doctorId; }
    void setHospitalId(const std::string& hospitalId) { hospitalId_ = hospitalId; }
    void setWeight(double weight) { weight_ = weight; }
    void setHeight(double height) { height_ = height; }
    void setActiveOnList(bool active) { isActiveOnList_ = active; }
    void setWaitingListPosition(const std::string& position) { waitingListPosition_ = position; }
    void setEstimatedWaitTimeDays(int days) { estimatedWaitTimeDays_ = days; }


    // Organ management methods
    void addNeededOrgan(const std::string& organType) {
        if (!isOrganNeeded(organType)) {
            neededOrgans_.push_back(organType);
            lastUpdate_ = Utils::DateUtils::now();
            updatePriorityScore();
        }
    }

    void removeNeededOrgan(const std::string& organType) {
        auto it = std::find(neededOrgans_.begin(), neededOrgans_.end(), organType);
        if (it != neededOrgans_.end()) {
            neededOrgans_.erase(it);
            lastUpdate_ = Utils::DateUtils::now();
            updatePriorityScore();
        }
    }

    bool isOrganNeeded(const std::string& organType) const {
        return std::find(neededOrgans_.begin(), neededOrgans_.end(), organType) != neededOrgans_.end();
    }


    // Medical condition management
    void addMedicalCondition(const std::string& condition) {
        medicalConditions_.push_back(condition);
        lastUpdate_ = Utils::DateUtils::now();
    }

    void removeMedicalCondition(const std::string& condition) {
        auto it = std::find(medicalConditions_.begin(), medicalConditions_.end(), condition);
        if (it != medicalConditions_.end()) {
            medicalConditions_.erase(it);
            lastUpdate_ = Utils::DateUtils::now();
        }
    }

    void addAllergy(const std::string& allergy) {
        allergies_.push_back(allergy);
        lastUpdate_ = Utils::DateUtils::now();
    }

    void removeAllergy(const std::string& allergy) {
        auto it = std::find(allergies_.begin(), allergies_.end(), allergy);
        if (it != allergies_.end()) {
            allergies_.erase(it);
            lastUpdate_ = Utils::DateUtils::now();
        }
    }

    void addMedication(const std::string& medication) {
        medications_.push_back(medication);
        lastUpdate_ = Utils::DateUtils::now();
    }

    void removeMedication(const std::string& medication) {
        auto it = std::find(medications_.begin(), medications_.end(), medication);
        if (it != medications_.end()) {
            medications_.erase(it);
            lastUpdate_ = Utils::DateUtils::now();
        }
    }

    void addPreviousTransplant(const std::string& organType) {
        previousTransplants_.push_back(organType);
        lastUpdate_ = Utils::DateUtils::now();
    }

    // Compatibility and scoring
    BloodGroupCompatibility checkCompatibility(const std::string& donorBloodGroup) const {
        if (bloodGroup_ == "O-" && donorBloodGroup == "O-") {
            return BloodGroupCompatibility::UNIVERSAL_DONOR;
        } else if (bloodGroup_ == "AB+" && donorBloodGroup == "AB+") {
            return BloodGroupCompatibility::UNIVERSAL_RECIPIENT;
        } else if (isBloodTypeCompatible(donorBloodGroup)) {
            return BloodGroupCompatibility::COMPATIBLE;
        } else {
            return BloodGroupCompatibility::INCOMPATIBLE;
        }
    }

    void updatePriorityScore() {
        double score = 0.0;
        
        // Urgency weighting
        switch (urgencyLevel_) {
            case UrgencyLevel::EMERGENCY: score += 1000; break;
            case UrgencyLevel::CRITICAL: score += 800; break;
            case UrgencyLevel::HIGH: score += 600; break;
            case UrgencyLevel::MEDIUM: score += 400; break;
            case UrgencyLevel::LOW: score += 200; break;
        }
        

        // Waiting time bonus
        int waitingDays = Utils::DateUtils::calculateWaitingDays(registrationDate_);
        score += waitingDays * 0.1; // 0.1 points per day
        
        // Age factor (younger patients get slight priority)
        int age = getAge();
        if (age < 18) score += 50;
        else if (age < 30) score += 30;
        else if (age > 65) score += 20;
        
        priorityScore_ = score;
    }

    // Validation
    bool validate() const override {
        return Person::validate() &&
               !medicalRecordNumber_.empty() &&
               Utils::Validator::isValidMedicalRecordNumber(medicalRecordNumber_) &&
               !primaryDoctorId_.empty() &&
               !hospitalId_.empty() &&
               !neededOrgans_.empty() &&
               weight_ > 0.0 && weight_ < 500.0 &&
               height_ > 0.0 && height_ < 300.0;
    }

    // Utility methods
    bool isEligibleForTransplant() const {
        return status_ == Status::WAITING && 
               isActiveOnList_ && 
               !neededOrgans_.empty() &&
               validate();
    }


    bool needsUpdate() const {
        auto now = Utils::DateUtils::now();
        auto duration = now - lastUpdate_;
        auto hours = std::chrono::duration_cast<std::chrono::hours>(duration).count();
        auto daysSinceUpdate = hours / 24;
        return daysSinceUpdate > 30; // 30 days
    }

    int getWaitingDays() const {
        return Utils::DateUtils::calculateWaitingDays(registrationDate_);
    }

    double calculateBMI() const {
        if (height_ <= 0.0) return 0.0;
        double heightInMeters = height_ / 100.0;
        return weight_ / (heightInMeters * heightInMeters);
    }

    std::string getUrgencyLevelString() const {
        switch (urgencyLevel_) {
            case UrgencyLevel::LOW: return "Low";
            case UrgencyLevel::MEDIUM: return "Medium";
            case UrgencyLevel::HIGH: return "High";
            case UrgencyLevel::CRITICAL: return "Critical";
            case UrgencyLevel::EMERGENCY: return "Emergency";
            default: return "Unknown";
        }
    }

    std::string getStatusString() const {
        switch (status_) {
            case Status::WAITING: return "Waiting";
            case Status::MATCHED: return "Matched";
            case Status::RESERVED: return "Reserved";
            case Status::TRANSPLANTED: return "Transplanted";
            case Status::SUSPENDED: return "Suspended";
            case Status::EXPIRED: return "Expired";
            case Status::DECEASED: return "Deceased";
            default: return "Unknown";
        }
    }


    void addRejectionReason(const std::string& reason) {
        rejectionReasons_.push_back(reason);
        lastUpdate_ = Utils::DateUtils::now();
    }


    std::string toString() const {
        std::stringstream ss;
        ss << "Recipient[" << Person::toString() 
           << ", Urgency: " << getUrgencyLevelString()
           << ", Status: " << getStatusString()
           << ", Needed Organs: " << neededOrgans_.size()
           << ", Priority Score: " << std::fixed << std::setprecision(1) << priorityScore_
           << ", Waiting Days: " << getWaitingDays()
           << ", Eligible: " << (isEligibleForTransplant() ? "Yes" : "No") << "]";
        return ss.str();
    }

private:
    bool isBloodTypeCompatible(const std::string& donorBloodGroup) const {
        // Basic blood type compatibility matrix
        static const std::map<std::string, std::vector<std::string>> compatibility = {
            {"O+", {"O+", "O-"}},
            {"O-", {"O-"}},
            {"A+", {"A+", "A-", "O+", "O-"}},
            {"A-", {"A-", "O-"}},
            {"B+", {"B+", "B-", "O+", "O-"}},
            {"B-", {"B-", "O-"}},
            {"AB+", {"A+", "A-", "B+", "B-", "AB+", "AB-", "O+", "O-"}},
            {"AB-", {"A-", "B-", "AB-", "O-"}}
        };

        auto it = compatibility.find(bloodGroup_);
        if (it != compatibility.end()) {
            return std::find(it->second.begin(), it->second.end(), donorBloodGroup) != it->second.end();
        }
        return false;
    }
};

} // namespace Models
} // namespace OrganTransplantSystem

