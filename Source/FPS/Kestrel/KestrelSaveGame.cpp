// Persistent stash + profile stats.

#include "KestrelSaveGame.h"
#include "Kismet/GameplayStatics.h"

const FString UKestrelSaveGame::SlotName = TEXT("KestrelProfile");

UKestrelSaveGame* UKestrelSaveGame::LoadOrCreate()
{
	if (UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		if (UKestrelSaveGame* Loaded = Cast<UKestrelSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0)))
		{
			return Loaded;
		}
	}
	return Cast<UKestrelSaveGame>(UGameplayStatics::CreateSaveGameObject(UKestrelSaveGame::StaticClass()));
}

void UKestrelSaveGame::Save()
{
	UGameplayStatics::SaveGameToSlot(this, SlotName, 0);
}
