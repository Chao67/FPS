// A searchable loot container (crate, cabinet, safe, guard's bag...).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "KestrelLoot.h"
#include "KestrelLootContainer.generated.h"

class UStaticMeshComponent;
class UPointLightComponent;

UCLASS()
class FPS_API AKestrelLootContainer : public AActor
{
	GENERATED_BODY()

public:
	AKestrelLootContainer();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Small light used to make high-value containers (safes, specimen) easier to spot. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UPointLightComponent> AccentLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot")
	EKestrelContainer ContainerType = EKestrelContainer::Crate;

	/** 1 = normal raid. Higher values push loot into rarer tiers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot", meta=(ClampMin=0.5, ClampMax=3))
	float Difficulty = 1.0f;

	/** Optional label override for the HUD prompt. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Loot")
	FString DisplayName;

	/** Items rolled for this container (generated the first time it is opened). */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Loot")
	TArray<FKestrelItem> Items;

	/** How many items (from the front of Items) have been revealed so far. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Loot")
	int32 RevealedCount = 0;

	/** Reveal progress (seconds) on the item currently being searched. */
	float RevealProgress = 0.0f;

	/** Seconds spent opening; container is open once this reaches OpenTime. */
	float OpenProgress = 0.0f;

	bool bOpened = false;
	bool bGenerated = false;

	/** Pre-fill the container with specific items (used by guard bags). */
	void SetItems(const TArray<FKestrelItem>& InItems);

	void EnsureGenerated();
	FString GetLabel() const;
	float GetOpenTime() const { return KestrelLoot::OpenTime(ContainerType); }
	bool IsEmpty() const { return bGenerated && Items.Num() == 0; }

	/** Advance the search: returns true while still revealing. */
	bool TickReveal(float DeltaTime);

	/** Remove and return all revealed items that fit into FreeSlots. */
	TArray<FKestrelItem> TakeRevealed(int32 FreeSlots);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
};
