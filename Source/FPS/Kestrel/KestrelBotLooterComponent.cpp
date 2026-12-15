// Raider bot looting behaviour.

#include "KestrelBotLooterComponent.h"
#include "KestrelLootContainer.h"
#include "KestrelLootPickup.h"
#include "KestrelInventoryComponent.h"
#include "ShooterNPC.h"
#include "AIController.h"
#include "Navigation/PathFollowingComponent.h"
#include "EngineUtils.h"
#include "Engine/World.h"

TSet<TWeakObjectPtr<AActor>> UKestrelBotLooterComponent::Claimed;

UKestrelBotLooterComponent::UKestrelBotLooterComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.25f;
}

void UKestrelBotLooterComponent::BeginPlay()
{
	Super::BeginPlay();

	// stagger bots so they do not all think on the same frame
	StateTime = -FMath::FRandRange(2.0f, 8.0f);
}

FString UKestrelBotLooterComponent::GetStatus() const
{
	switch (State)
	{
	case EState::Moving:  return TEXT("moving to loot");
	case EState::Looting: return TEXT("looting");
	default:              return TEXT("idle");
	}
}

bool UKestrelBotLooterComponent::IsBusyFighting() const
{
	const AShooterNPC* NPC = Cast<AShooterNPC>(GetOwner());
	return NPC && (NPC->IsShooting() || NPC->IsDead());
}

AActor* UKestrelBotLooterComponent::FindTarget() const
{
	const AActor* Owner = GetOwner();
	const FVector Me = Owner->GetActorLocation();
	AActor* Best = nullptr;
	float BestDist = SearchRadius;

	for (TActorIterator<AKestrelLootContainer> It(GetWorld()); It; ++It)
	{
		AKestrelLootContainer* C = *It;
		if (C->IsEmpty() || C->ContainerType == EKestrelContainer::Body) { continue; }
		if (C->bOpened && C->Items.Num() == 0) { continue; }
		if (Claimed.Contains(C) || Ignored.Contains(C)) { continue; }

		// stay on roughly the same floor
		if (FMath::Abs(C->GetActorLocation().Z - Me.Z) > 300.0f) { continue; }

		const float D = FVector::Dist(Me, C->GetActorLocation());
		if (D < BestDist) { BestDist = D; Best = C; }
	}

	for (TActorIterator<AKestrelLootPickup> It(GetWorld()); It; ++It)
	{
		AKestrelLootPickup* P = *It;
		if (!P->Item.IsValid() || Claimed.Contains(P) || Ignored.Contains(P)) { continue; }
		if (FMath::Abs(P->GetActorLocation().Z - Me.Z) > 300.0f) { continue; }

		// loose items are quicker, so they count as a bit closer
		const float D = FVector::Dist(Me, P->GetActorLocation()) * 0.8f;
		if (D < BestDist) { BestDist = D; Best = P; }
	}

	return Best;
}

void UKestrelBotLooterComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!bLootingEnabled) { return; }

	APawn* Pawn = Cast<APawn>(GetOwner());
	AAIController* AI = Pawn ? Cast<AAIController>(Pawn->GetController()) : nullptr;
	if (!AI) { return; }

	StateTime += DeltaTime;

	// fighting always wins over looting
	if (IsBusyFighting())
	{
		if (State == EState::Moving || State == EState::Looting)
		{
			Claimed.Remove(Target);
			Target.Reset();
			State = EState::Cooldown;
			StateTime = 0.0f;
		}
		return;
	}

	switch (State)
	{
	case EState::Idle:
	{
		if (StateTime < 0.0f) { return; }
		AActor* T = FindTarget();
		if (!T)
		{
			State = EState::Cooldown;
			StateTime = 0.0f;
			return;
		}
		Target = T;
		Claimed.Add(T);
		AI->MoveToActor(T, 110.0f, true, true, true);
		State = EState::Moving;
		StateTime = 0.0f;
		RepathTimer = 0.0f;
		break;
	}

	case EState::Moving:
	{
		AActor* T = Target.Get();
		if (!T)
		{
			State = EState::Idle;
			StateTime = 0.0f;
			return;
		}

		const float Dist = FVector::Dist2D(Pawn->GetActorLocation(), T->GetActorLocation());
		if (Dist < 190.0f)
		{
			AI->StopMovement();
			State = EState::Looting;
			StateTime = 0.0f;

			if (AKestrelLootContainer* C = Cast<AKestrelLootContainer>(T))
			{
				C->EnsureGenerated();
				LootDuration = C->GetOpenTime() + SecondsPerItem * FMath::Max(1, C->Items.Num());
			}
			else
			{
				LootDuration = 1.0f;
			}
			return;
		}

		// the state tree may also move the bot; keep nudging it toward the loot
		RepathTimer += DeltaTime;
		if (RepathTimer > 2.0f)
		{
			RepathTimer = 0.0f;
			AI->MoveToActor(T, 110.0f, true, true, true);
		}

		// give up on unreachable loot
		if (StateTime > 25.0f)
		{
			Ignored.Add(T);
			Claimed.Remove(T);
			Target.Reset();
			State = EState::Idle;
			StateTime = 0.0f;
		}
		break;
	}

	case EState::Looting:
	{
		AI->StopMovement();
		if (StateTime >= LootDuration)
		{
			FinishLooting();
		}
		break;
	}

	case EState::Cooldown:
	{
		if (StateTime > FMath::FRandRange(4.0f, 9.0f))
		{
			State = EState::Idle;
			StateTime = 0.0f;
		}
		break;
	}
	}
}

void UKestrelBotLooterComponent::FinishLooting()
{
	AActor* T = Target.Get();
	Claimed.Remove(Target);
	Target.Reset();
	State = EState::Cooldown;
	StateTime = 0.0f;

	UKestrelInventoryComponent* Inv = GetOwner()->FindComponentByClass<UKestrelInventoryComponent>();
	if (!T || !Inv) { return; }

	if (AKestrelLootContainer* C = Cast<AKestrelLootContainer>(T))
	{
		C->bOpened = true;
		C->EnsureGenerated();
		C->RevealedCount = C->Items.Num();

		int32 i = 0;
		while (i < C->Items.Num())
		{
			// bots keep only what fits, and leave cheap junk behind when nearly full
			const bool bJunk = C->Items[i].Rarity == EKestrelRarity::Common && Inv->UsedSlots() > Inv->Capacity / 2;
			if (!bJunk && Inv->AddItem(C->Items[i], false))
			{
				C->Items.RemoveAt(i);
			}
			else
			{
				++i;
			}
		}
		C->RevealedCount = C->Items.Num();
		Ignored.Add(C);
	}
	else if (AKestrelLootPickup* P = Cast<AKestrelLootPickup>(T))
	{
		if (Inv->AddItem(P->Item, false))
		{
			P->Destroy();
		}
		else
		{
			Ignored.Add(P);
		}
	}
}
