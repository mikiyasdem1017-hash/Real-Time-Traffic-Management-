#include "Intersection.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <stdexcept>

Intersection::Intersection(const std::string& id,
                           GreedyStrategy strategy,
                           const SignalConfig& config)
    : id_(id),
      strategy_(strategy),
      config_(config),
      lanes_(NUM_DIRECTIONS),
      activeGreen_(Direction::NORTH),
      remainingGreenTime_(strategy == GreedyStrategy::FIXED_TIME ? config.fixedGreenTime : 0),
      currentGreenElapsed_(0),
      totalDispatched_(0),
      totalSignalSwitches_(0),
      emergencyPreemptions_(0) {
    for (int i = 0; i < NUM_DIRECTIONS; ++i) {
        starvationCounters_[i] = 0;
        laneDispatchedCounts_[i] = 0;
    }
}

void Intersection::addVehicle(Direction dir, const Vehicle& vehicle) {
    int idx = static_cast<int>(dir);
    if (idx < 0 || idx >= NUM_DIRECTIONS) {
        throw std::out_of_range("Invalid Direction passed to Intersection::addVehicle");
    }
    lanes_[idx].enqueue(vehicle);
}

std::vector<Vehicle> Intersection::step(int currentTime) {
    std::vector<Vehicle> departed;

    if (shouldSwitchSignal(currentTime)) {
        Direction previousDir = activeGreen_;
        int prevIdx = static_cast<int>(previousDir);

        Direction nextDir = (strategy_ == GreedyStrategy::FIXED_TIME)
                                ? selectNextLaneFixed()
                                : selectNextLaneGreedy(currentTime);
        int nextIdx = static_cast<int>(nextDir);

        if (nextDir != previousDir) {
            ++totalSignalSwitches_;
            if (strategy_ == GreedyStrategy::GREEDY_WEIGHTED_PRIORITY &&
                !lanes_[prevIdx].isEmpty() &&
                !lanes_[prevIdx].hasEmergencyVehicle() &&
                lanes_[nextIdx].hasEmergencyVehicle() &&
                remainingGreenTime_ > 0) {
                ++emergencyPreemptions_;
            }
        }

        activeGreen_ = nextDir;
        currentGreenElapsed_ = 0;
        remainingGreenTime_ = (strategy_ == GreedyStrategy::FIXED_TIME)
                                  ? config_.fixedGreenTime
                                  : computeAdaptiveGreenTime(activeGreen_);
        starvationCounters_[nextIdx] = 0;
    }

    int activeIdx = static_cast<int>(activeGreen_);
    int capacity = std::max(1, config_.vehiclesPerTick);

    for (int i = 0; i < capacity && !lanes_[activeIdx].isEmpty(); ++i) {
        Vehicle v = lanes_[activeIdx].dequeue();
        departed.push_back(v);
        ++totalDispatched_;
        ++laneDispatchedCounts_[activeIdx];
    }

    if (remainingGreenTime_ > 0) {
        --remainingGreenTime_;
    }
    ++currentGreenElapsed_;

    updateStarvationCounters(activeGreen_);

    return departed;
}

void Intersection::setStrategy(GreedyStrategy strategy) {
    strategy_ = strategy;
    if (strategy_ == GreedyStrategy::FIXED_TIME && remainingGreenTime_ <= 0) {
        remainingGreenTime_ = config_.fixedGreenTime;
    }
}

GreedyStrategy Intersection::getStrategy() const {
    return strategy_;
}

void Intersection::setConfig(const SignalConfig& config) {
    config_ = config;
}

const SignalConfig& Intersection::getConfig() const {
    return config_;
}

const std::string& Intersection::getId() const {
    return id_;
}

Direction Intersection::getActiveGreen() const {
    return activeGreen_;
}

int Intersection::getRemainingGreenTime() const {
    return remainingGreenTime_;
}

const Lane& Intersection::getLane(Direction dir) const {
    int idx = static_cast<int>(dir);
    if (idx < 0 || idx >= NUM_DIRECTIONS) {
        throw std::out_of_range("Invalid Direction passed to Intersection::getLane");
    }
    return lanes_[idx];
}

Lane& Intersection::getLane(Direction dir) {
    int idx = static_cast<int>(dir);
    if (idx < 0 || idx >= NUM_DIRECTIONS) {
        throw std::out_of_range("Invalid Direction passed to Intersection::getLane");
    }
    return lanes_[idx];
}

int Intersection::getQueueLength(Direction dir) const {
    int idx = static_cast<int>(dir);
    if (idx < 0 || idx >= NUM_DIRECTIONS) {
        throw std::out_of_range("Invalid Direction passed to Intersection::getQueueLength");
    }
    return static_cast<int>(lanes_[idx].size());
}

int Intersection::getTotalQueuedVehicles() const {
    int total = 0;
    for (int i = 0; i < NUM_DIRECTIONS; ++i) {
        total += static_cast<int>(lanes_[i].size());
    }
    return total;
}

int Intersection::getTotalDispatched() const {
    return totalDispatched_;
}

int Intersection::getTotalSignalSwitches() const {
    return totalSignalSwitches_;
}

int Intersection::getEmergencyPreemptions() const {
    return emergencyPreemptions_;
}

int Intersection::getStarvationCounter(Direction dir) const {
    int idx = static_cast<int>(dir);
    auto it = starvationCounters_.find(idx);
    return (it != starvationCounters_.end()) ? it->second : 0;
}

int Intersection::getLaneDispatchedCount(Direction dir) const {
    int idx = static_cast<int>(dir);
    auto it = laneDispatchedCounts_.find(idx);
    return (it != laneDispatchedCounts_.end()) ? it->second : 0;
}

void Intersection::reset() {
    for (int i = 0; i < NUM_DIRECTIONS; ++i) {
        while (!lanes_[i].isEmpty()) {
            lanes_[i].dequeue();
        }
        starvationCounters_[i] = 0;
        laneDispatchedCounts_[i] = 0;
    }
    activeGreen_ = Direction::NORTH;
    remainingGreenTime_ = (strategy_ == GreedyStrategy::FIXED_TIME) ? config_.fixedGreenTime : 0;
    currentGreenElapsed_ = 0;
    totalDispatched_ = 0;
    totalSignalSwitches_ = 0;
    emergencyPreemptions_ = 0;
}

void Intersection::printStatus(int currentTime) const {
    std::cout << "[Tick " << std::setw(4) << currentTime << "] "
              << id_ << " | Strategy: " << strategyToString(strategy_)
              << " | GREEN: " << directionToString(activeGreen_)
              << " (rem=" << remainingGreenTime_ << ")\n";

    for (int i = 0; i < NUM_DIRECTIONS; ++i) {
        Direction dir = static_cast<Direction>(i);
        std::string light = (dir == activeGreen_) ? "GREEN" : "RED  ";
        std::cout << "  - " << std::left << std::setw(5) << directionToString(dir)
                  << " [" << light << "] "
                  << "Queue: " << std::setw(3) << lanes_[i].size()
                  << " | MaxWait: " << std::setw(3) << lanes_[i].getMaxWaitTime(currentTime)
                  << " | Emergency: " << (lanes_[i].hasEmergencyVehicle() ? "YES" : "NO ")
                  << " | StarveAge: " << std::setw(2) << getStarvationCounter(dir)
                  << " | Score: " << std::fixed << std::setprecision(1)
                  << computeLaneScore(dir, currentTime) << "\n";
    }
}

std::string Intersection::directionToString(Direction dir) {
    switch (dir) {
        case Direction::NORTH: return "NORTH";
        case Direction::SOUTH: return "SOUTH";
        case Direction::EAST:  return "EAST";
        case Direction::WEST:  return "WEST";
        default:               return "UNKNOWN";
    }
}

std::string Intersection::strategyToString(GreedyStrategy strategy) {
    switch (strategy) {
        case GreedyStrategy::FIXED_TIME:               return "FIXED_TIME";
        case GreedyStrategy::GREEDY_MAX_QUEUE:         return "GREEDY_MAX_QUEUE";
        case GreedyStrategy::GREEDY_MAX_WAIT:          return "GREEDY_MAX_WAIT";
        case GreedyStrategy::GREEDY_WEIGHTED_PRIORITY: return "GREEDY_WEIGHTED_PRIORITY";
        default:                                       return "UNKNOWN";
    }
}

bool Intersection::hasAnyWaitingVehicles() const {
    for (int i = 0; i < NUM_DIRECTIONS; ++i) {
        if (!lanes_[i].isEmpty()) {
            return true;
        }
    }
    return false;
}

bool Intersection::hasEmergencyOnOtherLane(Direction currentDir) const {
    int currentIdx = static_cast<int>(currentDir);
    for (int i = 0; i < NUM_DIRECTIONS; ++i) {
        if (i != currentIdx && !lanes_[i].isEmpty() && lanes_[i].hasEmergencyVehicle()) {
            return true;
        }
    }
    return false;
}

bool Intersection::shouldSwitchSignal(int currentTime) const {
    if (!hasAnyWaitingVehicles()) {
        return false;
    }

    if (strategy_ == GreedyStrategy::FIXED_TIME) {
        return remainingGreenTime_ <= 0;
    }

    int activeIdx = static_cast<int>(activeGreen_);

    // Greedy early release: never waste green time on an empty lane while others wait.
    if (lanes_[activeIdx].isEmpty()) {
        return true;
    }

    // Real-time emergency preemption in weighted greedy mode.
    if (strategy_ == GreedyStrategy::GREEDY_WEIGHTED_PRIORITY &&
        !lanes_[activeIdx].hasEmergencyVehicle() &&
        hasEmergencyOnOtherLane(activeGreen_)) {
        return true;
    }

    if (remainingGreenTime_ <= 0 || currentGreenElapsed_ >= config_.maxGreenTime) {
        return true;
    }

    // Anti-starvation check after minimum green time is respected.
    if (strategy_ == GreedyStrategy::GREEDY_WEIGHTED_PRIORITY &&
        currentGreenElapsed_ >= config_.minGreenTime &&
        !lanes_[activeIdx].hasEmergencyVehicle()) {
        for (int i = 0; i < NUM_DIRECTIONS; ++i) {
            if (i != activeIdx && !lanes_[i].isEmpty()) {
                auto it = starvationCounters_.find(i);
                if (it != starvationCounters_.end() && it->second >= config_.starvationThreshold) {
                    return true;
                }
            }
        }
    }

    (void)currentTime;
    return false;
}

double Intersection::computeLaneScore(Direction dir, int currentTime) const {
    int idx = static_cast<int>(dir);
    if (lanes_[idx].isEmpty()) {
        return -1.0;
    }

    int queueLen = static_cast<int>(lanes_[idx].size());
    int maxWait = lanes_[idx].getMaxWaitTime(currentTime);
    bool hasEmergency = lanes_[idx].hasEmergencyVehicle();

    switch (strategy_) {
        case GreedyStrategy::FIXED_TIME:
            return static_cast<double>(queueLen);

        case GreedyStrategy::GREEDY_MAX_QUEUE:
            return static_cast<double>(queueLen);

        case GreedyStrategy::GREEDY_MAX_WAIT:
            return static_cast<double>(maxWait);

        case GreedyStrategy::GREEDY_WEIGHTED_PRIORITY: {
            int starveAge = getStarvationCounter(dir);
            double score = (config_.queueWeight * static_cast<double>(queueLen)) +
                           (config_.waitWeight * static_cast<double>(maxWait)) +
                           (config_.starvationWeight * static_cast<double>(starveAge));

            if (hasEmergency) {
                score += config_.emergencyBonus;
            }
            if (dir != activeGreen_ && starveAge >= config_.starvationThreshold) {
                score += 500.0;
            }
            return score;
        }

        default:
            return static_cast<double>(queueLen);
    }
}

int Intersection::computeAdaptiveGreenTime(Direction dir) const {
    int idx = static_cast<int>(dir);
    int queueLen = static_cast<int>(lanes_[idx].size());
    int rate = std::max(1, config_.vehiclesPerTick);
    int neededTicks = (queueLen + rate - 1) / rate; // Ceiling division
    return std::max(config_.minGreenTime, std::min(config_.maxGreenTime, neededTicks));
}

Direction Intersection::selectNextLaneFixed() const {
    int nextIdx = (static_cast<int>(activeGreen_) + 1) % NUM_DIRECTIONS;
    return static_cast<Direction>(nextIdx);
}

Direction Intersection::selectNextLaneGreedy(int currentTime) const {
    std::priority_queue<LanePriorityCandidate> maxHeap;

    for (int i = 0; i < NUM_DIRECTIONS; ++i) {
        if (lanes_[i].isEmpty()) {
            continue;
        }
        Direction dir = static_cast<Direction>(i);
        LanePriorityCandidate candidate;
        candidate.dir = dir;
        candidate.score = computeLaneScore(dir, currentTime);
        candidate.queueLength = static_cast<int>(lanes_[i].size());
        candidate.maxWaitTime = lanes_[i].getMaxWaitTime(currentTime);
        candidate.hasEmergency = lanes_[i].hasEmergencyVehicle();
        maxHeap.push(candidate);
    }

    if (maxHeap.empty()) {
        return activeGreen_;
    }

    return maxHeap.top().dir;
}

void Intersection::updateStarvationCounters(Direction greenDir) {
    int greenIdx = static_cast<int>(greenDir);
    for (int i = 0; i < NUM_DIRECTIONS; ++i) {
        if (i == greenIdx || lanes_[i].isEmpty()) {
            starvationCounters_[i] = 0;
        } else {
            ++starvationCounters_[i];
        }
    }
}
