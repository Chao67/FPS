// Stand inside for a few seconds to extract and end the raid.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KestrelExtractionZone.generated.h"

class UBoxComponent;
class UPointLightComponent;

UCLASS()
class FPS_API AKestrelExtractionZone : public AActor
{
	GENERATED_BODY()

public:
	AKestrelExtractionZone();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UBoxComponent> Zone;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UPointLightComponent> Beacon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Extraction")
	FString ExitName = TEXT("Extraction");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Extraction", meta=(ClampMin=1, ClampMax=60))
	float ExtractTime = 8.0f;

	/** Seconds the raid summary stays up before the raid restarts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Extraction")
	float SummaryTime = 14.0f;

protected:
	virtual void Tick(float DeltaTime) override;

private:
	float Progress = 0.0f;
	bool bDone = false;
	FTimerHandle RestartTimer;
	void RestartRaid();
};
