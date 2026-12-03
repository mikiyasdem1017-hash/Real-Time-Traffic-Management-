#ifndef INTERSECTION_H
#define INTERSECTION_H

#include <queue>
#include <string>
#include <unordered_map>
#include <vector>

#include "Lane.h"
#include "Vehicle.h"

/**
 * @brief Represents the four incoming traffic directions at a standard 4-way intersection.
 */
enum class Direction {
    NORTH = 0,
    SOUTH = 1,
    EAST  = 2,
    WEST  = 3
};

/**
 * @brief Traffic signal scheduling strategies supported by the intersection.
 *
 * FIXED_TIME serves as a non-greedy baseline for evaluating the effectiveness
 * of the greedy algorithms.
 */
enum class GreedyStrategy {
    FIXED_TIME,               // Round-robin fixed green phase duration (baseline)
    GREEDY_MAX_QUEUE,         // Always selects the lane with the largest queue size
    GREEDY_MAX_WAIT,          // Always selects the lane with the longest waiting vehicle
    GREEDY_WEIGHTED_PRIORITY  // Greedy multi-factor priority score with starvation guard
};

/**
 * @brief Tuning parameters for signal timing and greedy priority scoring.
 */
struct SignalConfig {
    double queueWeight       = 1.0;    // Weight for current lane queue length
    double waitWeight        = 0.5;    // Weight for maximum vehicle wait time in lane
    double emergencyBonus    = 100.0;  // High priority boost for lanes with emergency vehicles
    double starvationWeight  = 2.0;    // Aging boost per tick a non-empty lane stays red
    int minGreenTime         = 2;      // Minimum green ticks before normal greedy switch
    int maxGreenTime         = 10;     // Maximum green ticks before forcing re-evaluation
    int fixedGreenTime       = 5;      // Fixed green duration used by FIXED_TIME baseline
    int vehiclesPerTick      = 1;      // Maximum vehicles dispatched per simulation tick
    int starvationThreshold  = 15;     // Ticks without green before anti-starvation triggers
};

/**
 * @brief Element stored inside the max-heap (std::priority_queue) during greedy selection.
 */
struct LanePriorityCandidate {
    Direction dir;
    double score;
    int queueLength;
    int maxWaitTime;
    bool hasEmergency;

    // Max-heap comparator: higher score has higher priority.
    // Tie-breakers: emergency presence -> max wait time -> queue length -> direction order.
    bool operator<(const LanePriorityCandidate& other) const {
        if (score != other.score) {
            return score < other.score;
        }
        if (hasEmergency != other.hasEmergency) {
            return !hasEmergency && other.hasEmergency;
        }
        if (maxWaitTime != other.maxWaitTime) {
            return maxWaitTime < other.maxWaitTime;
        }
        if (queueLength != other.queueLength) {
            return queueLength < other.queueLength;
        }
        return static_cast<int>(dir) > static_cast<int>(other.dir);
    }
};

/**
 * @brief Models a 4-way urban traffic intersection controlled by greedy algorithms.
 *
 * Data Structures Used:
 *  - std::vector<Lane>: O(1) indexed storage for the 4 directional incoming lanes.
 *  - std::priority_queue<LanePriorityCandidate>: Max-heap for O(k log k) greedy selection
 *    of the highest-priority lane (k = number of incoming lanes).
 *  - std::unordered_map<int, int>: O(1) lookup/update for per-lane starvation counters
 *    and per-lane dispatch statistics.
 */
class Intersection {
public:
    /**
     * @brief Constructs an Intersection with 4 directional lanes.
     * @param id Identifier/name of the intersection (e.g., "Main & 1st").
     * @param strategy Scheduling algorithm to use.
     * @param config Timing and greedy scoring parameters.
     */
    explicit Intersection(const std::string& id = "Intersection-1",
                          GreedyStrategy strategy = GreedyStrategy::GREEDY_WEIGHTED_PRIORITY,
                          const SignalConfig& config = SignalConfig());

    /**
     * @brief Adds an arriving vehicle to the specified directional lane.
     */
    void addVehicle(Direction dir, const Vehicle& vehicle);

    /**
     * @brief Advances the intersection simulation by one discrete time step.
     *
     * Evaluates whether a signal switch is needed (via greedy selection or fixed schedule),
     * dispatches up to config_.vehiclesPerTick vehicles from the active green lane,
     * and updates starvation counters for waiting lanes.
     *
     * @param currentTime Current simulation tick.
     * @return Vector of vehicles that cleared the intersection during this tick.
     */
    std::vector<Vehicle> step(int currentTime);

    // Strategy and configuration management
    void setStrategy(GreedyStrategy strategy);
    GreedyStrategy getStrategy() const;

    void setConfig(const SignalConfig& config);
    const SignalConfig& getConfig() const;

    // State accessors
    const std::string& getId() const;
    Direction getActiveGreen() const;
    int getRemainingGreenTime() const;

    const Lane& getLane(Direction dir) const;
    Lane& getLane(Direction dir);

    int getQueueLength(Direction dir) const;
    int getTotalQueuedVehicles() const;
    int getTotalDispatched() const;
    int getTotalSignalSwitches() const;
    int getEmergencyPreemptions() const;
    int getStarvationCounter(Direction dir) const;
    int getLaneDispatchedCount(Direction dir) const;

    /**
     * @brief Resets signal state, counters, and clears all lanes.
     */
    void reset();

    /**
     * @brief Prints a formatted real-time snapshot of the intersection to std::cout.
     */
    void printStatus(int currentTime) const;

    // Utility conversions
    static std::string directionToString(Direction dir);
    static std::string strategyToString(GreedyStrategy strategy);

private:
    static constexpr int NUM_DIRECTIONS = 4;

    std::string id_;
    GreedyStrategy strategy_;
    SignalConfig config_;

    std::vector<Lane> lanes_;
    std::unordered_map<int, int> starvationCounters_;
    std::unordered_map<int, int> laneDispatchedCounts_;

    Direction activeGreen_;
    int remainingGreenTime_;
    int currentGreenElapsed_;

    int totalDispatched_;
    int totalSignalSwitches_;
    int emergencyPreemptions_;

    bool hasAnyWaitingVehicles() const;
    bool hasEmergencyOnOtherLane(Direction currentDir) const;
    bool shouldSwitchSignal(int currentTime) const;

    double computeLaneScore(Direction dir, int currentTime) const;
    int computeAdaptiveGreenTime(Direction dir) const;

    Direction selectNextLaneFixed() const;
    Direction selectNextLaneGreedy(int currentTime) const;

    void updateStarvationCounters(Direction greenDir);
};

#endif // INTERSECTION_H
