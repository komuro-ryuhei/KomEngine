#include "NDScene.h"
#include "Game/Scene/SceneManager.h"
#include "Engine/Base/System/System.h"
#include <dinput.h>

#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#endif

void NDScene::NewPassword() {
    std::uniform_int_distribution<int> dist(0, 1);
    for (int& v : password_) v = dist(random_);
    entered_.fill(-1);
    durations_.fill(0);
    count_ = 0;
    misses_ = 0;
    holding_ = false;
    wasSpace_ = KomEngine::System::PushKey(DIK_SPACE);
    success_ = false;
    gameOver_ = false;
}

void NDScene::Init() {
    KomEngine::System::GetInput()->SetMouseCenterLock(false);
    NewPassword();
}

int NDScene::Classify(long long ms) {
    if (ms >= 100 && ms <= 400) return 0;
    if (ms >= 600 && ms <= 1200) return 1;
    return -1;
}

void NDScene::FinishAttempt() {
    bool match = true;
    for (int i = 0; i < kLength; ++i) {
        if (entered_[i] != password_[i]) match = false;
    }
    if (match) {
        success_ = true;
    } else {
        ++misses_;
        if (misses_ >= kMaxMiss) gameOver_ = true;
        count_ = 0;
        entered_.fill(-1);
        durations_.fill(0);
    }
}

void NDScene::Update() {
    if (KomEngine::System::TriggerKey(DIK_ESCAPE)) {
        if (sceneManager_) sceneManager_->ChangeScene("TITLE");
        return;
    }
    if (success_ || gameOver_) {
        if (KomEngine::System::TriggerKey(DIK_RETURN)) NewPassword();
        return;
    }

    bool space = KomEngine::System::PushKey(DIK_SPACE);
    if (space && !wasSpace_) {
        pressedAt_ = Clock::now();
        holding_ = true;
    }
    if (!space && wasSpace_ && holding_) {
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            Clock::now() - pressedAt_).count();
        holding_ = false;
        if (count_ < kLength) {
            durations_[count_] = elapsed;
            entered_[count_] = Classify(elapsed);
            ++count_;
            if (count_ == kLength) FinishAttempt();
        }
    }
    wasSpace_ = space;
}

void NDScene::Draw() {
#ifdef USE_IMGUI
    ImGui::SetNextWindowPos(ImVec2(300, 125), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(680, 430), ImGuiCond_Always);
    ImGui::Begin("ND - RHYTHM LOCK", nullptr,
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize);
    ImGui::Text("PASSWORD (S=Short, L=Long)");
    for (int i = 0; i < kLength; ++i) {
        if (i) ImGui::SameLine();
        ImGui::Text("[%c]", password_[i] == 0 ? 'S' : 'L');
    }
    ImGui::Separator();
    ImGui::Text("Hold SPACE and release. Short: 100-400ms / Long: 600-1200ms");
    ImGui::Text("INPUT: %d / 4    MISSES: %d / 3", count_, misses_);
    for (int i = 0; i < count_; ++i) {
        const char* label = entered_[i] == 0 ? "S" : entered_[i] == 1 ? "L" : "INVALID";
        ImGui::Text("%d: %s (%lld ms)", i + 1, label, durations_[i]);
    }
    if (success_) {
        ImGui::TextColored(ImVec4(0.2f, 1.0f, 0.3f, 1.0f), "SUCCESS!");
        ImGui::Text("ENTER: New password");
    } else if (gameOver_) {
        ImGui::TextColored(ImVec4(1.0f, 0.2f, 0.2f, 1.0f), "GAME OVER");
        ImGui::Text("ENTER: New password");
    } else if (count_ == 0 && misses_ > 0) {
        ImGui::Text("WRONG - Try the four inputs again.");
    }
    ImGui::Text("ESC: Back to TITLE");
    ImGui::End();
#endif
}

void NDScene::Finalize() {}
