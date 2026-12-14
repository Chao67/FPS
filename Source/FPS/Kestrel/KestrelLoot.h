// Project KESTREL loot definitions: rarity tiers, container types and the item catalogue.

#pragma once

#include "CoreMinimal.h"
#include "KestrelLoot.generated.h"

/** Seven loot tiers, grey to black. */
UENUM(BlueprintType)
enum class EKestrelRarity : uint8
{
	Common,		// grey
	Uncommon,	// green
	Rare,		// blue
	Epic,		// purple
	Legendary,	// gold
	Mythic,		// red
	Anomalous	// black - the Origin Sample
};

/** What kind of container this is; decides search time, item count and loot bias. */
UENUM(BlueprintType)
enum class EKestrelContainer : uint8
{
	Crate,
	Medical,
	Filing,
	Research,
	Server,
	Weapon,
	Safe,
	Locker,
	Toolbox,
	Specimen,
	Body
};

/** What an item is used for. */
UENUM(BlueprintType)
enum class EKestrelItemKind : uint8
{
	Valuable,	// sell value only
	Helmet,
	Armor,
	Weapon,
	Ammo,
	Medical,
	Attachment,
	Key
};

/** One loot item. */
USTRUCT(BlueprintType)
struct FKestrelItem
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loot")
	FString Name;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loot")
	EKestrelItemKind Kind = EKestrelItemKind::Valuable;

	/** Protection level for helmets/armour (1-6), penetration level for ammo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loot")
	int32 Tier = 0;

	/** Current / max durability for helmets and armour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loot")
	float Durability = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loot")
	float MaxDurability = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loot")
	EKestrelRarity Rarity = EKestrelRarity::Common;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loot")
	int32 Value = 0;

	/** Backpack slots used. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Loot")
	int32 Size = 1;

	bool IsValid() const { return !Name.IsEmpty(); }
};

namespace KestrelLoot
{
	FPS_API FLinearColor RarityColor(EKestrelRarity Rarity);
	FPS_API FString RarityName(EKestrelRarity Rarity);
	FPS_API FString ContainerName(EKestrelContainer Type);

	/** Seconds to open / crack the container before items start revealing. */
	FPS_API float OpenTime(EKestrelContainer Type);

	/** Seconds to reveal one item of this rarity once the container is open. */
	FPS_API float RevealTime(EKestrelRarity Rarity);

	FPS_API void ItemCountRange(EKestrelContainer Type, int32& OutMin, int32& OutMax);

	/** Roll a rarity using the base table, biased by the container and scaled by difficulty. */
	FPS_API EKestrelRarity RollRarity(EKestrelContainer Type, float Difficulty, FRandomStream& Rng);

	/** Roll a full item for this container. */
	FPS_API FKestrelItem RollItem(EKestrelContainer Type, float Difficulty, FRandomStream& Rng);

	/** Roll a specific rarity of item (used by shelf pickups). */
	FPS_API FKestrelItem RollItemOfRarity(EKestrelRarity Rarity, EKestrelContainer Type, FRandomStream& Rng);

	FPS_API FString FormatValue(int32 Value);

	/** Make a helmet or armour piece of the given protection level (1-6). */
	FPS_API FKestrelItem MakeGear(EKestrelItemKind Kind, int32 Tier);

	/** Random gear of a kind within a tier range. */
	FPS_API FKestrelItem RollGear(EKestrelItemKind Kind, int32 MinTier, int32 MaxTier, FRandomStream& Rng);

	/** A random weapon / ammo item for a bot's bag. */
	FPS_API FKestrelItem RollOfKind(EKestrelItemKind Kind, FRandomStream& Rng);

	/** Fraction of damage a piece of gear absorbs (0 if broken). */
	FPS_API float GearProtection(const FKestrelItem& Gear);

	FPS_API FString KindName(EKestrelItemKind Kind);

	/** Raid settings chosen on the home screen (kept in memory across the level change). */
	FPS_API float& GlobalDifficulty();
	FPS_API bool& SquadFill();

	/** True only right after DEPLOY on the home screen; a raid started any other way goes home first. */
	FPS_API bool& DeployedFromHome();

	/** Grid footprint of an item in inventory cells (width x height). */
	FPS_API FIntPoint Footprint(const FKestrelItem& Item);
	FPS_API int32 Cells(const FKestrelItem& Item);

	/** Weight in kg. */
	FPS_API float Weight(const FKestrelItem& Item);

	/** Static mesh used to render the item's inventory picture. */
	FPS_API FString IconMesh(const FKestrelItem& Item);

	/** Build a catalogue item by its exact name (empty item if unknown). */
	FPS_API FKestrelItem MakeByName(const FString& Name);
}
