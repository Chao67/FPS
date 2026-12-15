// Project KESTREL loot definitions.

#include "KestrelLoot.h"

namespace
{
	// container bit masks used to say where an item is likely to be found
	enum : uint32
	{
		C_Crate    = 1 << (uint8)EKestrelContainer::Crate,
		C_Medical  = 1 << (uint8)EKestrelContainer::Medical,
		C_Filing   = 1 << (uint8)EKestrelContainer::Filing,
		C_Research = 1 << (uint8)EKestrelContainer::Research,
		C_Server   = 1 << (uint8)EKestrelContainer::Server,
		C_Weapon   = 1 << (uint8)EKestrelContainer::Weapon,
		C_Safe     = 1 << (uint8)EKestrelContainer::Safe,
		C_Locker   = 1 << (uint8)EKestrelContainer::Locker,
		C_Toolbox  = 1 << (uint8)EKestrelContainer::Toolbox,
		C_Specimen = 1 << (uint8)EKestrelContainer::Specimen,
		C_Body     = 1 << (uint8)EKestrelContainer::Body,
		C_Any      = 0xFFFFFFFF
	};

	struct FCatalogEntry
	{
		const TCHAR* Name;
		EKestrelRarity Rarity;
		int32 Value;
		int32 Size;
		uint32 Where;
		EKestrelItemKind Kind = EKestrelItemKind::Valuable;
		int32 Tier = 0;
	};

	using K = EKestrelItemKind;
	using R = EKestrelRarity;

	const FCatalogEntry GCatalog[] =
	{
		// ---------- Valuables ----------
		{ TEXT("Scrap Metal"),            R::Common,    120, 1, C_Crate | C_Toolbox | C_Locker },
		{ TEXT("AA Batteries"),           R::Common,     90, 1, C_Any },
		{ TEXT("Copper Cable"),           R::Common,    150, 1, C_Toolbox | C_Server | C_Crate },
		{ TEXT("Lab Gloves"),             R::Common,     60, 1, C_Medical | C_Research | C_Locker },
		{ TEXT("Canned Food"),            R::Common,     80, 1, C_Crate | C_Locker | C_Body },
		{ TEXT("Duct Tape"),              R::Common,    110, 1, C_Toolbox | C_Crate },
		{ TEXT("Instant Coffee"),         R::Common,     70, 1, C_Locker | C_Filing },
		{ TEXT("Screwdriver Set"),        R::Common,    130, 1, C_Toolbox },
		{ TEXT("Glass Beakers"),          R::Common,    100, 1, C_Research | C_Medical },
		{ TEXT("Shift Reports"),          R::Common,     50, 1, C_Filing },
		{ TEXT("Circuit Board"),          R::Uncommon,  520, 1, C_Server | C_Toolbox },
		{ TEXT("Multimeter"),             R::Uncommon,  420, 1, C_Toolbox },
		{ TEXT("Gas Mask Filter"),        R::Uncommon,  350, 1, C_Locker | C_Crate | C_Medical },
		{ TEXT("Encrypted USB"),          R::Uncommon,  500, 1, C_Filing | C_Server },
		{ TEXT("Research Data Drive"),    R::Rare,     1400, 1, C_Research | C_Server | C_Filing },
		{ TEXT("Server Disk"),            R::Rare,     1600, 1, C_Server },
		{ TEXT("Sealed Sample Vial"),     R::Rare,     1800, 1, C_Research | C_Specimen | C_Medical },
		{ TEXT("Graphics Card"),          R::Rare,     2400, 1, C_Server },
		{ TEXT("Encrypted Research Tablet"), R::Epic,  5200, 1, C_Research | C_Filing | C_Safe },
		{ TEXT("Cryo-Sealed Specimen"),   R::Epic,     6500, 2, C_Specimen | C_Research },
		{ TEXT("Prototype Weapon Parts"), R::Epic,     5800, 2, C_Weapon | C_Safe },
		{ TEXT("Military Radio"),         R::Epic,     4800, 2, C_Locker | C_Weapon | C_Body },
		{ TEXT("Prototype Energy Cell"),  R::Legendary, 18000, 2, C_Research | C_Safe | C_Specimen },
		{ TEXT("Kestrelite Shard"),       R::Legendary, 25000, 1, C_Specimen | C_Safe | C_Research },
		{ TEXT("Director's Briefcase"),   R::Legendary, 22000, 2, C_Safe | C_Filing },
		{ TEXT("Stabilised Kestrelite Core"), R::Mythic, 80000, 2, C_Specimen | C_Safe },
		{ TEXT("Live Specimen Canister"), R::Mythic,   95000, 3, C_Specimen },
		{ TEXT("The Origin Sample"),      R::Anomalous, 500000, 1, C_Safe | C_Specimen },

		// ---------- Medical ----------
		{ TEXT("Bandage"),                R::Common,     95, 1, C_Medical | C_Body | C_Locker, K::Medical },
		{ TEXT("Painkillers"),            R::Uncommon,  300, 1, C_Medical, K::Medical },
		{ TEXT("Field Medkit"),           R::Uncommon,  450, 1, C_Medical | C_Body | C_Locker, K::Medical },
		{ TEXT("Surgical Kit"),           R::Rare,     1500, 2, C_Medical, K::Medical },
		{ TEXT("Military Trauma Kit"),    R::Epic,     4200, 2, C_Medical | C_Safe, K::Medical },

		// ---------- Keys ----------
		{ TEXT("Blue Keycard"),           R::Uncommon,  600, 1, C_Filing | C_Locker | C_Body, K::Key },
		{ TEXT("Red Keycard"),            R::Epic,     7000, 1, C_Safe | C_Filing | C_Body, K::Key },

		// ---------- Attachments ----------
		{ TEXT("Red Dot Sight"),          R::Uncommon,  900, 1, C_Weapon | C_Body, K::Attachment },
		{ TEXT("Vertical Grip"),          R::Uncommon,  700, 1, C_Weapon | C_Toolbox, K::Attachment },
		{ TEXT("Holo Sight"),             R::Rare,     1900, 1, C_Weapon, K::Attachment },
		{ TEXT("Suppressor"),             R::Rare,     2100, 1, C_Weapon | C_Body, K::Attachment },
		{ TEXT("Extended Magazine"),      R::Rare,     1700, 1, C_Weapon | C_Body, K::Attachment },
		{ TEXT("4x Combat Scope"),        R::Epic,     5500, 1, C_Weapon | C_Safe, K::Attachment },
		{ TEXT("8x Sniper Scope"),        R::Legendary, 14000, 1, C_Weapon | C_Safe, K::Attachment },

		// ---------- Helmets (Tier = protection level) ----------
		{ TEXT("Lv1 Bump Cap"),           R::Common,    300, 1, C_Locker | C_Crate | C_Body, K::Helmet, 1 },
		{ TEXT("Lv2 Riot Helmet"),        R::Uncommon,  900, 1, C_Locker | C_Weapon | C_Body, K::Helmet, 2 },
		{ TEXT("Lv3 Combat Helmet"),      R::Rare,     2600, 1, C_Weapon | C_Body | C_Locker, K::Helmet, 3 },
		{ TEXT("Lv4 Ballistic Helmet"),   R::Epic,     7500, 1, C_Weapon | C_Safe | C_Body, K::Helmet, 4 },
		{ TEXT("Lv5 Assault Helmet"),     R::Legendary, 21000, 1, C_Weapon | C_Safe, K::Helmet, 5 },
		{ TEXT("Lv6 Heavy Visor Helmet"), R::Mythic,   60000, 1, C_Safe | C_Weapon, K::Helmet, 6 },

		// ---------- Body armour ----------
		{ TEXT("Lv1 Soft Vest"),          R::Common,    400, 2, C_Locker | C_Crate | C_Body, K::Armor, 1 },
		{ TEXT("Lv2 Police Vest"),        R::Uncommon, 1200, 2, C_Locker | C_Weapon | C_Body, K::Armor, 2 },
		{ TEXT("Lv3 Plate Carrier"),      R::Rare,     3500, 3, C_Weapon | C_Body | C_Locker, K::Armor, 3 },
		{ TEXT("Lv4 Ceramic Armour"),     R::Epic,     9500, 3, C_Weapon | C_Safe | C_Body, K::Armor, 4 },
		{ TEXT("Lv5 Assault Armour"),     R::Legendary, 26000, 3, C_Weapon | C_Safe, K::Armor, 5 },
		{ TEXT("Lv6 Juggernaut Armour"),  R::Mythic,   70000, 4, C_Safe | C_Weapon, K::Armor, 6 },

		// ---------- Weapons ----------
		{ TEXT("M1911 Pistol"),           R::Common,    600, 2, C_Weapon | C_Locker | C_Body, K::Weapon },
		{ TEXT("Desert Eagle"),           R::Rare,     3800, 2, C_Weapon | C_Safe | C_Body, K::Weapon },
		{ TEXT("SCAR-H Rifle"),           R::Epic,    12000, 4, C_Weapon | C_Safe | C_Body, K::Weapon },
		{ TEXT("G18 Pistol"),             R::Uncommon, 1500, 2, C_Weapon | C_Locker | C_Body, K::Weapon },
		{ TEXT("MP5 SMG"),                R::Rare,     4200, 3, C_Weapon | C_Body, K::Weapon },
		{ TEXT("AKM Rifle"),              R::Rare,     5200, 4, C_Weapon | C_Body, K::Weapon },
		{ TEXT("M4A1 Rifle"),             R::Epic,     8800, 4, C_Weapon | C_Body | C_Safe, K::Weapon },
		{ TEXT("SR-25 Marksman Rifle"),   R::Legendary, 19000, 5, C_Weapon | C_Safe, K::Weapon },
		{ TEXT("AWM Sniper Rifle"),       R::Mythic,   52000, 5, C_Weapon | C_Safe, K::Weapon },
		{ TEXT("Prototype Rifle"),        R::Mythic,   70000, 4, C_Weapon | C_Safe | C_Specimen, K::Weapon },

		// ---------- Ammo (Tier = penetration level) ----------
		{ TEXT("9x19 FMJ"),               R::Common,    150, 1, C_Weapon | C_Body | C_Crate | C_Locker, K::Ammo, 1 },
		{ TEXT("5.45x39 PS"),             R::Common,    200, 1, C_Weapon | C_Body | C_Crate, K::Ammo, 2 },
		{ TEXT("5.56x45 M855"),           R::Uncommon,  380, 1, C_Weapon | C_Body | C_Crate, K::Ammo, 3 },
		{ TEXT("7.62x39 BP"),             R::Uncommon,  420, 1, C_Weapon | C_Body, K::Ammo, 3 },
		{ TEXT("5.56x45 M855A1"),         R::Rare,     1100, 1, C_Weapon | C_Body, K::Ammo, 4 },
		{ TEXT("7.62x51 M80"),            R::Rare,     1300, 1, C_Weapon | C_Body, K::Ammo, 4 },
		{ TEXT("5.56x45 M995 AP"),        R::Epic,     3200, 1, C_Weapon | C_Safe, K::Ammo, 5 },
		{ TEXT("7.62x51 M61 AP"),         R::Epic,     4100, 1, C_Weapon | C_Safe, K::Ammo, 5 },
		{ TEXT(".338 Lapua AP"),          R::Legendary, 9000, 1, C_Weapon | C_Safe, K::Ammo, 6 },
	};

	// base drop weights (percent) for Common..Mythic; Anomalous is rolled separately
	const float GBaseWeights[6] = { 50.0f, 28.0f, 14.0f, 6.0f, 1.7f, 0.3f };

	void ContainerBias(EKestrelContainer Type, float OutMul[6])
	{
		for (int32 i = 0; i < 6; ++i) { OutMul[i] = 1.0f; }

		switch (Type)
		{
		case EKestrelContainer::Crate:    OutMul[0] = 1.4f; OutMul[2] = 0.7f; OutMul[3] = 0.4f; OutMul[4] = 0.3f; OutMul[5] = 0.2f; break;
		case EKestrelContainer::Toolbox:  OutMul[0] = 1.3f; OutMul[1] = 1.3f; OutMul[3] = 0.5f; OutMul[4] = 0.3f; OutMul[5] = 0.1f; break;
		case EKestrelContainer::Locker:   OutMul[1] = 1.3f; OutMul[3] = 0.7f; OutMul[4] = 0.5f; OutMul[5] = 0.3f; break;
		case EKestrelContainer::Medical:  OutMul[1] = 1.6f; OutMul[2] = 1.2f; break;
		case EKestrelContainer::Filing:   OutMul[1] = 1.3f; OutMul[2] = 1.3f; OutMul[3] = 1.2f; break;
		case EKestrelContainer::Research: OutMul[0] = 0.6f; OutMul[2] = 1.8f; OutMul[3] = 1.8f; OutMul[4] = 1.5f; break;
		case EKestrelContainer::Server:   OutMul[0] = 0.7f; OutMul[2] = 2.0f; OutMul[3] = 1.2f; break;
		case EKestrelContainer::Weapon:   OutMul[1] = 1.5f; OutMul[2] = 1.6f; OutMul[3] = 1.6f; OutMul[5] = 1.5f; break;
		case EKestrelContainer::Safe:     OutMul[0] = 0.2f; OutMul[1] = 0.6f; OutMul[2] = 1.6f; OutMul[3] = 3.0f; OutMul[4] = 4.0f; OutMul[5] = 3.0f; break;
		case EKestrelContainer::Specimen: OutMul[0] = 0.3f; OutMul[2] = 2.0f; OutMul[3] = 2.5f; OutMul[4] = 3.0f; OutMul[5] = 5.0f; break;
		case EKestrelContainer::Body:     OutMul[1] = 1.4f; OutMul[3] = 0.8f; OutMul[4] = 0.5f; OutMul[5] = 0.2f; break;
		default: break;
		}
	}

	float GearMaxDurability(EKestrelItemKind Kind, int32 Tier)
	{
		return Kind == EKestrelItemKind::Helmet ? 20.0f + 10.0f * Tier : 40.0f + 15.0f * Tier;
	}

	FKestrelItem MakeItem(const FCatalogEntry& E)
	{
		FKestrelItem Item;
		Item.Name = E.Name;
		Item.Rarity = E.Rarity;
		Item.Value = E.Value;
		Item.Size = E.Size;
		Item.Kind = E.Kind;
		Item.Tier = E.Tier;
		if (E.Kind == EKestrelItemKind::Helmet || E.Kind == EKestrelItemKind::Armor)
		{
			Item.MaxDurability = GearMaxDurability(E.Kind, E.Tier);
			Item.Durability = Item.MaxDurability;
		}
		return Item;
	}
}

FLinearColor KestrelLoot::RarityColor(EKestrelRarity Rarity)
{
	switch (Rarity)
	{
	case EKestrelRarity::Common:    return FLinearColor(0.62f, 0.64f, 0.66f);
	case EKestrelRarity::Uncommon:  return FLinearColor(0.30f, 0.78f, 0.33f);
	case EKestrelRarity::Rare:      return FLinearColor(0.25f, 0.55f, 1.00f);
	case EKestrelRarity::Epic:      return FLinearColor(0.68f, 0.33f, 0.98f);
	case EKestrelRarity::Legendary: return FLinearColor(1.00f, 0.78f, 0.15f);
	case EKestrelRarity::Mythic:    return FLinearColor(1.00f, 0.20f, 0.18f);
	case EKestrelRarity::Anomalous: return FLinearColor(0.10f, 0.10f, 0.12f);
	default:                        return FLinearColor::White;
	}
}

FString KestrelLoot::RarityName(EKestrelRarity Rarity)
{
	switch (Rarity)
	{
	case EKestrelRarity::Common:    return TEXT("Common");
	case EKestrelRarity::Uncommon:  return TEXT("Uncommon");
	case EKestrelRarity::Rare:      return TEXT("Rare");
	case EKestrelRarity::Epic:      return TEXT("Epic");
	case EKestrelRarity::Legendary: return TEXT("Legendary");
	case EKestrelRarity::Mythic:    return TEXT("Mythic");
	case EKestrelRarity::Anomalous: return TEXT("Anomalous");
	default:                        return TEXT("?");
	}
}

FString KestrelLoot::ContainerName(EKestrelContainer Type)
{
	switch (Type)
	{
	case EKestrelContainer::Crate:    return TEXT("Supply Crate");
	case EKestrelContainer::Medical:  return TEXT("Medical Cabinet");
	case EKestrelContainer::Filing:   return TEXT("Filing Cabinet");
	case EKestrelContainer::Research: return TEXT("Research Case");
	case EKestrelContainer::Server:   return TEXT("Server Drive Bay");
	case EKestrelContainer::Weapon:   return TEXT("Weapon Case");
	case EKestrelContainer::Safe:     return TEXT("Safe");
	case EKestrelContainer::Locker:   return TEXT("Personal Locker");
	case EKestrelContainer::Toolbox:  return TEXT("Toolbox");
	case EKestrelContainer::Specimen: return TEXT("Specimen Container");
	case EKestrelContainer::Body:     return TEXT("Guard's Bag");
	default:                          return TEXT("Container");
	}
}

float KestrelLoot::OpenTime(EKestrelContainer Type)
{
	// only safes and specimen containers need cracking; everything else opens straight away
	switch (Type)
	{
	case EKestrelContainer::Safe:     return 4.0f;
	case EKestrelContainer::Specimen: return 2.5f;
	default:                          return 0.0f;
	}
}

float KestrelLoot::RevealTime(EKestrelRarity Rarity)
{
	switch (Rarity)
	{
	case EKestrelRarity::Common:    return 0.45f;
	case EKestrelRarity::Uncommon:  return 0.65f;
	case EKestrelRarity::Rare:      return 0.9f;
	case EKestrelRarity::Epic:      return 1.3f;
	case EKestrelRarity::Legendary: return 1.9f;
	case EKestrelRarity::Mythic:    return 2.6f;
	case EKestrelRarity::Anomalous: return 4.0f;
	default:                        return 0.5f;
	}
}

void KestrelLoot::ItemCountRange(EKestrelContainer Type, int32& OutMin, int32& OutMax)
{
	switch (Type)
	{
	case EKestrelContainer::Safe:     OutMin = 2; OutMax = 4; break;
	case EKestrelContainer::Specimen: OutMin = 1; OutMax = 3; break;
	case EKestrelContainer::Crate:    OutMin = 2; OutMax = 5; break;
	case EKestrelContainer::Body:     OutMin = 2; OutMax = 4; break;
	case EKestrelContainer::Filing:   OutMin = 1; OutMax = 4; break;
	default:                          OutMin = 1; OutMax = 4; break;
	}
}

EKestrelRarity KestrelLoot::RollRarity(EKestrelContainer Type, float Difficulty, FRandomStream& Rng)
{
	// the Origin Sample: about 0.1% per raid, only in safes and specimen containers
	if ((Type == EKestrelContainer::Safe || Type == EKestrelContainer::Specimen) && Rng.FRand() < 0.00025f * FMath::Max(0.5f, Difficulty))
	{
		return EKestrelRarity::Anomalous;
	}

	float Mul[6];
	ContainerBias(Type, Mul);

	// higher difficulty pushes weight into the upper tiers
	const float D = FMath::Clamp(Difficulty * GlobalDifficulty(), 0.5f, 3.0f);
	float W[6];
	float Total = 0.0f;
	for (int32 i = 0; i < 6; ++i)
	{
		const float TierScale = (i >= 3) ? FMath::Pow(D, 0.8f) : (i == 0 ? 1.0f / D : 1.0f);
		W[i] = GBaseWeights[i] * Mul[i] * TierScale;
		Total += W[i];
	}

	float Pick = Rng.FRand() * Total;
	for (int32 i = 0; i < 6; ++i)
	{
		if (Pick < W[i]) { return (EKestrelRarity)i; }
		Pick -= W[i];
	}
	return EKestrelRarity::Common;
}

FKestrelItem KestrelLoot::RollItemOfRarity(EKestrelRarity Rarity, EKestrelContainer Type, FRandomStream& Rng)
{
	const uint32 Bit = 1u << (uint8)Type;

	TArray<const FCatalogEntry*> Matches;
	TArray<const FCatalogEntry*> AnyOfRarity;
	for (const FCatalogEntry& E : GCatalog)
	{
		if (E.Rarity != Rarity) { continue; }
		AnyOfRarity.Add(&E);
		if (E.Where & Bit) { Matches.Add(&E); }
	}

	const TArray<const FCatalogEntry*>& Pool = Matches.Num() > 0 ? Matches : AnyOfRarity;
	if (Pool.Num() == 0)
	{
		return MakeItem(GCatalog[0]);
	}
	return MakeItem(*Pool[Rng.RandRange(0, Pool.Num() - 1)]);
}

FKestrelItem KestrelLoot::RollItem(EKestrelContainer Type, float Difficulty, FRandomStream& Rng)
{
	return RollItemOfRarity(RollRarity(Type, Difficulty, Rng), Type, Rng);
}

FString KestrelLoot::FormatValue(int32 Value)
{
	FString Digits = FString::FromInt(FMath::Abs(Value));
	FString Out;
	int32 Count = 0;
	for (int32 i = Digits.Len() - 1; i >= 0; --i)
	{
		Out.InsertAt(0, Digits[i]);
		if (++Count % 3 == 0 && i > 0) { Out.InsertAt(0, TEXT(',')); }
	}
	return TEXT("$") + Out;
}

FKestrelItem KestrelLoot::MakeGear(EKestrelItemKind Kind, int32 Tier)
{
	Tier = FMath::Clamp(Tier, 1, 6);
	for (const FCatalogEntry& E : GCatalog)
	{
		if (E.Kind == Kind && E.Tier == Tier) { return MakeItem(E); }
	}
	return FKestrelItem();
}

FKestrelItem KestrelLoot::RollGear(EKestrelItemKind Kind, int32 MinTier, int32 MaxTier, FRandomStream& Rng)
{
	FKestrelItem Item = MakeGear(Kind, Rng.RandRange(FMath::Min(MinTier, MaxTier), FMath::Max(MinTier, MaxTier)));
	if (Item.MaxDurability > 0.0f)
	{
		// bots' gear is a bit worn
		Item.Durability = Item.MaxDurability * Rng.FRandRange(0.55f, 1.0f);
	}
	return Item;
}

FKestrelItem KestrelLoot::RollOfKind(EKestrelItemKind Kind, FRandomStream& Rng)
{
	// weight by rarity so common entries are picked more often
	TArray<const FCatalogEntry*> Pool;
	TArray<float> Weights;
	float Total = 0.0f;
	for (const FCatalogEntry& E : GCatalog)
	{
		if (E.Kind != Kind || E.Rarity == EKestrelRarity::Anomalous) { continue; }
		const float W = GBaseWeights[FMath::Min((int32)E.Rarity, 5)];
		Pool.Add(&E);
		Weights.Add(W);
		Total += W;
	}
	if (Pool.Num() == 0) { return FKestrelItem(); }

	float Pick = Rng.FRand() * Total;
	for (int32 i = 0; i < Pool.Num(); ++i)
	{
		if (Pick < Weights[i]) { return MakeItem(*Pool[i]); }
		Pick -= Weights[i];
	}
	return MakeItem(*Pool.Last());
}

float KestrelLoot::GearProtection(const FKestrelItem& Gear)
{
	if (Gear.Tier <= 0 || Gear.Durability <= 0.0f || Gear.MaxDurability <= 0.0f) { return 0.0f; }

	const float Base = Gear.Kind == EKestrelItemKind::Helmet ? FMath::Min(0.85f, 0.25f + 0.11f * Gear.Tier) : 0.2f + 0.1f * Gear.Tier;

	// worn gear protects less
	return Base * (0.6f + 0.4f * (Gear.Durability / Gear.MaxDurability));
}

FString KestrelLoot::KindName(EKestrelItemKind Kind)
{
	switch (Kind)
	{
	case EKestrelItemKind::Helmet:     return TEXT("Helmet");
	case EKestrelItemKind::Armor:      return TEXT("Armour");
	case EKestrelItemKind::Weapon:     return TEXT("Weapon");
	case EKestrelItemKind::Ammo:       return TEXT("Ammo");
	case EKestrelItemKind::Medical:    return TEXT("Medical");
	case EKestrelItemKind::Attachment: return TEXT("Attachment");
	case EKestrelItemKind::Key:        return TEXT("Key");
	default:                           return TEXT("Valuable");
	}
}

FKestrelItem KestrelLoot::MakeByName(const FString& Name)
{
	for (const FCatalogEntry& E : GCatalog)
	{
		if (Name.Equals(E.Name)) { return MakeItem(E); }
	}
	return FKestrelItem();
}

float& KestrelLoot::GlobalDifficulty()
{
	static float Value = 1.0f;
	return Value;
}

bool& KestrelLoot::SquadFill()
{
	static bool bValue = true;
	return bValue;
}

bool& KestrelLoot::DeployedFromHome()
{
	static bool bValue = false;
	return bValue;
}

FIntPoint KestrelLoot::Footprint(const FKestrelItem& Item)
{
	switch (Item.Kind)
	{
	case EKestrelItemKind::Weapon: return Item.Name.Contains(TEXT("Pistol")) || Item.Name.Contains(TEXT("Eagle")) ? FIntPoint(2, 1) : FIntPoint(4, 2);
	case EKestrelItemKind::Armor:  return FIntPoint(2, 2);
	case EKestrelItemKind::Helmet: return FIntPoint(2, 2);
	default: break;
	}
	switch (Item.Size)
	{
	case 1:  return FIntPoint(1, 1);
	case 2:  return FIntPoint(2, 1);
	case 3:  return FIntPoint(2, 2);
	default: return FIntPoint(3, 2);
	}
}

int32 KestrelLoot::Cells(const FKestrelItem& Item)
{
	const FIntPoint F = Footprint(Item);
	return F.X * F.Y;
}

float KestrelLoot::Weight(const FKestrelItem& Item)
{
	switch (Item.Kind)
	{
	case EKestrelItemKind::Weapon:     return Footprint(Item).X >= 4 ? 3.4f + Item.Size * 0.5f : 1.1f;
	case EKestrelItemKind::Armor:      return 4.0f + Item.Tier * 1.5f;
	case EKestrelItemKind::Helmet:     return 1.0f + Item.Tier * 0.35f;
	case EKestrelItemKind::Ammo:       return 0.6f;
	case EKestrelItemKind::Medical:    return 0.3f * Item.Size + 0.2f;
	case EKestrelItemKind::Key:        return 0.05f;
	case EKestrelItemKind::Attachment: return 0.4f;
	default:                           return 0.4f * Item.Size + 0.2f;
	}
}

FString KestrelLoot::IconMesh(const FKestrelItem& Item)
{
	auto L = [](const TCHAR* N) { return FString::Printf(TEXT("/Game/Laboratory/StaticMeshes/%s.%s"), N, N); };
	const FString& N = Item.Name;
	switch (Item.Kind)
	{
	case EKestrelItemKind::Weapon:
		if (N.Contains(TEXT("Pistol")) || N.Contains(TEXT("Eagle"))) { return TEXT("/Game/Weapons/Pistol/Meshes/SM_Pistol.SM_Pistol"); }
		if (N.Contains(TEXT("AWM")) || N.Contains(TEXT("SR-25"))) { return TEXT("/Game/QuantumCharacter/Mesh/Rifle/SM_Rifle_Olive.SM_Rifle_Olive"); }
		if (N.Contains(TEXT("AKM")) || N.Contains(TEXT("SCAR"))) { return TEXT("/Game/AR70/Models/Ar70_PBR.Ar70_PBR"); }
		return TEXT("/Game/Weapons/Rifle/Meshes/SM_Rifle.SM_Rifle");
	case EKestrelItemKind::Helmet: return TEXT("/Game/QuantumCharacter/Mesh/Modules/SM_Cap_Bege.SM_Cap_Bege");
	case EKestrelItemKind::Armor:  return L(TEXT("SM_Clotch"));
	case EKestrelItemKind::Ammo:   return TEXT("/Game/FirstPersonRifleAnimations/Meshes/Magazine/SM_Magazine.SM_Magazine");
	case EKestrelItemKind::Key:    return L(TEXT("SM_plastic_card"));
	case EKestrelItemKind::Attachment:
		if (N.Contains(TEXT("Magazine"))) { return TEXT("/Game/FirstPersonRifleAnimations/Meshes/Magazine/SM_Magazine.SM_Magazine"); }
		if (N.Contains(TEXT("Suppressor"))) { return L(TEXT("SM_marker")); }
		if (N.Contains(TEXT("Grip"))) { return L(TEXT("SM_lever")); }
		return L(TEXT("SM_Camera"));
	case EKestrelItemKind::Medical:
		if (N.Contains(TEXT("Bandage"))) { return L(TEXT("SM_rag")); }
		if (N.Contains(TEXT("Painkillers"))) { return L(TEXT("SM_bottle")); }
		if (N.Contains(TEXT("Surgical"))) { return L(TEXT("SM_scissors")); }
		return L(TEXT("SM_meal_Box"));
	default: break;
	}

	struct FRule { const TCHAR* Key; const TCHAR* Mesh; };
	static const FRule Rules[] = {
		{ TEXT("Scrap"), TEXT("SM_rotor") }, { TEXT("Batter"), TEXT("SM_power_socket") }, { TEXT("Cable"), TEXT("SM_wires") },
		{ TEXT("Gloves"), TEXT("SM_rag") }, { TEXT("Food"), TEXT("SM_meal") }, { TEXT("Tape"), TEXT("SM_plate") },
		{ TEXT("Coffee"), TEXT("SM_Cup") }, { TEXT("Screwdriver"), TEXT("SM_Open_tool") }, { TEXT("Beaker"), TEXT("SM_flask1") },
		{ TEXT("Report"), TEXT("SM_read_2") }, { TEXT("Circuit"), TEXT("SM_Chip") }, { TEXT("Multimeter"), TEXT("SM_sensor") },
		{ TEXT("Filter"), TEXT("SM_cap") }, { TEXT("USB"), TEXT("SM_Chip") }, { TEXT("Drive"), TEXT("SM_Chip") },
		{ TEXT("Disk"), TEXT("SM_Chip") }, { TEXT("Vial"), TEXT("SM_flask_2") }, { TEXT("Graphics"), TEXT("SM_mechanism") },
		{ TEXT("Tablet"), TEXT("SM_tablet") }, { TEXT("Specimen"), TEXT("SM_toxic_waste") }, { TEXT("Weapon Parts"), TEXT("SM_mechanism") },
		{ TEXT("Radio"), TEXT("SM_Camera") }, { TEXT("Energy Cell"), TEXT("SM_stick_generator") }, { TEXT("Shard"), TEXT("SM_Acid") },
		{ TEXT("Briefcase"), TEXT("SM_suitcase") }, { TEXT("Core"), TEXT("SM_flask2") }, { TEXT("Origin"), TEXT("SM_Acid") },
	};
	for (const FRule& R : Rules)
	{
		if (N.Contains(R.Key)) { return L(R.Mesh); }
	}
	return L(TEXT("SM_Box"));
}
