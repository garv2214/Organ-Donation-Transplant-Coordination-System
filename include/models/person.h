#pragma once

#include <string>
#include <memory>
#include <chrono>
#include "utils/uuid_generator.h"
#include "utils/date_utils.h"
#include "utils/validator.h"

namespace OrganTransplantSystem {
namespace Models {

/**
 * @brief Base class for all persons in the system
 * Provides common attributes and behaviors for donors, recipients, and doctors
 */
class Person {
protected:
    std::string id_;
    std::string firstName_;
    std::string lastName_;
    std::string email_;
    std::string phone_;
    std::string address_;
    std::string bloodGroup_;
    std::chrono::system_clock::time_point birthDate_;
    std::chrono::system_clock::time_point registrationDate_;
    bool isActive_;

public:

    // Constructors
    Person() : isActive_(true) {
        registrationDate_ = Utils::DateUtils::now();
    }

    Person(const std::string& firstName, const std::string& lastName, 
           const std::string& email, const std::string& phone,
           const std::string& bloodGroup, const std::chrono::system_clock::time_point& birthDate)
        : firstName_(firstName), lastName_(lastName), email_(email), phone_(phone),
          bloodGroup_(bloodGroup), birthDate_(birthDate), isActive_(true) {
        id_ = Utils::UUIDGenerator::generateEntityID("PER");
        registrationDate_ = Utils::DateUtils::now();
    }

    // Virtual destructor for proper polymorphism
    virtual ~Person() = default;

    // Getters
    const std::string& getId() const { return id_; }
    const std::string& getFirstName() const { return firstName_; }
    const std::string& getLastName() const { return lastName_; }
    const std::string& getFullName() const { return firstName_ + " " + lastName_; }
    const std::string& getEmail() const { return email_; }
    const std::string& getPhone() const { return phone_; }
    const std::string& getAddress() const { return address_; }
    const std::string& getBloodGroup() const { return bloodGroup_; }
    std::chrono::system_clock::time_point getBirthDate() const { return birthDate_; }
    std::chrono::system_clock::time_point getRegistrationDate() const { return registrationDate_; }
    bool isActive() const { return isActive_; }

    // Setters
    void setId(const std::string& id) { id_ = id; }
    void setFirstName(const std::string& firstName) { firstName_ = firstName; }
    void setLastName(const std::string& lastName) { lastName_ = lastName; }
    void setEmail(const std::string& email) { email_ = email; }
    void setPhone(const std::string& phone) { phone_ = phone; }
    void setAddress(const std::string& address) { address_ = address; }
    void setBloodGroup(const std::string& bloodGroup) { bloodGroup_ = bloodGroup; }
    void setBirthDate(const std::chrono::system_clock::time_point& birthDate) { birthDate_ = birthDate; }
    void setActive(bool active) { isActive_ = active; }


    // Validation methods
    virtual bool validate() const {
        return Utils::Validator::isValidName(firstName_) &&
               Utils::Validator::isValidName(lastName_) &&
               Utils::Validator::isValidEmail(email_) &&
               Utils::Validator::isValidPhone(phone_) &&
               Utils::Validator::isValidBloodGroup(bloodGroup_) &&
               Utils::Validator::isValidAge(Utils::DateUtils::calculateAge(birthDate_));
    }


    // Utility methods
    int getAge() const {
        return Utils::DateUtils::calculateAge(birthDate_);
    }

    int getRegistrationDays() const {
        return Utils::DateUtils::calculateWaitingDays(registrationDate_);
    }

    std::string toString() const {
        std::stringstream ss;
        ss << "Person[ID: " << id_ 
           << ", Name: " << getFullName()
           << ", Email: " << email_
           << ", Phone: " << phone_
           << ", Blood Group: " << bloodGroup_
           << ", Age: " << getAge()
           << ", Active: " << (isActive_ ? "Yes" : "No") << "]";
        return ss.str();
    }

    // Comparison operators
    bool operator==(const Person& other) const {
        return id_ == other.id_;
    }

    bool operator!=(const Person& other) const {
        return !(*this == other);
    }
};

} // namespace Models
} // namespace OrganTransplantSystem

