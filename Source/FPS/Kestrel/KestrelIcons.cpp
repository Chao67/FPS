// Item picture renderer.

#include "KestrelIcons.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/KismetRenderingLibrary.h"

namespace
{
	const FVector GStudio(0.0f, 0.0f, -90000.0f);
}

bool UKestrelIconCache::EnsureStudio(UWorld* World)
{
	if (Studio && Capture && Subject) { return true; }
	if (!World) { return false; }

	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Studio = World->SpawnActor<AActor>(AActor::StaticClass(), FTransform(GStudio), P);
	if (!Studio) { return false; }

	USceneComponent* Root = NewObject<USceneComponent>(Studio, TEXT("Root"));
	Studio->SetRootComponent(Root);
	Root->RegisterComponent();
	Root->SetWorldLocation(GStudio);

	Subject = NewObject<UStaticMeshComponent>(Studio, TEXT("Subject"));
	Subject->SetupAttachment(Root);
	Subject->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Subject->SetCastShadow(false);
	Subject->RegisterComponent();

	Capture = NewObject<USceneCaptureComponent2D>(Studio, TEXT("Capture"));
	Capture->SetupAttachment(Root);
	Capture->bCaptureEveryFrame = false;
	Capture->bCaptureOnMovement = false;
	Capture->CaptureSource = ESceneCaptureSource::SCS_BaseColor;
	Capture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	Capture->FOVAngle = 30.0f;
	Capture->ShowOnlyComponents.Add(Subject);
	Capture->RegisterComponent();
	return true;
}

UTextureRenderTarget2D* UKestrelIconCache::Get(UWorld* World, const FString& MeshPath)
{
	if (TObjectPtr<UTextureRenderTarget2D>* Found = Icons.Find(MeshPath)) { return *Found; }
	if (Failed.Contains(MeshPath) || CapturesThisFrame >= 3) { return nullptr; }
	if (!EnsureStudio(World)) { return nullptr; }

	UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *MeshPath);
	if (!Mesh) { Failed.Add(MeshPath); return nullptr; }
	++CapturesThisFrame;

	UTextureRenderTarget2D* RT = UKismetRenderingLibrary::CreateRenderTarget2D(World, 192, 192, RTF_RGBA8, FLinearColor::Black);
	if (!RT) { Failed.Add(MeshPath); return nullptr; }

	// pose the item at a pleasant three-quarter angle and fit it to the frame
	Subject->SetStaticMesh(Mesh);
	Subject->SetWorldLocation(GStudio);
	Subject->SetWorldRotation(FRotator(-10.0f, 35.0f, 0.0f));
	Subject->UpdateBounds();
	const FBoxSphereBounds B = Subject->Bounds;
	const float Radius = FMath::Max(1.0f, B.SphereRadius);
	const float Dist = Radius / FMath::Tan(FMath::DegreesToRadians(Capture->FOVAngle * 0.5f)) * 1.05f;
	const FVector Dir = FVector(1.0f, 0.15f, 0.25f).GetSafeNormal();
	Capture->SetWorldLocation(B.Origin + Dir * Dist);
	Capture->SetWorldRotation((-Dir).Rotation());
	Capture->TextureTarget = RT;
	Capture->CaptureScene();

	Icons.Add(MeshPath, RT);
	return RT;
}
