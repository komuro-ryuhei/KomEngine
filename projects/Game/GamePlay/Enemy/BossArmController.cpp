#include "BossArmController.h"
#include "Engine/Base/Camera/Camera.h"
#include "Game/Entity/Enemy/BossEnemy.h"

void BossArmController::StartArmCamera() {

	if (!camera_ || !boss_) return;

	active_ = true;
	t_ = 0.0f;

	// 元の向き・位置保存
	savedRot_ = camera_->GetRotate();
	savedPos_ = camera_->GetTranaslate();

	// 腕方向の目標回転を計算
	Vector3 armPos = boss_->GetCurrentArmWorldPos();

	Vector3 to = MyMath::Normalize(armPos - savedPos_);
	float pitch = -std::asin(to.y);
	float yaw = std::atan2(to.x, to.z);

	Vector3 fullLook{ pitch, yaw, 0.0f };

	// 少しだけ腕方向を見る
	targetRot_ = MyMath::Lerp(savedRot_, fullLook, params_.lookWeight);

	// カメラ位置も少しだけ腕側へ寄せる
	Vector3 moveDir = armPos - savedPos_;
	moveDir.y = 0.0f;

	if (MyMath::Length(moveDir) > 0.001f) {
		moveDir = MyMath::Normalize(moveDir);
	}
	else {
		moveDir = { 0.0f, 0.0f, 0.0f };
	}

	targetPos_ = savedPos_ + moveDir * params_.moveDistance;
}

void BossArmController::UpdateIntro(float dt) {

	if (!camera_) return;

	t_ += dt / params_.introTime;
	float t = MyMath::Clamp01(t_);

	camera_->SetRotate(MyMath::Lerp(savedRot_, targetRot_, t));
	camera_->SetTranslate(MyMath::Lerp(savedPos_, targetPos_, t));
}

void BossArmController::UpdateOutro(float dt) {

	if (!camera_) return;

	t_ += dt / params_.outroTime;
	float t = MyMath::Clamp01(t_);

	camera_->SetRotate(MyMath::Lerp(targetRot_, savedRot_, t));
	camera_->SetTranslate(MyMath::Lerp(targetPos_, savedPos_, t));

	if (t >= 1.0f) {
		camera_->SetRotate(savedRot_);
		camera_->SetTranslate(savedPos_);
		active_ = false;
		t_ = 0.0f;
	}
}

void BossArmController::Update(float dt, bool canControlCamera) {

	if (!camera_ || !boss_) return;

	// カメラを触れない状況になったら即座に戻す
	if (!canControlCamera) {
		if (active_) {
			camera_->SetRotate(savedRot_);
			camera_->SetTranslate(savedPos_);
			active_ = false;
			t_ = 0.0f;
		}
		return;
	}

	// まだアクティブじゃなくて、腕が伸び始めたら開始
	if (!active_ && boss_->IsExtending()) {
		StartArmCamera();
	}

	if (!active_) return;

	// 腕が伸びている間
	if (boss_->IsExtending()) {
		UpdateIntro(dt);
	}
	// 戻り
	else {
		UpdateOutro(dt);
	}
}

void BossArmController::LoadParamsFromJson(const std::string& path)
{
	std::ifstream file(path);
	if (file.fail()) {
		return;
	}

	nlohmann::json j;
	try {
		file >> j;
	}
	catch (...) {
		return;
	}

	if (j.contains("armAttack")) {
		params_.LoadJSON(j["armAttack"]);
	}
}

void BossArmController::SaveParamsToJson(const std::string& path)
{
	nlohmann::json j;

	{
		std::ifstream ifs(path);
		if (!ifs.fail()) {
			try {
				ifs >> j;
			}
			catch (...) {
				j = nlohmann::json::object();
			}
		}
		else {
			j = nlohmann::json::object();
		}
	}

	nlohmann::json armJson;
	params_.SaveJSON(armJson);
	j["armAttack"] = armJson;

	std::ofstream ofs(path);
	ofs << std::setprecision(3) << j.dump(4);
}