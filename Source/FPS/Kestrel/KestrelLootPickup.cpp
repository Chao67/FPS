// A single loose loot item.

#include "KestrelLootPickup.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AKestrelLootPickup::AKestrelLootPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	Mesh->SetCanEverAffectNavigation(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultMesh(TEXT("/Game/Laboratory/StaticMeshes/SM_suitcase.SM_suitcase"));
	if (DefaultMesh.Succeeded())
	{
		Mesh->SetStaticMesh(DefaultMesh.Object);
	}

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Mesh);
	Glow->SetRelativeLocation(FVector(0.0f, 0.0f, 25.0f));
	Glow->SetIntensity(0.0f);
	Glow->SetAttenuationRadius(90.0f);
	Glow->SetCastShadows(false);
	Glow->bAffectTranslucentLighting = false;
	Glow->SetVisibility(false);
}

void AKestrelLootPickup::BeginPlay()
{
	Super::BeginPlay();

	FRandomStream Rng(FMath::Rand());

	if (!Item.IsValid())
	{
		if (Rng.FRand() > SpawnChance)
		{
			Destroy();
			return;
		}
		Item = KestrelLoot::RollItem(LootSource, Difficulty, Rng);
	}

	// only Epic and above glow, to keep the light count low
	if (Item.Rarity >= EKestrelRarity::Epic)
	{
		Glow->SetLightColor(KestrelLoot::RarityColor(Item.Rarity == EKestrelRarity::Anomalous ? EKestrelRarity::Epic : Item.Rarity));
		Glow->SetIntensity(Item.Rarity >= EKestrelRarity::Legendary ? 450.0f : 250.0f);
		Glow->SetVisibility(true);
	}
}
