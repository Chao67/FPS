// Renders inventory pictures of item meshes with a hidden scene capture, once per mesh.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "KestrelIcons.generated.h"

class UTextureRenderTarget2D;
class USceneCaptureComponent2D;
class UStaticMeshComponent;

UCLASS()
class FPS_API UKestrelIconCache : public UObject
{
	GENERATED_BODY()

public:
	/** Picture for a static mesh path, or nullptr while it is still queued. */
	UTextureRenderTarget2D* Get(UWorld* World, const FString& MeshPath);

	/** Call once per frame to limit how many new pictures are rendered. */
	void NewFrame() { CapturesThisFrame = 0; }

private:
	bool EnsureStudio(UWorld* World);

	UPROPERTY()
	TMap<FString, TObjectPtr<UTextureRenderTarget2D>> Icons;

	UPROPERTY()
	TObjectPtr<AActor> Studio;

	UPROPERTY()
	TObjectPtr<USceneCaptureComponent2D> Capture;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Subject;

	TSet<FString> Failed;
	int32 CapturesThisFrame = 0;
};
