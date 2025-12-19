#include "services/matching_engine.h"
#include "utils/date_utils.h"
#include <cmath>
#include <algorithm>
#include <sstream>
#include <iomanip>

namespace OrganTransplantSystem {
namespace Services {

// Compatibility Matrix Implementation
bool CompatibilityMatrix::isBloodGroupCompatible(const std::string& donorBloodGroup, const std::string& recipientBloodGroup) {
    // Universal donor (O-) can donate to anyone
    if (donorBloodGroup == "O-") return true;
    
    // Same blood group compatibility
    if (donorBloodGroup == recipientBloodGroup) return true;
    
    // Cross compatibility rules
    std::map<std::string, std::vector<std::string>> compatibilityMap = {
        {"O+", {"O+", "A+", "B+", "AB+"}},
        {"A+", {"A+", "AB+"}},
        {"B+", {"B+", "AB+"}},
        {"AB+", {"AB+"}},
        {"A-", {"A+", "A-", "AB+", "AB-"}},
        {"B-", {"B+", "B-", "AB+", "AB-"}},
        {"AB-", {"AB+", "AB-"}}
    };
    
    auto it = compatibilityMap.find(donorBloodGroup);
    if (it != compatibilityMap.end()) {
        return std::find(it->second.begin(), it->second.end(), recipientBloodGroup) != it->second.end();
    }
    
    return false;
}

double CompatibilityMatrix::getCompatibilityScore(const std::string& donorBloodGroup, const std::string& recipientBloodGroup) {
    if (donorBloodGroup == recipientBloodGroup) {
        return 1.0; // Perfect match
    } else if (isBloodGroupCompatible(donorBloodGroup, recipientBloodGroup)) {
        return 0.8; // Compatible but not perfect
    }
    return 0.0; // Not compatible
}

std::vector<std::string> CompatibilityMatrix::getCompatibleBloodGroups(const std::string& bloodGroup) {
    std::vector<std::string> compatible;
    
    // O- can donate to everyone
    if (bloodGroup == "O-") {
        return {"O-", "O+", "A-", "A+", "B-", "B+", "AB-", "AB+"};
    }
    
    // Same blood group
    compatible.push_back(bloodGroup);
    
    // Add compatible blood groups based on the mapping above
    // This is a simplified version - in practice would be more comprehensive
    return compatible;
}

// MatchingEngine Implementation
MatchingEngine::MatchingEngine() 
    : logger_(std::make_unique<Core::Logger>()), config_(std::make_unique<Core::Configuration>()),
      identityService_(nullptr), organInventoryService_(nullptr) {
    loadConfiguration();
    initializeCompatibilityMatrices();
    logger_->info("MatchingEngine initialized");
}

MatchingEngine::MatchingEngine(std::unique_ptr<Core::Configuration> config)
    : logger_(std::make_unique<Core::Logger>()), config_(std::move(config)),
      identityService_(nullptr), organInventoryService_(nullptr) {
    loadConfiguration();
    initializeCompatibilityMatrices();
    logger_->info("MatchingEngine initialized with custom configuration");
}

MatchingResult MatchingEngine::findBestMatch(const std::string& organId) {
    MatchingResult result;
    
    try {
        // Get organ details
        auto organ = organInventoryService_->getOrgan(organId);
        if (!organ) {
            result.reason = "Organ not found";
            return result;
        }
        
        if (organ->getStatus() != Models::Organ::Status::AVAILABLE) {
            result.reason = "Organ not available for matching";
            return result;
        }
        
        // Get all active recipients waiting for this organ type
        std::vector<std::string> allRecipients = getAllActiveRecipients();
        std::vector<MatchingScore> scores;
        
        for (const auto& recipientId : allRecipients) {
            auto recipient = identityService_->getRecipient(recipientId);
            if (!recipient) continue;
            
            // Check if recipient needs this organ type
            if (recipient->getRequiredOrganType() == organ->getOrganType() ||
                recipient->getRequiredOrganType() == "ANY") {
                
                // Perform detailed compatibility check
                if (checkBasicCompatibility(recipientId, organId)) {
                    MatchingScore score = calculateDetailedScore(recipientId, organId);
                    score.recipientId = recipientId;
                    score.organId = organId;
                    scores.push_back(score);
                }
            }
        }
        
        if (scores.empty()) {
            result.reason = "No compatible recipients found";
            return result;
        }
        
        // Sort by score (highest first)
        std::sort(scores.begin(), scores.end(), std::greater<MatchingScore>());
        
        // Take the best match
        auto bestScore = scores[0];
        result.success = true;
        result.recipientId = bestScore.recipientId;
        result.organId = bestScore.organId;
        result.score = bestScore;
        
        // Add alternative candidates
        for (size_t i = 1; i < std::min(scores.size(), static_cast<size_t>(5)); ++i) {
            result.alternativeRecipients.push_back(scores[i].recipientId);
        }
        
        logger_->info("Best match found: Organ " + organId + " -> Recipient " + result.recipientId + 
                     " (Score: " + std::to_string(bestScore.totalScore) + ")");
        
    } catch (const std::exception& e) {
        logger_->error("Exception during matching: " + std::string(e.what()));
        result.reason = "Matching failed: " + std::string(e.what());
    }
    
    return result;
}

MatchingScore MatchingEngine::calculateDetailedScore(const std::string& recipientId, const std::string& organId) {
    MatchingScore score;
    
    try {
        auto recipient = identityService_->getRecipient(recipientId);
        auto organ = organInventoryService_->getOrgan(organId);
        
        if (!recipient || !organ) {
            return score;
        }
        
        // Calculate individual scores
        score.urgencyScore = calculateUrgencyScore(*recipient);
        score.waitingTimeScore = calculateWaitingTimeScore(*recipient);
        score.compatibilityScore = calculateCompatibilityScore(*recipient, *organ);
        score.distanceScore = calculateDistanceScore(recipientId, organId);
        score.medicalScore = calculateMedicalScore(*recipient, *organ);
        score.qualityScore = calculateQualityScore(*organ);
        
        // Calculate total score with weights
        score.totalScore = (score.urgencyScore * urgencyWeight_) +
                          (score.waitingTimeScore * waitingTimeWeight_) +
                          (score.compatibilityScore * compatibilityWeight_) +
                          (score.distanceScore * distanceWeight_) +
                          (score.medicalScore * medicalWeight_) +
                          (score.qualityScore * qualityWeight_);
        
    } catch (const std::exception& e) {
        logger_->error("Exception calculating score: " + std::string(e.what()));
    }
    
    return score;
}

double MatchingEngine::calculateUrgencyScore(const Models::Recipient& recipient) {
    Models::Recipient::UrgencyLevel urgency = recipient.getUrgencyLevel();
    
    switch (urgency) {
        case Models::Recipient::UrgencyLevel::CRITICAL:
            return 1.0;
        case Models::Recipient::UrgencyLevel::HIGH:
            return 0.8;
        case Models::Recipient::UrgencyLevel::MEDIUM:
            return 0.5;
        case Models::Recipient::UrgencyLevel::LOW:
            return 0.2;
        default:
            return 0.0;
    }
}

double MatchingEngine::calculateWaitingTimeScore(const Models::Recipient& recipient) {
    auto registrationTime = recipient.getRegistrationDate();
    auto currentTime = Utils::DateUtils::getCurrentTimestamp();
    int daysWaiting = Utils::DateUtils::getTimeDifferenceDays(registrationTime, currentTime);
    
    // Normalize waiting time (0-1 scale, longer waiting = higher score)
    double maxWaitingDays = 365; // 1 year
    return std::min(static_cast<double>(daysWaiting) / maxWaitingDays, 1.0);
}

double MatchingEngine::calculateCompatibilityScore(const Models::Recipient& recipient, const Models::Organ& organ) {
    return CompatibilityMatrix::getCompatibilityScore(organ.getBloodGroup(), recipient.getBloodGroup());
}

double MatchingEngine::calculateDistanceScore(const std::string& recipientId, const std::string& organId) {
    double distance = calculateDistance(recipientId, organId);
    
    // Normalize distance (0-1 scale, shorter distance = higher score)
    if (distance <= 50) {
        return 1.0; // Very close
    } else if (distance <= 100) {
        return 0.8; // Close
    } else if (distance <= 250) {
        return 0.6; // Medium distance
    } else if (distance <= 500) {
        return 0.4; // Far
    } else {
        return 0.2; // Very far
    }
}

double MatchingEngine::calculateMedicalScore(const Models::Recipient& recipient, const Models::Organ& organ) {
    // This would be based on medical compatibility factors
    // For now, return a base score
    return 0.7;
}

double MatchingEngine::calculateQualityScore(const Models::Organ& organ) {
    switch (organ.getQuality()) {
        case Models::Organ::Quality::EXCELLENT:
            return 1.0;
        case Models::Organ::Quality::GOOD:
            return 0.8;
        case Models::Organ::Quality::FAIR:
            return 0.6;
        case Models::Organ::Quality::POOR:
            return 0.4;
        default:
            return 0.0;
    }
}

double MatchingEngine::calculateDistance(const std::string& recipientId, const std::string& organId) {
    auto recipient = identityService_->getRecipient(recipientId);
    auto organ = organInventoryService_->getOrgan(organId);
    
    if (!recipient || !organ) {
        return 1000.0; // Default distance if data unavailable
    }
    
    // Get hospital coordinates (simplified calculation)
    auto recipientHospital = identityService_->getHospital(recipient->getHospitalId());
    auto organHospital = identityService_->getHospital(organ->getHospitalId());
    
    if (!recipientHospital || !organHospital) {
        return 100.0; // Default distance
    }
    
    // Calculate Euclidean distance (simplified)
    double lat1 = recipientHospital->getLatitude();
    double lon1 = recipientHospital->getLongitude();
    double lat2 = organHospital->getLatitude();
    double lon2 = organHospital->getLongitude();
    
    double distanceKm = std::sqrt(std::pow(lat2 - lat1, 2) + std::pow(lon2 - lon1, 2)) * 111; // Rough conversion
    
    return distanceKm;
}

bool MatchingEngine::checkBasicCompatibility(const std::string& recipientId, const std::string& organId) {
    auto recipient = identityService_->getRecipient(recipientId);
    auto organ = organInventoryService_->getOrgan(organId);
    
    if (!recipient || !organ) {
        return false;
    }
    
    // Blood group compatibility
    if (!checkABOCompatibility(recipientId, organId)) {
        return false;
    }
    
    // Organ type compatibility
    if (!checkOrganTypeCompatibility(recipientId, organId)) {
        return false;
    }
    
    // Size compatibility (simplified)
    if (!checkSizeCompatibility(recipientId, organId)) {
        return false;
    }
    
    return true;
}

bool MatchingEngine::checkABOCompatibility(const std::string& recipientId, const std::string& organId) {
    auto recipient = identityService_->getRecipient(recipientId);
    auto organ = organInventoryService_->getOrgan(organId);
    
    if (!recipient || !organ) {
        return false;
    }
    
    return CompatibilityMatrix::isBloodGroupCompatible(organ->getBloodGroup(), recipient->getBloodGroup());
}

bool MatchingEngine::checkOrganTypeCompatibility(const std::string& recipientId, const std::string& organId) {
    auto recipient = identityService_->getRecipient(recipientId);
    auto organ = organInventoryService_->getOrgan(organId);
    
    if (!recipient || !organ) {
        return false;
    }
    
    std::string requiredType = recipient->getRequiredOrganType();
    Models::Organ::OrganType organType = organ->getOrganType();
    
    // Check if organ type matches required type or if "ANY" is acceptable
    return (requiredType == "ANY") || 
           (Models::Organ::organTypeToString(organType) == requiredType);
}

bool MatchingEngine::checkSizeCompatibility(const std::string& recipientId, const std::string& organId) {
    // Simplified size compatibility check
    // In reality, this would involve more complex medical measurements
    return true;
}

void MatchingEngine::loadConfiguration() {
    urgencyWeight_ = config_->getDouble("matching.urgency_weight", 0.4);
    waitingTimeWeight_ = config_->getDouble("matching.waiting_time_weight", 0.3);
    compatibilityWeight_ = config_->getDouble("matching.compatibility_weight", 0.2);
    distanceWeight_ = config_->getDouble("matching.distance_weight", 0.05);
    medicalWeight_ = config_->getDouble("matching.medical_weight", 0.04);
    qualityWeight_ = config_->getDouble("matching.quality_weight", 0.01);
    
    maxDistanceKm_ = config_->getInt("matching.max_distance", 500);
    maxMatchingCandidates_ = config_->getInt("matching.max_candidates", 100);
}

void MatchingEngine::initializeCompatibilityMatrices() {
    // Initialize blood group compatibility matrix
    bloodGroupCompatibility_["O-"] = {"O-", "O+", "A-", "A+", "B-", "B+", "AB-", "AB+"};
    bloodGroupCompatibility_["O+"] = {"O+", "A+", "B+", "AB+"};
    bloodGroupCompatibility_["A-"] = {"A-", "A+", "AB-", "AB+"};
    bloodGroupCompatibility_["A+"] = {"A+", "AB+"};
    bloodGroupCompatibility_["B-"] = {"B-", "B+", "AB-", "AB+"};
    bloodGroupCompatibility_["B+"] = {"B+", "AB+"};
    bloodGroupCompatibility_["AB-"] = {"AB-", "AB+"};
    bloodGroupCompatibility_["AB+"] = {"AB+"};
    
    // Initialize organ type compatibility
    // This would be expanded based on medical requirements
}

std::vector<std::string> MatchingEngine::getAllActiveRecipients() const {
    std::vector<std::string> recipients;
    
    if (identityService_) {
        auto allRecipientIds = identityService_->getAllRecipientIds();
        
        for (const auto& recipientId : allRecipientIds) {
            auto recipient = identityService_->getRecipient(recipientId);
            if (recipient && recipient->isActiveOnWaitingList()) {
                recipients.push_back(recipientId);
            }
        }
    }
    
    return recipients;
}

void MatchingEngine::setIdentityService(IdentityService* service) {
    identityService_ = service;
}

void MatchingEngine::setOrganInventoryService(OrganInventoryService* service) {
    organInventoryService_ = service;
}

} // namespace Services
} // namespace OrganTransplantSystem

