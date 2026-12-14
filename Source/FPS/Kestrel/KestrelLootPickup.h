// A single loose loot item sitting on a shelf, bench or floor.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KestrelLoot.h"
#include "KestrelLootPickup.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class FPS_API AKestrelLootPickup : public AActor
{
	GENERATED_BODY()

public:
	AKestrelLootPickup();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UPointLightComponent> Glow;

	/** If Item.Name is empty, an item is rolled at BeginPlay using LootSource + Difficulty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot")
	FKestrelItem Item;

	/** Where the item would come from, used for the random roll. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot")
	EKestrelContainer LootSource = EKestrelContainer::Research;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot", meta=(ClampMin=0.5, ClampMax=3))
	float Difficulty = 1.0f;

	/** Chance (0-1) that this spawn point has anything on it at all. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot", meta=(ClampMin=0, ClampMax=1))
	float SpawnChance = 1.0f;

protected:
	virtual void BeginPlay() override;
};
