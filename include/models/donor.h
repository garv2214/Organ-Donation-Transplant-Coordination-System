#pragma once


#include "person.h"
#include <vector>
#include <chrono>
#include <string>
#include <memory>
#include <iomanip>
#include <sstream>

namespace OrganTransplantSystem {
namespace Models {

/**
 * @brief Represents an organ donor
 * Extends Person with donor-specific attributes and behaviors
 */
class Donor : public Person {
public:
    enum class DonationType {
        LIVING,     // Living donor (e.g., kidney, liver segment)
        DECEASED,   // Deceased donor
        DONATION_AFTER_BRAIN_DEATH,
        DONATION_AFTER_CIRCULATORY_DEATH
    };

    enum class Status {
        REGISTERED,
        ACTIVE,
        SUSPENDED,
        EXPIRED,
        DECEASED,
        WITHDRAWN
    };

private:
    DonationType donationType_;
    Status status_;
    std::vector<std::string> availableOrgans_;
    std::vector<std::string> donatedOrgans_;
    std::string medicalRecordNumber_;
    std::string emergencyContact_;
    std::string emergencyContactPhone_;
    std::chrono::system_clock::time_point lastMedicalCheckup_;
    std::string doctorId_;
    bool consentGiven_;
    std::chrono::system_clock::time_point consentDate_;
    std::vector<std::string> medicalConditions_;
    std::vector<std::string> medications_;
    double weight_; // in kg
    double height_; // in cm

public:

    // Constructors
    Donor() : Person(), donationType_(DonationType::LIVING), status_(Status::REGISTERED),
              consentGiven_(false), weight_(0.0), height_(0.0) {
        consentDate_ = Utils::DateUtils::now();
    }

    Donor(const std::string& firstName, const std::string& lastName,
          const std::string& email, const std::string& phone,
          const std::string& bloodGroup, const std::chrono::system_clock::time_point& birthDate,
          DonationType donationType = DonationType::LIVING)
        : Person(firstName, lastName, email, phone, bloodGroup, birthDate),
          donationType_(donationType), status_(Status::REGISTERED),
          consentGiven_(false), weight_(0.0), height_(0.0) {
        consentDate_ = Utils::DateUtils::now();
    }

    // Getters
    DonationType getDonationType() const { return donationType_; }
    Status getStatus() const { return status_; }
    const std::vector<std::string>& getAvailableOrgans() const { return availableOrgans_; }
    const std::vector<std::string>& getDonatedOrgans() const { return donatedOrgans_; }
    const std::string& getMedicalRecordNumber() const { return medicalRecordNumber_; }
    const std::string& getEmergencyContact() const { return emergencyContact_; }
    const std::string& getEmergencyContactPhone() const { return emergencyContactPhone_; }
    std::chrono::system_clock::time_point getLastMedicalCheckup() const { return lastMedicalCheckup_; }
    const std::string& getDoctorId() const { return doctorId_; }
    bool hasConsentGiven() const { return consentGiven_; }
    std::chrono::system_clock::time_point getConsentDate() const { return consentDate_; }
    const std::vector<std::string>& getMedicalConditions() const { return medicalConditions_; }
    const std::vector<std::string>& getMedications() const { return medications_; }
    double getWeight() const { return weight_; }
    double getHeight() const { return height_; }

    // Setters
    void setDonationType(DonationType type) { donationType_ = type; }
    void setStatus(Status status) { status_ = status; }
    void setMedicalRecordNumber(const std::string& mrn) { medicalRecordNumber_ = mrn; }
    void setEmergencyContact(const std::string& contact, const std::string& phone) { 
        emergencyContact_ = contact; 
        emergencyContactPhone_ = phone; 
    }
    void setLastMedicalCheckup(const std::chrono::system_clock::time_point& date) { lastMedicalCheckup_ = date; }
    void setDoctorId(const std::string& doctorId) { doctorId_ = doctorId; }

    void setConsentGiven(bool consent) { 
        consentGiven_ = consent; 
        if (consent) consentDate_ = Utils::DateUtils::now(); 
    }
    void setWeight(double weight) { weight_ = weight; }
    void setHeight(double height) { height_ = height; }

    // Organ management methods
    void addAvailableOrgan(const std::string& organType) {
        if (!isOrganAvailable(organType)) {
            availableOrgans_.push_back(organType);
        }
    }

    void removeAvailableOrgan(const std::string& organType) {
        auto it = std::find(availableOrgans_.begin(), availableOrgans_.end(), organType);
        if (it != availableOrgans_.end()) {
            availableOrgans_.erase(it);
        }
    }

    bool isOrganAvailable(const std::string& organType) const {
        return std::find(availableOrgans_.begin(), availableOrgans_.end(), organType) != availableOrgans_.end();
    }

    void addDonatedOrgan(const std::string& organType) {
        donatedOrgans_.push_back(organType);
    }

    // Medical condition management
    void addMedicalCondition(const std::string& condition) {
        medicalConditions_.push_back(condition);
    }

    void removeMedicalCondition(const std::string& condition) {
        auto it = std::find(medicalConditions_.begin(), medicalConditions_.end(), condition);
        if (it != medicalConditions_.end()) {
            medicalConditions_.erase(it);
        }
    }

    void addMedication(const std::string& medication) {
        medications_.push_back(medication);
    }

    void removeMedication(const std::string& medication) {
        auto it = std::find(medications_.begin(), medications_.end(), medication);
        if (it != medications_.end()) {
            medications_.erase(it);
        }
    }

    // Validation
    bool validate() const override {
        return Person::validate() &&
               !medicalRecordNumber_.empty() &&
               Utils::Validator::isValidMedicalRecordNumber(medicalRecordNumber_) &&
               consentGiven_ &&
               Utils::Validator::isValidName(emergencyContact_) &&
               Utils::Validator::isValidPhone(emergencyContactPhone_) &&
               weight_ > 0.0 && weight_ < 500.0 &&
               height_ > 0.0 && height_ < 300.0;
    }

    // Utility methods
    bool isEligibleForDonation() const {
        return status_ == Status::ACTIVE && 
               consentGiven_ && 
               !availableOrgans_.empty() &&
               validate();
    }


    bool needsMedicalUpdate() const {
        auto now = Utils::DateUtils::now();
        auto duration = now - lastMedicalCheckup_;
        auto hours = std::chrono::duration_cast<std::chrono::hours>(duration).count();
        auto daysSinceLastCheckup = hours / 24;
        return daysSinceLastCheckup > 365; // 1 year
    }

    std::string getDonationTypeString() const {
        switch (donationType_) {
            case DonationType::LIVING: return "Living Donor";
            case DonationType::DECEASED: return "Deceased Donor";
            case DonationType::DONATION_AFTER_BRAIN_DEATH: return "DBD Donor";
            case DonationType::DONATION_AFTER_CIRCULATORY_DEATH: return "DCD Donor";
            default: return "Unknown";
        }
    }

    std::string getStatusString() const {
        switch (status_) {
            case Status::REGISTERED: return "Registered";
            case Status::ACTIVE: return "Active";
            case Status::SUSPENDED: return "Suspended";
            case Status::EXPIRED: return "Expired";
            case Status::DECEASED: return "Deceased";
            case Status::WITHDRAWN: return "Withdrawn";
            default: return "Unknown";
        }
    }

    double calculateBMI() const {
        if (height_ <= 0.0) return 0.0;
        double heightInMeters = height_ / 100.0;
        return weight_ / (heightInMeters * heightInMeters);
    }


    std::string toString() const {
        std::stringstream ss;
        ss << "Donor[" << Person::toString() 
           << ", Donation Type: " << getDonationTypeString()
           << ", Status: " << getStatusString()
           << ", Available Organs: " << availableOrgans_.size()
           << ", BMI: " << std::fixed << std::setprecision(1) << calculateBMI()
           << ", Eligible: " << (isEligibleForDonation() ? "Yes" : "No") << "]";
        return ss.str();
    }
};

} // namespace Models
} // namespace OrganTransplantSystem

