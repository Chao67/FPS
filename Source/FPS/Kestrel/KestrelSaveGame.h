// Persistent stash + profile stats, saved between raids.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "KestrelLoot.h"
#include "KestrelSaveGame.generated.h"

UCLASS()
class FPS_API UKestrelSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** Items stored at home. */
	UPROPERTY(SaveGame)
	TArray<FKestrelItem> Stash;

	UPROPERTY(SaveGame)
	int32 Money = 25000;

	UPROPERTY(SaveGame)
	int32 RaidsExtracted = 0;

	UPROPERTY(SaveGame)
	int32 RaidsKIA = 0;

	UPROPERTY(SaveGame)
	int32 TotalKills = 0;

	UPROPERTY(SaveGame)
	int64 TotalExtractedValue = 0;

	/** Gear chosen at home to take into the next raid. */
	UPROPERTY(SaveGame)
	TArray<FKestrelItem> Loadout;

	static const FString SlotName;

	static UKestrelSaveGame* LoadOrCreate();
	void Save();
};
