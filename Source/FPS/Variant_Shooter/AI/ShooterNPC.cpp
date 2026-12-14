// Copyright Epic Games, Inc. All Rights Reserved.


#include "Variant_Shooter/AI/ShooterNPC.h"
#include "ShooterWeapon.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Engine/World.h"
#include "ShooterGameMode.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "KestrelInventoryComponent.h"
#include "KestrelBotLooterComponent.h"
#include "KestrelLootContainer.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Controller.h"

AShooterNPC::AShooterNPC()
{
	Inventory = CreateDefaultSubobject<UKestrelInventoryComponent>(TEXT("KestrelInventory"));
	Looter = CreateDefaultSubobject<UKestrelBotLooterComponent>(TEXT("KestrelLooter"));
}

bool AShooterNPC::IsHostileTo(const AActor* Other) const
{
	const AShooterNPC* OtherNPC = Cast<AShooterNPC>(Other);
	return OtherNPC && OtherNPC != this && !OtherNPC->bIsDead && OtherNPC->Faction != Faction;
}

bool AShooterNPC::IsFriendlyToPlayer() const
{
	return Faction == FName("Alpha");
}

void AShooterNPC::BeginPlay()
{
	Super::BeginPlay();

	// spawn the weapon
	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.Instigator = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	Weapon = GetWorld()->SpawnActor<AShooterWeapon>(WeaponClass, GetActorTransform(), SpawnParams);

	// squad fill off on the home screen = no AI teammates
	if (Faction == FName("Alpha") && !KestrelLoot::SquadFill())
	{
		if (Weapon) { Weapon->Destroy(); }
		Destroy();
		return;
	}

	// hard raids: everyone else wears better gear
	if (KestrelLoot::GlobalDifficulty() > 1.2f && Faction != FName("Alpha"))
	{
		GearTierMin = FMath::Min(6, GearTierMin + 1);
		GearTierMax = FMath::Min(6, GearTierMax + 1);
	}

	// faction tag lets other bots and the HUD tell guards and raiders apart
	Tags.AddUnique(Faction);

	// roll this bot's gear and starting loot
	if (Inventory)
	{
		FRandomStream Rng(FMath::Rand());
		const bool bRaider = Faction != FName("Guard");
		Inventory->Capacity = bRaider ? 16 : 10;

		if (Rng.FRand() < 0.85f)
		{
			Inventory->Helmet = KestrelLoot::RollGear(EKestrelItemKind::Helmet, GearTierMin, GearTierMax, Rng);
		}
		Inventory->Armor = KestrelLoot::RollGear(EKestrelItemKind::Armor, GearTierMin, GearTierMax, Rng);
		Inventory->PrimaryWeapon = KestrelLoot::RollOfKind(EKestrelItemKind::Weapon, Rng);

		const int32 AmmoStacks = Rng.RandRange(1, 2);
		for (int32 i = 0; i < AmmoStacks; ++i)
		{
			Inventory->AddItem(KestrelLoot::RollOfKind(EKestrelItemKind::Ammo, Rng), false);
		}
		if (Rng.FRand() < 0.6f)
		{
			Inventory->AddItem(KestrelLoot::RollOfKind(EKestrelItemKind::Medical, Rng), false);
		}
		const int32 Extra = Rng.RandRange(0, 2);
		for (int32 i = 0; i < Extra; ++i)
		{
			Inventory->AddItem(KestrelLoot::RollItem(EKestrelContainer::Body, 1.0f, Rng), false);
		}
		Inventory->ItemsLooted = 0;
	}

	if (Looter)
	{
		// every squad (yours included) splits up and loots; guards hold the base
		Looter->bLootingEnabled = (Faction != FName("Guard"));
	}
}

void AShooterNPC::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// clear the death timer
	GetWorld()->GetTimerManager().ClearTimer(DeathTimer);
}

float AShooterNPC::TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	// ignore if already dead
	if (bIsDead)
	{
		return 0.0f;
	}

	// helmet / armour absorb part of the hit; shots above the shoulders count as headshots
	bool bHead = false;
	if (DamageCauser)
	{
		const float HeadZ = GetActorLocation().Z + GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 32.0f;
		bHead = DamageCauser->GetActorLocation().Z >= HeadZ;
	}
	if (Inventory)
	{
		Damage = Inventory->AbsorbDamage(Damage, bHead);
	}

	// Reduce HP
	CurrentHP -= Damage;

	// hit marker for the player
	if (EventInstigator && EventInstigator->IsPlayerController() && EventInstigator->GetPawn())
	{
		if (UKestrelInventoryComponent* ShooterInv = EventInstigator->GetPawn()->FindComponentByClass<UKestrelInventoryComponent>())
		{
			ShooterInv->RegisterHit(bHead, CurrentHP <= 0.0f);
		}
	}

	// Have we depleted HP?
	if (CurrentHP <= 0.0f)
	{
		// credit the kill to the player
		if (EventInstigator && EventInstigator->IsPlayerController())
		{
			if (APawn* KillerPawn = EventInstigator->GetPawn())
			{
				if (UKestrelInventoryComponent* KillerInv = KillerPawn->FindComponentByClass<UKestrelInventoryComponent>())
				{
					++KillerInv->Kills;
					KillerInv->AddToast(FString::Printf(TEXT("%s eliminated%s"), Faction == FName("Guard") ? TEXT("Guard") : (Faction == FName("Alpha") ? TEXT("TEAMMATE") : *FString::Printf(TEXT("%s operator"), *Faction.ToString())), bHead ? TEXT("  (headshot)") : TEXT("")), FLinearColor(1.0f, 0.45f, 0.35f));
				}
			}
		}
		Die();
	}

	return Damage;
}

void AShooterNPC::AttachWeaponMeshes(AShooterWeapon* WeaponToAttach)
{
	const FAttachmentTransformRules AttachmentRule(EAttachmentRule::SnapToTarget, false);

	// attach the weapon actor
	WeaponToAttach->AttachToActor(this, AttachmentRule);

	// attach the weapon meshes
	WeaponToAttach->GetFirstPersonMesh()->AttachToComponent(GetFirstPersonMesh(), AttachmentRule, FirstPersonWeaponSocket);
	WeaponToAttach->GetThirdPersonMesh()->AttachToComponent(GetMesh(), AttachmentRule, ThirdPersonWeaponSocket);
}

void AShooterNPC::PlayFiringMontage(UAnimMontage* Montage)
{
	// unused
}

void AShooterNPC::AddWeaponRecoil(float Recoil)
{
	// unused
}

void AShooterNPC::UpdateWeaponHUD(int32 CurrentAmmo, int32 MagazineSize)
{
	// unused
}

FVector AShooterNPC::GetWeaponTargetLocation()
{
	// start aiming from the camera location
	const FVector AimSource = GetFirstPersonCameraComponent()->GetComponentLocation();

	FVector AimDir, AimTarget = FVector::ZeroVector;

	// do we have an aim target?
	if (CurrentAimTarget)
	{
		// target the actor location
		AimTarget = CurrentAimTarget->GetActorLocation();

		// apply a vertical offset to target head/feet
		AimTarget.Z += FMath::RandRange(MinAimOffsetZ, MaxAimOffsetZ);

		// get the aim direction and apply randomness in a cone
		AimDir = (AimTarget - AimSource).GetSafeNormal();
		AimDir = UKismetMathLibrary::RandomUnitVectorInConeInDegrees(AimDir, AimVarianceHalfAngle);

		
	} else {

		// no aim target, so just use the camera facing
		AimDir = UKismetMathLibrary::RandomUnitVectorInConeInDegrees(GetFirstPersonCameraComponent()->GetForwardVector(), AimVarianceHalfAngle);

	}

	// calculate the unobstructed aim target location
	AimTarget = AimSource + (AimDir * AimRange);

	// run a visibility trace to see if there's obstructions
	FHitResult OutHit;

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	GetWorld()->LineTraceSingleByChannel(OutHit, AimSource, AimTarget, ECC_Visibility, QueryParams);

	// return either the impact point or the trace end
	return OutHit.bBlockingHit ? OutHit.ImpactPoint : OutHit.TraceEnd;
}

void AShooterNPC::AddWeaponClass(const TSubclassOf<AShooterWeapon>& InWeaponClass)
{
	// unused
}

void AShooterNPC::OnWeaponActivated(AShooterWeapon* InWeapon)
{
	// unused
}

void AShooterNPC::OnWeaponDeactivated(AShooterWeapon* InWeapon)
{
	// unused
}

void AShooterNPC::OnSemiWeaponRefire()
{
	// are we still shooting?
	if (bIsShooting)
	{
		// fire the weapon
		Weapon->StartFiring();
	}
}

void AShooterNPC::Die()
{
	// ignore if already dead
	if (bIsDead)
	{
		return;
	}

	// raise the dead flag
	bIsDead = true;

	// grant the death tag to the character
	Tags.Add(DeathTag);

	// call the delegate
	OnPawnDeath.Broadcast();

	// increment the team score
	if (AShooterGameMode* GM = Cast<AShooterGameMode>(GetWorld()->GetAuthGameMode()))
	{
		GM->IncrementTeamScore(TeamByte);
	}

	// leave a bag with everything this bot carried
	DropLootBag();

	// disable capsule collision
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// stop movement
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->StopActiveMovement();

	// enable ragdoll physics on the third person mesh
	GetMesh()->SetCollisionProfileName(RagdollCollisionProfile);
	GetMesh()->SetSimulatePhysics(true);
	GetMesh()->SetPhysicsBlendWeight(1.0f);

	// schedule actor destruction
	GetWorld()->GetTimerManager().SetTimer(DeathTimer, this, &AShooterNPC::DeferredDestruction, DeferredDestructionTime, false);
}

void AShooterNPC::DropLootBag()
{
	if (!Inventory) { return; }

	TArray<FKestrelItem> Carried = Inventory->GetAllCarried();
	if (Carried.Num() == 0) { return; }

	const FVector Feet = GetActorLocation() - FVector(0.0f, 0.0f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	const FTransform SpawnTransform(FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f), Feet + GetActorForwardVector() * 40.0f);

	AKestrelLootContainer* Bag = GetWorld()->SpawnActorDeferred<AKestrelLootContainer>(AKestrelLootContainer::StaticClass(), SpawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Bag) { return; }

	Bag->Mesh->SetMobility(EComponentMobility::Movable);
	if (UStaticMesh* BagMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Laboratory/StaticMeshes/SM_suitcase.SM_suitcase")))
	{
		Bag->Mesh->SetStaticMesh(BagMesh);
	}
	Bag->Mesh->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Bag->Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Bag->ContainerType = EKestrelContainer::Body;
	Bag->DisplayName = Faction == FName("Guard") ? FString(TEXT("Guard's Bag")) : FString::Printf(TEXT("%s Operator's Bag"), *Faction.ToString());
	Bag->FinishSpawning(SpawnTransform);
	Bag->SetItems(Carried);

	Inventory->Items.Reset();
	Inventory->Helmet = FKestrelItem();
	Inventory->Armor = FKestrelItem();
	Inventory->PrimaryWeapon = FKestrelItem();
}

void AShooterNPC::DeferredDestruction()
{
	Destroy();
}

void AShooterNPC::StartShooting(AActor* ActorToShoot)
{
	// save the aim target
	CurrentAimTarget = ActorToShoot;

	// raise the flag
	bIsShooting = true;

	// signal the weapon
	Weapon->StartFiring();
}

void AShooterNPC::StopShooting()
{
	// lower the flag
	bIsShooting = false;

	// signal the weapon
	Weapon->StopFiring();
}
