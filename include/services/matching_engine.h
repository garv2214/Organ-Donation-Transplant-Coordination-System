#pragma once

#include <string>
#include <vector>
#include <memory>
#include <queue>
#include <map>
#include <unordered_map>
#include <functional>
#include "models/organ.h"
#include "models/recipient.h"
#include "models/hospital.h"
#include "services/identity_service.h"
#include "services/organ_inventory_service.h"
#include "core/logger.h"
#include "core/configuration.h"

namespace OrganTransplantSystem {
namespace Services {

/**
 * @brief Matching Score Structure
 * Contains detailed scoring information for organ-recipient matching
 */
struct MatchingScore {
    double totalScore;
    double urgencyScore;
    double waitingTimeScore;
    double compatibilityScore;
    double distanceScore;
    double medicalScore;
    double qualityScore;
    
    std::string recipientId;
    std::string organId;
    
    MatchingScore() : totalScore(0), urgencyScore(0), waitingTimeScore(0), 
                     compatibilityScore(0), distanceScore(0), medicalScore(0), 
                     qualityScore(0) {}
    
    bool operator<(const MatchingScore& other) const {
        return totalScore < other.totalScore; // For max-heap
    }
};

/**
 * @brief Matching Result Structure
 * Contains the result of a matching operation
 */
struct MatchingResult {
    bool success;
    std::string recipientId;
    std::string organId;
    MatchingScore score;
    std::string reason;
    std::vector<std::string> alternativeRecipients;
    
    MatchingResult() : success(false) {}
};

/**
 * @brief Compatibility Matrix
 * Maps blood groups and organ types for compatibility checking
 */
class CompatibilityMatrix {
public:
    static bool isBloodGroupCompatible(const std::string& donorBloodGroup, const std::string& recipientBloodGroup);
    static bool isOrganTypeCompatible(Models::Organ::OrganType organType, const std::string& organRequired);
    static double getCompatibilityScore(const std::string& donorBloodGroup, const std::string& recipientBloodGroup);
    static std::vector<std::string> getCompatibleBloodGroups(const std::string& bloodGroup);
};

/**
 * @brief Matching & Allocation Engine
 * Handles intelligent organ-recipient matching with multiple criteria
 */
class MatchingEngine {
private:

    std::unique_ptr<Core::Logger> logger_;
    std::unique_ptr<Core::Configuration> config_;
    
    // References to other services
    IdentityService* identityService_;
    OrganInventoryService* organInventoryService_;
    
    // Scoring weights from configuration
    double urgencyWeight_;
    double waitingTimeWeight_;
    double compatibilityWeight_;
    double distanceWeight_;
    double medicalWeight_;
    double qualityWeight_;
    
    // Matching constraints
    int maxDistanceKm_;
    int maxMatchingCandidates_;
    
    // Priority queue for matching results
    std::priority_queue<MatchingScore> matchingQueue_;
    
    // Cached compatibility matrices
    std::map<std::string, std::vector<std::string>> bloodGroupCompatibility_;
    std::map<Models::Organ::OrganType, std::vector<std::string>> organTypeCompatibility_;

public:
    MatchingEngine();

    explicit MatchingEngine(std::unique_ptr<Core::Configuration> config);
    ~MatchingEngine() = default;

    // Core Matching Operations
    MatchingResult findBestMatch(const std::string& organId);
    std::vector<MatchingResult> findMultipleMatches(const std::string& organId, int maxResults = 5);
    MatchingResult findMatchForRecipient(const std::string& recipientId);
    std::vector<MatchingResult> findMatchesForRecipient(const std::string& recipientId, int maxResults = 3);
    
    // Batch Matching Operations
    std::vector<MatchingResult> performBatchMatching();
    std::vector<MatchingResult> performEmergencyMatching();
    std::vector<MatchingResult> findMatchesForOrganType(Models::Organ::OrganType organType);
    
    // Matching with Constraints
    std::vector<MatchingResult> findMatchesByLocation(const std::string& hospitalId, int maxDistanceKm = 100);
    std::vector<MatchingResult> findMatchesByUrgency(Models::Recipient::UrgencyLevel minUrgency);
    std::vector<MatchingResult> findMatchesByWaitingTime(int maxDaysWaiting);
    
    // Matching Analytics
    double calculateMatchScore(const std::string& recipientId, const std::string& organId);
    std::vector<std::string> getTopMatchingCandidates(const std::string& organId, int count = 10);
    std::map<std::string, double> getAllMatchingScores(const std::string& organId);
    
    // Compatibility Checking
    bool checkBasicCompatibility(const std::string& recipientId, const std::string& organId);
    bool checkABOCompatibility(const std::string& recipientId, const std::string& organId);
    bool checkOrganTypeCompatibility(const std::string& recipientId, const std::string& organId);
    bool checkCrossMatchCompatibility(const std::string& recipientId, const std::string& organId);
    bool checkSizeCompatibility(const std::string& recipientId, const std::string& organId);
    
    // Scoring Algorithms
    double calculateUrgencyScore(const Models::Recipient& recipient);
    double calculateWaitingTimeScore(const Models::Recipient& recipient);
    double calculateCompatibilityScore(const Models::Recipient& recipient, const Models::Organ& organ);
    double calculateDistanceScore(const std::string& recipientId, const std::string& organId);
    double calculateMedicalScore(const Models::Recipient& recipient, const Models::Organ& organ);
    double calculateQualityScore(const Models::Organ& organ);
    
    // Distance Calculations
    double calculateDistance(const std::string& recipientId, const std::string& organId);
    double calculateDistanceBetweenHospitals(const std::string& recipientHospitalId, const std::string& organHospitalId);
    std::string getDistanceCategory(double distanceKm);
    
    // Priority Queue Management
    void buildMatchingQueue();
    void clearMatchingQueue();
    MatchingScore getNextBestMatch();
    bool hasMoreMatches();
    
    // Configuration and Tuning
    void updateScoringWeights(double urgency, double waitingTime, double compatibility, 
                             double distance, double medical, double quality);
    void setMatchingConstraints(int maxDistanceKm, int maxCandidates);
    void recalculateWeights();
    
    // Reporting and Analytics
    std::vector<std::string> generateMatchingReport() const;
    std::vector<std::string> generateCompatibilityReport() const;
    std::vector<std::string> generateEfficiencyReport() const;
    
    // Statistics
    int getTotalMatchesToday() const;
    int getTotalMatchesThisWeek() const;
    int getTotalMatchesThisMonth() const;
    double getAverageMatchScore() const;
    std::map<Models::Recipient::UrgencyLevel, int> getMatchesByUrgency() const;
    std::map<std::string, int> getMatchesByOrganType() const;
    
    // Emergency Matching
    MatchingResult performEmergencyMatch(const std::string& organId);
    bool isEmergencySituation(const std::string& recipientId);
    std::vector<MatchingResult> getEmergencyMatches(const std::string& organId);
    
    // Service Integration
    void setIdentityService(IdentityService* service);
    void setOrganInventoryService(OrganInventoryService* service);
    
    // Quality Assurance
    bool validateMatchingResult(const MatchingResult& result);
    bool validateMatchCriteria(const std::string& recipientId, const std::string& organId);
    std::string validateMatchingConstraints();
    
    // Cache Management
    void refreshCompatibilityCache();
    void clearCaches();
    
private:
    // Internal helper methods
    void initializeCompatibilityMatrices();
    void loadConfiguration();
    
    MatchingScore calculateDetailedScore(const std::string& recipientId, const std::string& organId);
    
    bool passesBasicFilters(const Models::Recipient& recipient, const Models::Organ& organ);
    
    void logMatchingEvent(const std::string& event, const std::string& details, const std::string& recipientId, const std::string& organId);
    
    template<typename T>
    std::vector<std::string> searchRecipientsByCriteria(const T& criteria, 
                                                       const std::function<bool(const Models::Recipient&, const T&)>& predicate) const;
    
    std::vector<std::string> getAllActiveRecipients() const;
    std::vector<std::string> getAllAvailableOrgans() const;
};

} // namespace Services
} // namespace OrganTransplantSystem

