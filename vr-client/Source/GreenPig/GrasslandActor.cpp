#include "GrasslandActor.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyAtmosphere.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AGrasslandActor::AGrasslandActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// 기본 도형 (에셋 추가 없이 사용). Plane 은 1m x 1m 기준.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	BaseMaterial = MatFinder.Object;

	Ground = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ground"));
	Ground->SetupAttachment(Root);
	Ground->SetStaticMesh(PlaneFinder.Object);
	Ground->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Ground->SetCastShadow(false);

	Tufts = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Tufts"));
	Tufts->SetupAttachment(Root);
	Tufts->SetStaticMesh(ConeFinder.Object);
	Tufts->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Tufts->SetCastShadow(false);
}

void AGrasslandActor::BeginPlay()
{
	Super::BeginPlay();

	BuildGround();
	BuildTufts();
	BuildLighting();
}

void AGrasslandActor::BuildGround()
{
	if (!Ground || !BaseMaterial)
	{
		return;
	}

	// Plane 한 변 = 스케일 값(m). 전체 한 변 = 2 * HalfSizeM
	const float Side = 2.f * HalfSizeM;
	Ground->SetRelativeLocation(FVector::ZeroVector);
	Ground->SetRelativeScale3D(FVector(Side, Side, 1.f));

	UMaterialInstanceDynamic* Dyn = UMaterialInstanceDynamic::Create(BaseMaterial, this);
	Dyn->SetVectorParameterValue(TEXT("Color"), GroundColor);
	Ground->SetMaterial(0, Dyn);
}

void AGrasslandActor::BuildTufts()
{
	if (!Tufts || !BaseMaterial || !Tufts->GetStaticMesh())
	{
		return;
	}

	UMaterialInstanceDynamic* Dyn = UMaterialInstanceDynamic::Create(BaseMaterial, this);
	Dyn->SetVectorParameterValue(TEXT("Color"), TuftColor);
	Tufts->SetMaterial(0, Dyn);

	Tufts->ClearInstances();

	const float SpreadCm = TuftSpreadM * 100.f;
	const float ClearCm = ClearRadiusM * 100.f;

	for (int32 i = 0; i < TuftCount; ++i)
	{
		FVector2D P;
		do
		{
			P = FVector2D(FMath::FRandRange(-SpreadCm, SpreadCm), FMath::FRandRange(-SpreadCm, SpreadCm));
		} while (P.SizeSquared() < ClearCm * ClearCm);

		const float Yaw = FMath::FRandRange(0.f, 360.f);
		const float S = FMath::FRandRange(0.6f, 1.3f);

		// 원뿔 메시(지름 100cm, 높이 100cm) → 약 15cm 폭, 35cm 높이의 풀 떨기
		const FTransform T(FRotator(0.f, Yaw, 0.f), FVector(P.X, P.Y, 17.f), FVector(S * 0.15f, S * 0.15f, S * 0.35f));
		Tufts->AddInstance(T);
	}
}

void AGrasslandActor::BuildLighting()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 이미 레벨에 있으면 중복 생성하지 않음
	FActorSpawnParameters Params;
	Params.Owner = this;

	if (!UGameplayStatics::GetActorOfClass(World, ADirectionalLight::StaticClass()))
	{
		World->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(), FVector::ZeroVector, FRotator(SunPitchDeg, SunYawDeg, 0.f), Params);
	}

	if (!UGameplayStatics::GetActorOfClass(World, ASkyAtmosphere::StaticClass()))
	{
		World->SpawnActor<ASkyAtmosphere>(ASkyAtmosphere::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
	}

	if (!UGameplayStatics::GetActorOfClass(World, ASkyLight::StaticClass()))
	{
		World->SpawnActor<ASkyLight>(ASkyLight::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
	}
}
