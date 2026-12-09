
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
    MAX_QUEUE,          // Picks the lane with the largest queue size
    MAX_WAIT,           // Picks the lane with the longest-waiting front vehicle
    WEIGHTED_PRIORITY   // Combines queue size, wait time, and starvation aging
};

/**
 * @brief Candidate entry stored in the max-heap during greedy selection.
 */
struct LanePriorityCandidate {
    std::size_t laneIndex;
    double score;
    std::size_t queueSize;
    int frontWaitTime;

    // Max-heap ordering with deterministic tie-breaking.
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
 * Uses Greedy Algorithms backed by a max-heap and hash maps
 * to select the optimal lane for green light allocation.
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

    double computeLaneScore(
        std::size_t queueSize,
        int frontWaitTime,
        int starveAge
    ) const;

    void updateSelectionStats(std::size_t selectedIndex);

public:
    /**
     * @brief Constructs an Intersection with a chosen greedy strategy.
     * Defaults to MAX_QUEUE for SimulationEngine compatibility.
     */
    explicit Intersection(
        GreedyStrategy strategy = GreedyStrategy::MAX_QUEUE
    );

    /**
     * @brief Adds a new Lane to the intersection.
     */
    void addLane(const Lane& lane);

    /**
     * @brief Adds a Lane using its direction name.
     */
    void addLane(std::string direction);

    /**
     * @brief Evaluates all non-empty lanes using a greedy strategy
     * and selects the optimal lane to receive the green light.
     * @return Pointer to the optimal Lane, or nullptr if all lanes are empty.
     */
    Lane* getOptimalGreedyLane();

    /**
     * @brief Gets a mutable reference to the collection of lanes.
     */
    std::vector<Lane>& getLanes();

    /**
     * @brief Gets a const reference to the collection of lanes.
     */
    const std::vector<Lane>& getLanes() const;

    /**
     * @brief Calculates the total number of queued vehicles.
     */
    std::size_t getTotalQueueLength() const;

    // Strategy configuration and analytics accessors
    void setStrategy(GreedyStrategy strategy);
    GreedyStrategy getStrategy() const;

    void setWeights(
        double queueWeight,
        double waitWeight,
        double starvationWeight,
        int starvationThreshold = 5
    );

    int getStarvationCount(const std::string& direction) const;
    int getSelectionCount(const std::string& direction) const;
};
