// 비주얼 프로토타입 메인 액터.
// - 가짜 사람(워커) 시뮬레이션 → 실제 좌표 → 가상 좌표 변환
// - 헤드셋 시점(엔코더 yaw) 기준 화각 판정 → 화각 안의 사람만 돼지로 표시
// 나중에 MCU(UART) 엔코더와 천장 카메라 데이터는 SetEncoderRaw() / 워커 입력 자리에 연결합니다.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PigVisualizer.generated.h"

class APigActor;
class ACameraActor;
class USceneComponent;

/** 사람 한 명(시뮬레이션). 나중에는 천장 카메라 트랙 ID와 연결됩니다. */
USTRUCT()
struct FPigWalker
{
	GENERATED_BODY()

	int32 Id = 0;
	FVector2D Pos = FVector2D::ZeroVector;		// 실제 좌표 (m), 플랫폼 중심이 원점
	FVector2D Target = FVector2D::ZeroVector;
	FVector2D Velocity = FVector2D::ZeroVector;	// 실제 속도 (m/s)
	float Speed = 1.f;
	float Visibility = 0.f;						// 0~1, 화각 페이드 값
	FLinearColor Color = FLinearColor::White;

	UPROPERTY()
	APigActor* Pig = nullptr;
};

UCLASS()
class APigVisualizer : public AActor
{
	GENERATED_BODY()

public:
	APigVisualizer();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// ---- 캘리브레이션 (실제 → 가상) ----

	/** s: 실제 1m를 가상 몇 m로 볼지 */
	UPROPERTY(EditAnywhere, Category = "Calibration", meta = (ClampMin = "0.1", ClampMax = "5.0"))
	float Scale = 1.f;

	/** φ: 실제 기준과 가상 기준의 회전 오프셋 (deg). 가상 벽·격자 위치를 맞출 때 사용 */
	UPROPERTY(EditAnywhere, Category = "Calibration", meta = (ClampMin = "-180", ClampMax = "180"))
	float PhiDeg = 0.f;

	/** 엔코더 값 부호 (+1 또는 -1). 회전 방향이 반대로 보이면 뒤집기 */
	UPROPERTY(EditAnywhere, Category = "Calibration")
	float EncoderSign = 1.f;

	// ---- 헤드셋 (FPV 고글) ----

	/** 수평 화각 (deg). 고글 실측값으로 맞추기 */
	UPROPERTY(EditAnywhere, Category = "Headset", meta = (ClampMin = "30", ClampMax = "90"))
	float FovDeg = 45.f;

	/** 가시성 여유각 (deg). 이 구간에서 돼지가 페이드로 나타나고 사라짐 */
	UPROPERTY(EditAnywhere, Category = "Headset", meta = (ClampMin = "0", ClampMax = "15"))
	float MarginDeg = 5.f;

	/** 눈높이 (cm) */
	UPROPERTY(EditAnywhere, Category = "Headset")
	float EyeHeightCm = 160.f;

	// ---- 시뮬레이션 ----

	/** 전시장 반폭 (m). 기본 16m x 10m 가정 */
	UPROPERTY(EditAnywhere, Category = "Simulation")
	FVector2D VenueHalfSize = FVector2D(8.f, 5.f);

	UPROPERTY(EditAnywhere, Category = "Simulation", meta = (ClampMin = "0", ClampMax = "40"))
	int32 NumPeople = 8;

	/** 자동 회전 속도 (deg/s), Space로 토글 */
	UPROPERTY(EditAnywhere, Category = "Simulation")
	float AutoSweepDps = 30.f;

	/** 키보드 회전 속도 (deg/s), ← → */
	UPROPERTY(EditAnywhere, Category = "Simulation")
	float TurnDps = 60.f;

	UPROPERTY(EditAnywhere, Category = "Debug")
	bool bDebugDraw = true;

	// ---- 현재 시선 (엔코더 대체 입력) ----

	/** 현재 엔코더 yaw (deg). 키보드 또는 SetEncoderRaw()로 갱신 */
	UPROPERTY(VisibleAnywhere, Category = "Encoder")
	float EncoderYawDeg = 0.f;

	UPROPERTY(VisibleAnywhere, Category = "Encoder")
	bool bAutoSweep = false;

	/** MCU(UART) 수신부가 호출할 자리. 원시 각도를 받아 부호를 적용 */
	void SetEncoderRaw(float RawDeg);

	int32 GetVisibleCount() const { return VisibleCount; }

private:
	void HandleKeyboard(class APlayerController* PC, float Dt);
	void StepWalkers(float Dt);
	void UpdatePigs(float ViewYaw, float Dt);
	void DrawDebug(float ViewYaw) const;

	FVector2D RealToVirtual(const FVector2D& Q) const;
	FVector2D VecToVirtual(const FVector2D& V) const;
	FVector2D RandomVenuePoint() const;

	UPROPERTY()
	USceneComponent* RootSceneComponent = nullptr;

	UPROPERTY()
	ACameraActor* CamActor = nullptr;

	UPROPERTY()
	TArray<FPigWalker> Walkers;

	int32 VisibleCount = 0;
};
