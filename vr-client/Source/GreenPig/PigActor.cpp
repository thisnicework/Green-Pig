#include "PigActor.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

APigActor::APigActor()
{
	PrimaryActorTick.bCanEverTick = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Pivot = CreateDefaultSubobject<USceneComponent>(TEXT("Pivot"));
	Pivot->SetupAttachment(RootComponent);

	// 엔진 기본 도형 (추가 에셋 없이 사용). 기본 크기는 지름/높이 100cm.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	SphereMesh = SphereFinder.Object;
	CylinderMesh = CylinderFinder.Object;
	ConeMesh = ConeFinder.Object;
	BaseMaterial = MatFinder.Object;

	// pig 좌표계: 앞(+X)이 머리 방향, 바닥은 Z=0, 키 약 90cm
	BodyParts.Add(AddPart(TEXT("Body"), SphereMesh, FVector(0.f, 0.f, 50.f), FRotator::ZeroRotator, FVector(0.85f, 0.55f, 0.5f)));
	BodyParts.Add(AddPart(TEXT("Head"), SphereMesh, FVector(46.f, 0.f, 62.f), FRotator::ZeroRotator, FVector(0.42f, 0.40f, 0.40f)));
	BodyParts.Add(AddPart(TEXT("Snout"), CylinderMesh, FVector(68.f, 0.f, 56.f), FRotator(90.f, 0.f, 0.f), FVector(0.20f, 0.20f, 0.16f)));
	BodyParts.Add(AddPart(TEXT("EarL"), ConeMesh, FVector(40.f, -16.f, 84.f), FRotator::ZeroRotator, FVector(0.20f, 0.20f, 0.22f)));
	BodyParts.Add(AddPart(TEXT("EarR"), ConeMesh, FVector(40.f, 16.f, 84.f), FRotator::ZeroRotator, FVector(0.20f, 0.20f, 0.22f)));
	BodyParts.Add(AddPart(TEXT("Tail"), SphereMesh, FVector(-44.f, 0.f, 62.f), FRotator::ZeroRotator, FVector(0.10f, 0.10f, 0.10f)));

	LegParts.Add(AddPart(TEXT("LegFL"), CylinderMesh, FVector(28.f, -16.f, 15.f), FRotator::ZeroRotator, FVector(0.12f, 0.12f, 0.30f)));
	LegParts.Add(AddPart(TEXT("LegFR"), CylinderMesh, FVector(28.f, 16.f, 15.f), FRotator::ZeroRotator, FVector(0.12f, 0.12f, 0.30f)));
	LegParts.Add(AddPart(TEXT("LegBL"), CylinderMesh, FVector(-28.f, -16.f, 15.f), FRotator::ZeroRotator, FVector(0.12f, 0.12f, 0.30f)));
	LegParts.Add(AddPart(TEXT("LegBR"), CylinderMesh, FVector(-28.f, 16.f, 15.f), FRotator::ZeroRotator, FVector(0.12f, 0.12f, 0.30f)));

	EyeParts.Add(AddPart(TEXT("EyeL"), SphereMesh, FVector(60.f, -10.f, 68.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.05f)));
	EyeParts.Add(AddPart(TEXT("EyeR"), SphereMesh, FVector(60.f, 10.f, 68.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.05f)));
}

UStaticMeshComponent* APigActor::AddPart(const TCHAR* Name, UStaticMesh* Mesh, const FVector& Location, const FRotator& Rotation, const FVector& Scale)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(Pivot);
	if (Mesh)
	{
		Part->SetStaticMesh(Mesh);
	}
	Part->SetRelativeLocation(Location);
	Part->SetRelativeRotation(Rotation);
	Part->SetRelativeScale3D(Scale);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	return Part;
}

void APigActor::SetPigColor(const FLinearColor& BodyColor)
{
	const FLinearColor LegColor = BodyColor * 0.72f;
	const FLinearColor EyeColor(0.02f, 0.02f, 0.02f);

	for (UStaticMeshComponent* Part : BodyParts)
	{
		ApplyColor(Part, BodyColor);
	}
	for (UStaticMeshComponent* Part : LegParts)
	{
		ApplyColor(Part, LegColor);
	}
	for (UStaticMeshComponent* Part : EyeParts)
	{
		ApplyColor(Part, EyeColor);
	}
}

void APigActor::ApplyColor(UStaticMeshComponent* Part, const FLinearColor& Color)
{
	if (!Part || !BaseMaterial)
	{
		return;
	}
	// 기본 도형 머티리얼의 "Color" 파라미터 이름이 다르면 여기만 수정
	UMaterialInstanceDynamic* Dyn = UMaterialInstanceDynamic::Create(BaseMaterial, this);
	Dyn->SetVectorParameterValue(TEXT("Color"), Color);
	Part->SetMaterial(0, Dyn);
}

void APigActor::Animate(float Time, bool bMoving)
{
	const float Bob = bMoving ? FMath::Abs(FMath::Sin(Time * 8.f)) * 3.f : 0.f;
	Pivot->SetRelativeLocation(FVector(0.f, 0.f, Bob));
}
