#include "Intersection.h"
#include <utility>

Intersection::Intersection(GreedyStrategy strategy)
    : m_strategy(strategy),
      m_queueWeight(1.0),
      m_waitWeight(0.5),
      m_starvationWeight(1.5),
      m_starvationThreshold(5) {}

void Intersection::addLane(const Lane& lane) {
    m_lanes.push_back(lane);
    const std::string& dir = m_lanes.back().getDirection();
    if (m_starvationCounts.find(dir) == m_starvationCounts.end()) {
        m_starvationCounts[dir] = 0;
        m_selectionCounts[dir] = 0;
    }
}

void Intersection::addLane(std::string direction) {
    m_lanes.emplace_back(std::move(direction));
    const std::string& dir = m_lanes.back().getDirection();
    if (m_starvationCounts.find(dir) == m_starvationCounts.end()) {
        m_starvationCounts[dir] = 0;
        m_selectionCounts[dir] = 0;
    }
}

double Intersection::computeLaneScore(std::size_t queueSize, int frontWaitTime, int starveAge) const {
    switch (m_strategy) {
        case GreedyStrategy::MAX_QUEUE:
            return static_cast<double>(queueSize);

        case GreedyStrategy::MAX_WAIT:
            return static_cast<double>(frontWaitTime);

        case GreedyStrategy::WEIGHTED_PRIORITY: {
            double score = (m_queueWeight * static_cast<double>(queueSize)) +
                           (m_waitWeight * static_cast<double>(frontWaitTime)) +
                           (m_starvationWeight * static_cast<double>(starveAge));
            if (starveAge >= m_starvationThreshold) {
                score += 100.0;
            }
            return score;
        }

        default:
            return static_cast<double>(queueSize);
    }
}

void Intersection::updateSelectionStats(std::size_t selectedIndex) {
    for (std::size_t i = 0; i < m_lanes.size(); ++i) {
        const std::string& dir = m_lanes[i].getDirection();
        if (i == selectedIndex) {
            m_starvationCounts[dir] = 0;
            ++m_selectionCounts[dir];
        } else if (m_lanes[i].isEmpty()) {
            m_starvationCounts[dir] = 0;
        } else {
            ++m_starvationCounts[dir];
        }
    }
}

Lane* Intersection::getOptimalGreedyLane() {
    std::priority_queue<LanePriorityCandidate> maxHeap;

    for (std::size_t i = 0; i < m_lanes.size(); ++i) {
        if (m_lanes[i].isEmpty()) {
            continue;
        }

        std::size_t qSize = m_lanes[i].getQueueSize();
        int frontWait = m_lanes[i].peekFrontVehicle().getWaitTime();
        int starveAge = getStarvationCount(m_lanes[i].getDirection());

        LanePriorityCandidate candidate;
        candidate.laneIndex = i;
        candidate.score = computeLaneScore(qSize, frontWait, starveAge);
        candidate.queueSize = qSize;
        candidate.frontWaitTime = frontWait;
        maxHeap.push(candidate);
    }

    if (maxHeap.empty()) {
        for (const auto& lane : m_lanes) {
            m_starvationCounts[lane.getDirection()] = 0;
        }
        return nullptr;
    }

    std::size_t bestIdx = maxHeap.top().laneIndex;
    updateSelectionStats(bestIdx);
    return &m_lanes[bestIdx];
}

std::vector<Lane>& Intersection::getLanes() {
    return m_lanes;
}

const std::vector<Lane>& Intersection::getLanes() const {
    return m_lanes;
}

std::size_t Intersection::getTotalQueueLength() const {
    std::size_t total = 0;
    for (const auto& lane : m_lanes) {
        total += lane.getQueueSize();
    }
    return total;
}

void Intersection::setStrategy(GreedyStrategy strategy) {
    m_strategy = strategy;
}

GreedyStrategy Intersection::getStrategy() const {
    return m_strategy;
}

void Intersection::setWeights(double queueWeight,
                              double waitWeight,
                              double starvationWeight,
                              int starvationThreshold) {
    m_queueWeight = queueWeight;
    m_waitWeight = waitWeight;
    m_starvationWeight = starvationWeight;
    m_starvationThreshold = starvationThreshold;
}

int Intersection::getStarvationCount(const std::string& direction) const {
    auto it = m_starvationCounts.find(direction);
    return (it != m_starvationCounts.end()) ? it->second : 0;
}

int Intersection::getSelectionCount(const std::string& direction) const {
    auto it = m_selectionCounts.find(direction);
    return (it != m_selectionCounts.end()) ? it->second : 0;
}
