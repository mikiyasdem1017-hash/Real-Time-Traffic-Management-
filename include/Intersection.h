#pragma once

#include "Lane.h"
#include <cstddef>
#include <queue>
#include <string>
#include <unordered_map>
#include <vector>

/**
 * @brief Greedy lane selection strategies supported by the Intersection controller.
 */
enum class GreedyStrategy {
    MAX_QUEUE,          // Pure greedy: always picks the lane with the largest queue size
    MAX_WAIT,           // Wait-aware greedy: picks the lane with the longest-waiting front vehicle
    WEIGHTED_PRIORITY   // Multi-factor greedy: combines queue size, wait time, and starvation aging
};

/**
 * @brief Candidate entry stored in the max-heap (std::priority_queue) during greedy selection.
 */
struct LanePriorityCandidate {
    std::size_t laneIndex;
    double score;
    std::size_t queueSize;
    int frontWaitTime;

    // Max-heap ordering: highest score at the top.
    // Deterministic tie-breaking: larger queue -> longer front wait -> earlier lane index.
    bool operator<(const LanePriorityCandidate& other) const {
        if (score != other.score) {
            return score < other.score;
        }
        if (queueSize != other.queueSize) {
            return queueSize < other.queueSize;
        }
        if (frontWaitTime != other.frontWaitTime) {
            return frontWaitTime < other.frontWaitTime;
        }
        return laneIndex > other.laneIndex;
    }
};

/**
 * @brief Represents a traffic intersection containing multiple directional lanes.
 *        Employs Greedy Algorithms backed by a max-heap (std::priority_queue) and
 *        hash maps (std::unordered_map) to select the optimal lane for green light allocation.
 */
class Intersection {
private:
    std::vector<Lane> m_lanes;
    GreedyStrategy m_strategy;
    double m_queueWeight;
    double m_waitWeight;
    double m_starvationWeight;
    int m_starvationThreshold;
    std::unordered_map<std::string, int> m_starvationCounts;
    std::unordered_map<std::string, int> m_selectionCounts;

    double computeLaneScore(std::size_t queueSize, int frontWaitTime, int starveAge) const;
    void updateSelectionStats(std::size_t selectedIndex);

public:
    /**
     * @brief Constructs an Intersection with a chosen greedy scheduling strategy.
     * @param strategy Greedy policy (defaults to MAX_QUEUE for SimulationEngine compatibility).
     */
    explicit Intersection(GreedyStrategy strategy = GreedyStrategy::MAX_QUEUE);

    /**
     * @brief Adds a new Lane to the intersection.
     * @param lane The Lane object to add.
     */
    void addLane(const Lane& lane);

    /**
     * @brief Convenience overload to add a Lane by direction name.
     * @param direction Name of the direction (e.g., "Northbound").
     */
    void addLane(std::string direction);

    /**
     * @brief Evaluates all non-empty lanes using a max-heap (std::priority_queue)
     *        and selects the optimal lane to receive the green light.
     * @return Pointer to the optimal Lane, or nullptr if all lanes are empty.
     */
    Lane* getOptimalGreedyLane();

    /**
     * @brief Gets a mutable reference to the collection of lanes.
     * @return Reference to vector of Lane objects.
     */
    std::vector<Lane>& getLanes();

    /**
     * @brief Gets a const reference to the collection of lanes.
     * @return Const reference to vector of Lane objects.
     */
    const std::vector<Lane>& getLanes() const;

    /**
     * @brief Calculates total number of vehicles queued across all lanes.
     * @return Total queue count.
     */
    std::size_t getTotalQueueLength() const;

    // Strategy configuration & analytics accessors
    void setStrategy(GreedyStrategy strategy);
    GreedyStrategy getStrategy() const;
    void setWeights(double queueWeight, double waitWeight, double starvationWeight, int starvationThreshold = 5);
    int getStarvationCount(const std::string& direction) const;
    int getSelectionCount(const std::string& direction) const;
};
