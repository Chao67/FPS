// A searchable loot container.

#include "KestrelLootContainer.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AKestrelLootContainer::AKestrelLootContainer()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionProfileName(TEXT("BlockAll"));
	Mesh->SetMobility(EComponentMobility::Static);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultMesh(TEXT("/Game/Laboratory/StaticMeshes/SM_Box.SM_Box"));
	if (DefaultMesh.Succeeded())
	{
		Mesh->SetStaticMesh(DefaultMesh.Object);
	}

	AccentLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("AccentLight"));
	AccentLight->SetupAttachment(Mesh);
	AccentLight->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
	AccentLight->SetIntensity(0.0f);
	AccentLight->SetAttenuationRadius(140.0f);
	AccentLight->SetCastShadows(false);
	AccentLight->bAffectTranslucentLighting = false;
	AccentLight->SetVisibility(false);
}

void AKestrelLootContainer::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	const bool bAccent = ContainerType == EKestrelContainer::Safe || ContainerType == EKestrelContainer::Specimen;
	AccentLight->SetVisibility(bAccent);
	AccentLight->SetIntensity(bAccent ? 600.0f : 0.0f);
	AccentLight->SetLightColor(ContainerType == EKestrelContainer::Specimen ? FLinearColor(0.3f, 0.9f, 1.0f) : FLinearColor(1.0f, 0.75f, 0.3f));
}

void AKestrelLootContainer::BeginPlay()
{
	Super::BeginPlay();
}

void AKestrelLootContainer::SetItems(const TArray<FKestrelItem>& InItems)
{
	Items = InItems;
	bGenerated = true;
	RevealedCount = 0;
	RevealProgress = 0.0f;
}

void AKestrelLootContainer::EnsureGenerated()
{
	if (bGenerated) { return; }
	bGenerated = true;

	FRandomStream Rng(FMath::Rand());
	int32 Min = 1, Max = 3;
	KestrelLoot::ItemCountRange(ContainerType, Min, Max);
	const int32 Count = Rng.RandRange(Min, Max);
	for (int32 i = 0; i < Count; ++i)
	{
		Items.Add(KestrelLoot::RollItem(ContainerType, Difficulty, Rng));
	}
}

FString AKestrelLootContainer::GetLabel() const
{
	return DisplayName.IsEmpty() ? KestrelLoot::ContainerName(ContainerType) : DisplayName;
}

bool AKestrelLootContainer::TickReveal(float DeltaTime)
{
	if (!bOpened || RevealedCount >= Items.Num()) { return false; }

	RevealProgress += DeltaTime;
	const float Need = KestrelLoot::RevealTime(Items[RevealedCount].Rarity);
	if (RevealProgress >= Need)
	{
		RevealProgress = 0.0f;
		++RevealedCount;
	}
	return RevealedCount < Items.Num();
}

TArray<FKestrelItem> AKestrelLootContainer::TakeRevealed(int32 FreeSlots)
{
	TArray<FKestrelItem> Taken;
	int32 i = 0;
	while (i < RevealedCount && i < Items.Num())
	{
		if (Items[i].Size <= FreeSlots)
		{
			FreeSlots -= Items[i].Size;
			Taken.Add(Items[i]);
			Items.RemoveAt(i);
			--RevealedCount;
		}
		else
		{
			++i;
		}
	}
	return Taken;
}
