// Player / bot inventory: gear slots, chest rig, backpack, looting interaction and raid stats.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KestrelLoot.h"
#include "KestrelInventoryComponent.generated.h"

class AKestrelLootContainer;
class AKestrelLootPickup;

/** A short on-screen message ("+ Kestrelite Shard"). */
struct FKestrelToast
{
	FString Text;
	FLinearColor Color;
	float TimeLeft = 3.0f;
};

/** Where a picked-up item should go. */
enum class EKestrelStore : uint8
{
	Auto,		// equip if better gear, else the best section for it
	Backpack,
	Rig,
	Pockets,
	Secure
};

/** Inventory sections, used by drag and drop. */
enum class EKestrelSection : uint8
{
	None,
	Container,
	Gear,
	Rig,
	Pockets,
	Backpack,
	Secure
};

UCLASS(ClassGroup=(Kestrel), meta=(BlueprintSpawnableComponent))
class FPS_API UKestrelInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UKestrelInventoryComponent();

	/** Backpack capacity in slots. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Inventory")
	int32 Capacity = 20;

	/** Chest rig slots (1-slot items only: ammo, meds, keys, small valuables). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Inventory")
	int32 RigCapacity = 12;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Inventory")
	int32 PocketCapacity = 5;

	/** Items in the secure container survive death. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Inventory")
	int32 SecureCapacity = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Inventory")
	float MaxWeight = 70.0f;

	/** How far the player can reach to loot (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Inventory")
	float InteractRange = 260.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Inventory")
	TArray<FKestrelItem> Items;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Inventory")
	TArray<FKestrelItem> Rig;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Inventory")
	TArray<FKestrelItem> Pockets;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Inventory")
	TArray<FKestrelItem> Secure;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Gear")
	FKestrelItem Helmet;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Gear")
	FKestrelItem Armor;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Gear")
	FKestrelItem PrimaryWeapon;

	// --- raid stats (match total) ---
	int32 Kills = 0;
	int32 ContainersSearched = 0;
	int32 ItemsLooted = 0;
	float RaidStartTime = 0.0f;

	/** 0 = in raid, 1 = extracted, 2 = killed in action. */
	int32 RaidResult = 0;
	float RaidEndTime = 0.0f;
	int32 FinalValue = 0;
	TArray<FKestrelItem> FinalItems;

	/** Extraction countdown shown on the HUD (<0 = not extracting). */
	float ExtractCountdown = -1.0f;
	FString ExtractName;

	// --- hit markers ---
	float LastHitTime = -10.0f;
	bool bLastHitKill = false;
	bool bLastHitHead = false;
	void RegisterHit(bool bHead, bool bKill) { LastHitTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f; bLastHitHead = bHead; bLastHitKill = bKill; }

	// --- core ---
	float AbsorbDamage(float Damage, bool bHead);
	bool AddItem(const FKestrelItem& Item, bool bAnnounce = true, EKestrelStore Store = EKestrelStore::Auto);
	TArray<FKestrelItem> GetAllCarried() const;
	void FinishRaid(bool bExtracted);
	void AddToast(const FString& Text, const FLinearColor& Color);

	// --- input ---
	void InteractPressed();
	void InteractReleased();
	void PickupFocused(bool bToRig);
	void ToggleBackpack();
	void ToggleMap() { bMapOpen = !bMapOpen; if (bMapOpen) { bBackpackOpen = false; OpenContainer.Reset(); } UpdateCursorMode(); }

	/** Map waypoints (max 3, oldest replaced). */
	TArray<FVector> Markers;
	void AddMarker(const FVector& Where);
	void RemoveMarkerNear(const FVector& Where, float Radius);
	/** Mark the spot the player is looking at (Z / middle mouse). */
	void PingLook();
	bool IsMapOpen() const { return bMapOpen; }

	// --- loot screen clicks (called by the HUD) ---
	void TakeContainerItem(int32 Index, EKestrelStore Store);
	void TakeAllFromContainer();
	void MoveBackpackToRig(int32 Index);
	void MoveRigToBackpack(int32 Index);
	void DropBackpackItem(int32 Index);
	void DropRigItem(int32 Index);
	void UnequipSlot(int32 Slot); // 0 helmet, 1 armour, 2 weapon
	void CloseUI();

	/** Drag and drop: move an item between sections. Returns false if it does not fit. */
	bool MoveItem(EKestrelSection From, int32 Index, EKestrelSection To);
	void DropItem(EKestrelSection From, int32 Index);
	TArray<FKestrelItem>* SectionItems(EKestrelSection S);
	int32 UsedCells(EKestrelSection S) const;
	int32 CapacityOf(EKestrelSection S) const;
	bool Fits(EKestrelSection S, const FKestrelItem& Item) const;
	float TotalWeight() const;

	// --- read by the HUD ---
	int32 UsedSlots() const;
	int32 UsedRigSlots() const { return UsedCells(EKestrelSection::Rig); }
	int32 TotalValue() const;
	bool IsBackpackOpen() const { return bBackpackOpen; }
	bool IsUIOpen() const { return bBackpackOpen || OpenContainer.IsValid() || bMapOpen; }
	AActor* GetFocusActor() const { return FocusActor.Get(); }
	AKestrelLootContainer* GetOpenContainer() const { return OpenContainer.Get(); }
	AKestrelLootContainer* GetOpeningContainer() const { return bHoldingInteract ? OpeningContainer.Get() : nullptr; }
	const TArray<FKestrelToast>& GetToasts() const { return Toasts; }

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void UpdateFocus();
	void UpdateCursorMode();
	bool GetView(FVector& OutLoc, FRotator& OutRot) const;
	void OpenContainerNow(AKestrelLootContainer* C);
	void SpawnDroppedItem(const FKestrelItem& Item);
	bool FitsRig(const FKestrelItem& Item) const { return Fits(EKestrelSection::Rig, Item); }

	TWeakObjectPtr<AActor> FocusActor;
	TWeakObjectPtr<AKestrelLootContainer> OpeningContainer;
	TWeakObjectPtr<AKestrelLootContainer> OpenContainer;

	bool bHoldingInteract = false;
	bool bBackpackOpen = false;
	bool bCursorMode = false;
	bool bMapOpen = false;

	TArray<FKestrelToast> Toasts;
};
