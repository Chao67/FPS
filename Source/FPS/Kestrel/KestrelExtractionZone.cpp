// Stand inside for a few seconds to extract.

#include "KestrelExtractionZone.h"
#include "KestrelInventoryComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "TimerManager.h"

AKestrelExtractionZone::AKestrelExtractionZone()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;

	Zone = CreateDefaultSubobject<UBoxComponent>(TEXT("Zone"));
	SetRootComponent(Zone);
	Zone->SetBoxExtent(FVector(250.0f, 250.0f, 150.0f));
	Zone->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Zone->SetGenerateOverlapEvents(true);
	Zone->SetCanEverAffectNavigation(false);

	Beacon = CreateDefaultSubobject<UPointLightComponent>(TEXT("Beacon"));
	Beacon->SetupAttachment(Zone);
	Beacon->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
	Beacon->SetLightColor(FLinearColor(0.25f, 1.0f, 0.4f));
	Beacon->SetIntensity(900.0f);
	Beacon->SetAttenuationRadius(450.0f);
	Beacon->SetCastShadows(false);
}

void AKestrelExtractionZone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bDone) { return; }

	UKestrelInventoryComponent* PlayerInv = nullptr;

	TArray<AActor*> Overlaps;
	Zone->GetOverlappingActors(Overlaps, APawn::StaticClass());
	for (AActor* A : Overlaps)
	{
		APawn* P = Cast<APawn>(A);
		if (P && P->IsPlayerControlled())
		{
			if (UKestrelInventoryComponent* Inv = P->FindComponentByClass<UKestrelInventoryComponent>())
			{
				if (Inv->RaidResult == 0) { PlayerInv = Inv; }
			}
		}
	}

	if (!PlayerInv)
	{
		// left the zone: reset the countdown shown on any player that was extracting here
		if (Progress > 0.0f)
		{
			if (APawn* P = UGameplayStatics::GetPlayerPawn(this, 0))
			{
				if (UKestrelInventoryComponent* Inv = P->FindComponentByClass<UKestrelInventoryComponent>())
				{
					if (Inv->ExtractName == ExitName) { Inv->ExtractCountdown = -1.0f; }
				}
			}
		}
		Progress = 0.0f;
		return;
	}

	Progress += DeltaTime;
	PlayerInv->ExtractName = ExitName;
	PlayerInv->ExtractCountdown = FMath::Max(0.0f, ExtractTime - Progress);

	if (Progress >= ExtractTime)
	{
		bDone = true;
		PlayerInv->ExtractCountdown = -1.0f;
		PlayerInv->FinishRaid(true);

		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			if (APawn* P = PC->GetPawn())
			{
				P->DisableInput(PC);
			}
		}
		GetWorldTimerManager().SetTimer(RestartTimer, this, &AKestrelExtractionZone::RestartRaid, SummaryTime, false);
	}
}

void AKestrelExtractionZone::RestartRaid()
{
	// back to the home screen (stash, shop, next deploy)
	UGameplayStatics::OpenLevel(this, FName(TEXT("Lvl_Home")));
}
