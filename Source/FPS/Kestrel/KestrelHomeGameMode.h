// Home screen game mode: no pawn, mouse cursor, camera looking at the hideout scene.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "KestrelHomeGameMode.generated.h"

UCLASS()
class FPS_API AKestrelHomeGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AKestrelHomeGameMode();

protected:
	virtual void BeginPlay() override;
};
