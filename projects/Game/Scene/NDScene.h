#pragma once
#include "Game/Scene/IScene.h"
#include <array>
#include <chrono>
#include <random>

class NDScene : public IScene {
public:
    void Init() override;
    void Update() override;
    void Draw() override;
    void Finalize() override;

private:
    using Clock = std::chrono::steady_clock;
    void NewPassword();
    void FinishAttempt();
    static int Classify(long long milliseconds);

    static constexpr int kLength = 4;
    static constexpr int kMaxMiss = 3;
    std::array<int, kLength> password_{};
    std::array<int, kLength> entered_{};
    std::array<long long, kLength> durations_{};
    std::mt19937 random_{std::random_device{}()};
    int count_ = 0;
    int misses_ = 0;
    bool wasSpace_ = false;
    bool holding_ = false;
    bool success_ = false;
    bool gameOver_ = false;
    Clock::time_point pressedAt_{};
};
