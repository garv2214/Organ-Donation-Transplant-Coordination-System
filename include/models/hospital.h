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
 * @brief Represents a hospital in the system
 * Manages hospital information, doctors, and transplant capabilities
 */
class Hospital {
public:
    enum class HospitalType {
        GENERAL,         // General hospital with basic transplant capabilities
        SPECIALIZED,     // Specialized transplant center
        RESEARCH,        // Research hospital
        EMERGENCY        // Emergency/transplant hospital
    };

    enum class Status {
        ACTIVE,          // Fully operational
        MAINTENANCE,     // Under maintenance
        SUSPENDED,       // Temporarily suspended
        CLOSED           // Permanently closed
    };

    enum class TransplantCapability {
        NONE,            // No transplant capability
        BASIC,           // Basic transplant procedures
        ADVANCED,        // Advanced transplant procedures
        EXPERT           // Expert-level transplant procedures
    };

private:
    std::string id_;
    std::string name_;
    std::string address_;
    std::string city_;
    std::string state_;
    std::string zipCode_;
    std::string country_;
    std::string phone_;
    std::string email_;
    std::string website_;
    HospitalType type_;
    Status status_;
    TransplantCapability transplantCapability_;
    std::vector<std::string> organTypesHandled_;
    std::vector<std::string> doctorIds_;
    std::vector<std::string> departments_;
    int bedCount_;
    int transplantRooms_;
    std::string licenseNumber_;
    std::chrono::system_clock::time_point licenseExpiry_;
    std::chrono::system_clock::time_point registrationDate_;
    bool isAccredited_;
    double latitude_;
    double longitude_;
    std::vector<std::string> certifications_;
    int capacity_; // Maximum patients per day
    double rating_; // Hospital rating (0-5)

public:

    // Constructors
    Hospital() : type_(HospitalType::GENERAL), status_(Status::ACTIVE),
                 transplantCapability_(TransplantCapability::BASIC),
                 bedCount_(0), transplantRooms_(0), isAccredited_(false),
                 latitude_(0.0), longitude_(0.0), capacity_(0), rating_(0.0) {
        id_ = Utils::UUIDGenerator::generateEntityID("HOS");
        registrationDate_ = Utils::DateUtils::now();
    }

    Hospital(const std::string& name, const std::string& address, const std::string& city,
             const std::string& phone, const std::string& email)
        : name_(name), address_(address), city_(city), phone_(phone), email_(email),
          type_(HospitalType::GENERAL), status_(Status::ACTIVE),
          transplantCapability_(TransplantCapability::BASIC),
          bedCount_(0), transplantRooms_(0), isAccredited_(false),
          latitude_(0.0), longitude_(0.0), capacity_(0), rating_(0.0) {
        id_ = Utils::UUIDGenerator::generateEntityID("HOS");
        registrationDate_ = Utils::DateUtils::now();
    }

    // Getters
    const std::string& getId() const { return id_; }
    const std::string& getName() const { return name_; }
    const std::string& getAddress() const { return address_; }
    const std::string& getCity() const { return city_; }
    const std::string& getState() const { return state_; }
    const std::string& getZipCode() const { return zipCode_; }
    const std::string& getCountry() const { return country_; }
    const std::string& getPhone() const { return phone_; }
    const std::string& getEmail() const { return email_; }
    const std::string& getWebsite() const { return website_; }
    HospitalType getType() const { return type_; }
    Status getStatus() const { return status_; }
    TransplantCapability getTransplantCapability() const { return transplantCapability_; }
    const std::vector<std::string>& getOrganTypesHandled() const { return organTypesHandled_; }
    const std::vector<std::string>& getDoctorIds() const { return doctorIds_; }
    const std::vector<std::string>& getDepartments() const { return departments_; }
    int getBedCount() const { return bedCount_; }
    int getTransplantRooms() const { return transplantRooms_; }
    const std::string& getLicenseNumber() const { return licenseNumber_; }
    std::chrono::system_clock::time_point getLicenseExpiry() const { return licenseExpiry_; }
    std::chrono::system_clock::time_point getRegistrationDate() const { return registrationDate_; }
    bool isAccredited() const { return isAccredited_; }
    double getLatitude() const { return latitude_; }
    double getLongitude() const { return longitude_; }
    const std::vector<std::string>& getCertifications() const { return certifications_; }
    int getCapacity() const { return capacity_; }
    double getRating() const { return rating_; }

    // Setters
    void setId(const std::string& id) { id_ = id; }
    void setName(const std::string& name) { name_ = name; }
    void setAddress(const std::string& address) { address_ = address; }
    void setCity(const std::string& city) { city_ = city; }
    void setState(const std::string& state) { state_ = state; }
    void setZipCode(const std::string& zip) { zipCode_ = zip; }
    void setCountry(const std::string& country) { country_ = country; }
    void setPhone(const std::string& phone) { phone_ = phone; }
    void setEmail(const std::string& email) { email_ = email; }
    void setWebsite(const std::string& website) { website_ = website; }
    void setType(HospitalType type) { type_ = type; }
    void setStatus(Status status) { status_ = status; }
    void setTransplantCapability(TransplantCapability capability) { transplantCapability_ = capability; }
    void setBedCount(int count) { bedCount_ = count; }
    void setTransplantRooms(int count) { transplantRooms_ = count; }
    void setLicenseNumber(const std::string& license) { licenseNumber_ = license; }
    void setLicenseExpiry(const std::chrono::system_clock::time_point& expiry) { licenseExpiry_ = expiry; }
    void setAccredited(bool accredited) { isAccredited_ = accredited; }
    void setLatitude(double lat) { latitude_ = lat; }
    void setLongitude(double lon) { longitude_ = lon; }
    void setCapacity(int cap) { capacity_ = cap; }
    void setRating(double rating) { rating_ = rating; }

    // Organ type management
    void addOrganTypeHandled(const std::string& organType) {
        if (Utils::Validator::isValidOrganType(organType) && 
            !isOrganTypeHandled(organType)) {
            organTypesHandled_.push_back(organType);
        }
    }

    void removeOrganTypeHandled(const std::string& organType) {
        auto it = std::find(organTypesHandled_.begin(), organTypesHandled_.end(), organType);
        if (it != organTypesHandled_.end()) {
            organTypesHandled_.erase(it);
        }
    }

    bool isOrganTypeHandled(const std::string& organType) const {
        return std::find(organTypesHandled_.begin(), organTypesHandled_.end(), organType) != organTypesHandled_.end();
    }

    // Doctor management
    void addDoctor(const std::string& doctorId) {
        if (!isDoctorAssigned(doctorId)) {
            doctorIds_.push_back(doctorId);
        }
    }

    void removeDoctor(const std::string& doctorId) {
        auto it = std::find(doctorIds_.begin(), doctorIds_.end(), doctorId);
        if (it != doctorIds_.end()) {
            doctorIds_.erase(it);
        }
    }

    bool isDoctorAssigned(const std::string& doctorId) const {
        return std::find(doctorIds_.begin(), doctorIds_.end(), doctorId) != doctorIds_.end();
    }

    // Department management
    void addDepartment(const std::string& department) {
        if (!isDepartmentExists(department)) {
            departments_.push_back(department);
        }
    }

    void removeDepartment(const std::string& department) {
        auto it = std::find(departments_.begin(), departments_.end(), department);
        if (it != departments_.end()) {
            departments_.erase(it);
        }
    }

    bool isDepartmentExists(const std::string& department) const {
        return std::find(departments_.begin(), departments_.end(), department) != departments_.end();
    }

    // Certification management
    void addCertification(const std::string& certification) {
        if (!hasCertification(certification)) {
            certifications_.push_back(certification);
        }
    }

    void removeCertification(const std::string& certification) {
        auto it = std::find(certifications_.begin(), certifications_.end(), certification);
        if (it != certifications_.end()) {
            certifications_.erase(it);
        }
    }

    bool hasCertification(const std::string& certification) const {
        return std::find(certifications_.begin(), certifications_.end(), certification) != certifications_.end();
    }

    // Validation
    bool validate() const {
        return !name_.empty() &&
               Utils::Validator::isValidName(name_) &&
               !address_.empty() &&
               !city_.empty() &&
               Utils::Validator::isValidPhone(phone_) &&
               Utils::Validator::isValidEmail(email_) &&
               Utils::Validator::isValidHospitalId(id_) &&
               (isAccredited_ || licenseNumber_.empty());
    }

    // Utility methods
    bool isActive() const {
        return status_ == Status::ACTIVE;
    }

    bool canPerformTransplant() const {
        return transplantCapability_ != TransplantCapability::NONE && isActive();
    }

    bool canHandleOrgan(const std::string& organType) const {
        return isOrganTypeHandled(organType) && canPerformTransplant();
    }


    bool hasValidLicense() const {
        auto now = Utils::DateUtils::now();
        return licenseExpiry_ > now;
    }

    int getDoctorCount() const {
        return static_cast<int>(doctorIds_.size());
    }

    int getOrganTypesCount() const {
        return static_cast<int>(organTypesHandled_.size());
    }

    std::string getFullAddress() const {
        std::stringstream address;
        address << address_;
        if (!city_.empty()) address << ", " << city_;
        if (!state_.empty()) address << ", " << state_;
        if (!zipCode_.empty()) address << " " << zipCode_;
        if (!country_.empty()) address << ", " << country_;
        return address.str();
    }

    double calculateDistance(double otherLat, double otherLon) const {
        // Simple distance calculation (Euclidean for simplicity)
        double latDiff = latitude_ - otherLat;
        double lonDiff = longitude_ - otherLon;
        return std::sqrt(latDiff * latDiff + lonDiff * lonDiff) * 111; // Approximate km
    }

    std::string getTypeString() const {
        switch (type_) {
            case HospitalType::GENERAL: return "General Hospital";
            case HospitalType::SPECIALIZED: return "Specialized Transplant Center";
            case HospitalType::RESEARCH: return "Research Hospital";
            case HospitalType::EMERGENCY: return "Emergency Hospital";
            default: return "Unknown";
        }
    }

    std::string getStatusString() const {
        switch (status_) {
            case Status::ACTIVE: return "Active";
            case Status::MAINTENANCE: return "Maintenance";
            case Status::SUSPENDED: return "Suspended";
            case Status::CLOSED: return "Closed";
            default: return "Unknown";
        }
    }

    std::string getCapabilityString() const {
        switch (transplantCapability_) {
            case TransplantCapability::NONE: return "None";
            case TransplantCapability::BASIC: return "Basic";
            case TransplantCapability::ADVANCED: return "Advanced";
            case TransplantCapability::EXPERT: return "Expert";
            default: return "Unknown";
        }
    }

    std::string toString() const {
        std::stringstream ss;
        ss << "Hospital[ID: " << id_ 
           << ", Name: " << name_
           << ", Type: " << getTypeString()
           << ", Status: " << getStatusString()
           << ", Capability: " << getCapabilityString()
           << ", Organs Handled: " << getOrganTypesCount()
           << ", Doctors: " << getDoctorCount()
           << ", Rating: " << std::fixed << std::setprecision(1) << rating_
           << ", Active: " << (isActive() ? "Yes" : "No") << "]";
        return ss.str();
    }

    // Comparison operators
    bool operator==(const Hospital& other) const {
        return id_ == other.id_;
    }

    bool operator!=(const Hospital& other) const {
        return !(*this == other);
    }
};

} // namespace Models
} // namespace OrganTransplantSystem

