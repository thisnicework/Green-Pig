#include "PigVisualizer.h"

#include "PigActor.h"
#include "GrasslandActor.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

namespace
{
	// 실제(m) 또는 가상(m) 2D 좌표를 월드(cm)로 변환
	FVector ToWorld(const FVector2D& V, float Z = 2.f)
	{
		return FVector(V.X * 100.f, V.Y * 100.f, Z);
	}

	const FLinearColor PigPalette[] =
	{
		FLinearColor(0.96f, 0.65f, 0.73f),
		FLinearColor(0.97f, 0.72f, 0.76f),
		FLinearColor(0.91f, 0.60f, 0.69f),
		FLinearColor(1.00f, 0.79f, 0.84f),
		FLinearColor(0.95f, 0.72f, 0.63f),
	};
	constexpr int32 PigPaletteCount = UE_ARRAY_COUNT(PigPalette);
}

APigVisualizer::APigVisualizer()
{
	PrimaryActorTick.bCanEverTick = true;
	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(RootSceneComponent);
}

void APigVisualizer::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 초원 맵이 없으면 생성 (레벨에 GrasslandActor를 직접 두면 그것을 사용)
	if (!UGameplayStatics::GetActorOfClass(World, AGrasslandActor::StaticClass()))
	{
		FActorSpawnParameters GrassParams;
		GrassParams.Owner = this;
		World->SpawnActor<AGrasslandActor>(AGrasslandActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, GrassParams);
	}

	// 헤드셋 시점 역할의 카메라: 눈높이, 수평 화각(FovDeg)
	CamActor = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FVector(0.f, 0.f, EyeHeightCm), FRotator::ZeroRotator);
	if (CamActor)
	{
		CamActor->GetCameraComponent()->SetFieldOfView(FovDeg);
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			PC->SetViewTarget(CamActor);
		}
	}

	// 가짜 사람(워커) 생성
	Walkers.Reset();
	for (int32 i = 0; i < NumPeople; ++i)
	{
		FPigWalker W;
		W.Id = i + 1;
		W.Pos = RandomVenuePoint();
		W.Target = RandomVenuePoint();
		W.Speed = FMath::FRandRange(0.5f, 1.2f);
		W.Color = PigPalette[i % PigPaletteCount];

		FActorSpawnParameters Params;
		Params.Owner = this;
		W.Pig = World->SpawnActor<APigActor>(APigActor::StaticClass(), FVector(0.f, 0.f, -10000.f), FRotator::ZeroRotator, Params);
		if (W.Pig)
		{
			W.Pig->SetPigColor(W.Color);
			W.Pig->SetActorHiddenInGame(true);
		}
		Walkers.Add(W);
	}
}

void APigVisualizer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (APlayerController* PC = World->GetFirstPlayerController())
	{
		HandleKeyboard(PC, DeltaSeconds);
	}

	StepWalkers(DeltaSeconds);

	// 가상 시선 = 엔코더 yaw + φ (위치 변환과 같은 회전 기준이라 화각 판정은 φ에 영향받지 않음)
	const float ViewYaw = FMath::UnwindDegrees(EncoderYawDeg + PhiDeg);
	if (CamActor)
	{
		CamActor->SetActorRotation(FRotator(0.f, ViewYaw, 0.f));
	}

	UpdatePigs(ViewYaw, DeltaSeconds);

	if (bDebugDraw)
	{
		DrawDebug(ViewYaw);
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(1, 0.f, FColor::Yellow,
			FString::Printf(TEXT("yaw %.1f | visible %d / %d | Space: auto sweep %s"),
				EncoderYawDeg, VisibleCount, Walkers.Num(), bAutoSweep ? TEXT("ON") : TEXT("OFF")));
	}
}

void APigVisualizer::SetEncoderRaw(float RawDeg)
{
	EncoderYawDeg = FMath::UnwindDegrees(EncoderSign * RawDeg);
}

void APigVisualizer::HandleKeyboard(APlayerController* PC, float Dt)
{
	if (PC->WasInputKeyJustPressed(EKeys::SpaceBar))
	{
		bAutoSweep = !bAutoSweep;
	}

	if (bAutoSweep)
	{
		EncoderYawDeg += AutoSweepDps * Dt;
	}
	else
	{
		if (PC->IsInputKeyDown(EKeys::Left))
		{
			EncoderYawDeg -= TurnDps * Dt;
		}
		if (PC->IsInputKeyDown(EKeys::Right))
		{
			EncoderYawDeg += TurnDps * Dt;
		}
	}
	EncoderYawDeg = FMath::UnwindDegrees(EncoderYawDeg);
}

void APigVisualizer::StepWalkers(float Dt)
{
	for (FPigWalker& W : Walkers)
	{
		const FVector2D Delta = W.Target - W.Pos;
		const float Dist = Delta.Size();
		if (Dist < 0.3f)
		{
			W.Target = RandomVenuePoint();
			continue;
		}

		const FVector2D Dir = Delta / Dist;
		W.Velocity = Dir * W.Speed;
		W.Pos += W.Velocity * Dt;
	}
}

void APigVisualizer::UpdatePigs(float ViewYaw, float Dt)
{
	const float Half = FovDeg * 0.5f;
	VisibleCount = 0;

	for (FPigWalker& W : Walkers)
	{
		if (!W.Pig)
		{
			continue;
		}

		// 실제 → 가상 위치, 그리고 가상 기준 방위각
		const FVector2D V = RealToVirtual(W.Pos);
		const float BearingDeg = FMath::RadiansToDegrees(FMath::Atan2(V.Y, V.X));
		const float AlphaDeg = FMath::Abs(FMath::UnwindDegrees(BearingDeg - ViewYaw));

		// 화각 안 = 완전 표시, 여유각 구간 = 페이드 (화각 가장자리에서 튀지 않게)
		const float FadeTarget = FMath::Clamp((Half + MarginDeg - AlphaDeg) / FMath::Max(MarginDeg, 0.001f), 0.f, 1.f);
		W.Visibility = FMath::FInterpTo(W.Visibility, FadeTarget, Dt, 10.f);

		if (AlphaDeg < Half)
		{
			++VisibleCount;
		}

		const bool bShow = W.Visibility > 0.01f;
		W.Pig->SetActorHiddenInGame(!bShow);
		if (!bShow)
		{
			continue;
		}

		// 움직이는 방향을 바라보고, 멈춰 있으면 플랫폼(관람객) 쪽을 바라봄
		const FVector2D VV = VecToVirtual(W.Velocity);
		const bool bMoving = VV.SizeSquared() > 0.0001f;
		const float FaceYaw = bMoving ? FMath::RadiansToDegrees(FMath::Atan2(VV.Y, VV.X)) : BearingDeg + 180.f;

		W.Pig->SetActorLocation(ToWorld(V, 0.f));
		W.Pig->SetActorRotation(FRotator(0.f, FaceYaw, 0.f));
		W.Pig->SetActorScale3D(FVector(FMath::Max(W.Visibility, 0.01f)));
		W.Pig->Animate(GetWorld()->GetTimeSeconds() + W.Id * 0.37f, bMoving);
	}
}

void APigVisualizer::DrawDebug(float ViewYaw) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector Eye(0.f, 0.f, EyeHeightCm);
	const float Half = FovDeg * 0.5f;

	// 시야 경계 (화각 좌우)
	for (float Off : { -Half, Half })
	{
		const FVector Dir = FRotator(0.f, ViewYaw + Off, 0.f).Vector();
		DrawDebugLine(World, Eye, Eye + Dir * 2000.f, FColor::Yellow, false, -1.f, 0, 3.f);
	}

	// 전시장 외곽선 (가상 공간에 φ 적용해서 표시)
	const FVector2D Corners[4] =
	{
		FVector2D(-VenueHalfSize.X, -VenueHalfSize.Y),
		FVector2D(VenueHalfSize.X, -VenueHalfSize.Y),
		FVector2D(VenueHalfSize.X, VenueHalfSize.Y),
		FVector2D(-VenueHalfSize.X, VenueHalfSize.Y),
	};
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector A = ToWorld(RealToVirtual(Corners[i]));
		const FVector B = ToWorld(RealToVirtual(Corners[(i + 1) % 4]));
		DrawDebugLine(World, A, B, FColor(255, 220, 90), false, -1.f, 0, 4.f);
	}

	// 바닥 격자 (2m 간격, 가상 공간에 고정)
	const float GridExtent = 12.f;
	for (float g = -GridExtent; g <= GridExtent; g += 2.f)
	{
		DrawDebugLine(World, ToWorld(FVector2D(g, -GridExtent)), ToWorld(FVector2D(g, GridExtent)), FColor(70, 70, 70), false, -1.f, 0, 1.f);
		DrawDebugLine(World, ToWorld(FVector2D(-GridExtent, g)), ToWorld(FVector2D(GridExtent, g)), FColor(70, 70, 70), false, -1.f, 0, 1.f);
	}

	// 플랫폼 원점 표시
	DrawDebugLine(World, ToWorld(FVector2D(-0.5f, 0.f), 3.f), ToWorld(FVector2D(0.5f, 0.f), 3.f), FColor::Red, false, -1.f, 0, 4.f);
	DrawDebugLine(World, ToWorld(FVector2D(0.f, -0.5f), 3.f), ToWorld(FVector2D(0.f, 0.5f), 3.f), FColor::Red, false, -1.f, 0, 4.f);
}

FVector2D APigVisualizer::VecToVirtual(const FVector2D& V) const
{
	// 방향 벡터 변환: 회전 φ, 축척 s (평행이동 없음)
	const float Phi = FMath::DegreesToRadians(PhiDeg);
	const float C = FMath::Cos(Phi);
	const float S = FMath::Sin(Phi);
	return FVector2D(C * V.X - S * V.Y, S * V.X + C * V.Y) * Scale;
}

FVector2D APigVisualizer::RealToVirtual(const FVector2D& Q) const
{
	// 플랫폼이 원점이므로 위치 변환 = 방향 변환
	return VecToVirtual(Q);
}

FVector2D APigVisualizer::RandomVenuePoint() const
{
	return FVector2D(
		FMath::FRandRange(-VenueHalfSize.X + 1.f, VenueHalfSize.X - 1.f),
		FMath::FRandRange(-VenueHalfSize.Y + 1.f, VenueHalfSize.Y - 1.f));
}
