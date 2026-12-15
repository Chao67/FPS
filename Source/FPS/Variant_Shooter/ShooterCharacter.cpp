// Copyright Epic Games, Inc. All Rights Reserved.


#include "ShooterCharacter.h"
#include "ShooterWeapon.h"
#include "EnhancedInputComponent.h"
#include "Components/InputComponent.h"
#include "Components/PawnNoiseEmitterComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Camera/CameraComponent.h"
#include "TimerManager.h"
#include "ShooterGameMode.h"
#include "Animation/AnimInstance.h"
#include "UObject/UnrealType.h"
#include "KestrelInventoryComponent.h"
#include "KestrelGuns.h"
#include "KestrelSaveGame.h"
#include "Kismet/GameplayStatics.h"

AShooterCharacter::AShooterCharacter()
{
	// create the noise emitter component
	PawnNoiseEmitter = CreateDefaultSubobject<UPawnNoiseEmitterComponent>(TEXT("Pawn Noise Emitter"));

	// create the backpack / looting component
	KestrelInventory = CreateDefaultSubobject<UKestrelInventoryComponent>(TEXT("KestrelInventory"));

	// configure movement
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 600.0f, 0.0f);

	// tick every frame for weapon feel and aiming
	PrimaryActorTick.bCanEverTick = true;
}

void AShooterCharacter::BeginPlay()
{
	Super::BeginPlay();

	// reset HP to max
	CurrentHP = MaxHP;

	// remember the default camera field of view and set walking speed
	HipFieldOfView = GetFirstPersonCameraComponent()->FieldOfView;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;

	// update the HUD
	OnDamaged.Broadcast(1.0f);

	// spawn with the gear chosen on the home screen
	if (IsPlayerControlled())
	{
		ApplyLoadout();
	}
}

void AShooterCharacter::GiveGun(const FString& GunName)
{
	const FKestrelGunDef* Def = KestrelGuns::Find(GunName);
	if (!Def) { return; }

	UClass* BaseClass = LoadClass<AShooterWeapon>(nullptr, *Def->BaseClass);
	if (!BaseClass) { return; }

	// guns share three base blueprints; replace any owned weapon of the same base
	if (AShooterWeapon* Existing = FindWeaponOfType(BaseClass))
	{
		if (Existing == CurrentWeapon) { CurrentWeapon->DeactivateWeapon(); CurrentWeapon = nullptr; }
		OwnedWeapons.Remove(Existing);
		Existing->Destroy();
	}

	AddWeaponClass(BaseClass);
	if (CurrentWeapon)
	{
		CurrentWeapon->ApplyGunDef(*Def);
		AimFieldOfView = Def->AdsFOV;
	}
}

void AShooterCharacter::ApplyLoadout()
{
	// every raid starts from the home screen
	if (!KestrelLoot::DeployedFromHome())
	{
		UGameplayStatics::OpenLevel(this, FName(TEXT("Lvl_Home")));
		return;
	}
	KestrelLoot::DeployedFromHome() = false;

	UKestrelSaveGame* SaveGame = UKestrelSaveGame::LoadOrCreate();
	FString Primary;

	if (SaveGame && KestrelInventory)
	{
		for (const FKestrelItem& It : SaveGame->Loadout)
		{
			if (It.Kind == EKestrelItemKind::Weapon && Primary.IsEmpty() && KestrelGuns::Find(It.Name))
			{
				Primary = It.Name;
				KestrelInventory->PrimaryWeapon = It;
			}
			else
			{
				KestrelInventory->AddItem(It, false);
			}
		}
		KestrelInventory->ItemsLooted = 0;
	}

	// sidearm first, then the primary so it ends up in your hands
	const FKestrelGunDef* PrimaryDef = KestrelGuns::Find(Primary);
	if (!PrimaryDef || PrimaryDef->Category != TEXT("Pistol"))
	{
		GiveGun(KestrelGuns::Starter().Name);
	}
	if (PrimaryDef)
	{
		GiveGun(PrimaryDef->Name);
	}
}

void AShooterCharacter::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// clear the respawn timer
	GetWorld()->GetTimerManager().ClearTimer(RespawnTimer);
}

void AShooterCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// base class handles move, aim and jump inputs
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// looting keys (plain key bindings, work alongside Enhanced Input)
	PlayerInputComponent->BindKey(EKeys::F, IE_Pressed, this, &AShooterCharacter::DoInteractPressed);
	PlayerInputComponent->BindKey(EKeys::F, IE_Released, this, &AShooterCharacter::DoInteractReleased);
	PlayerInputComponent->BindKey(EKeys::G, IE_Pressed, this, &AShooterCharacter::DoPickupToRig);
	PlayerInputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &AShooterCharacter::DoToggleBackpack);
	PlayerInputComponent->BindKey(EKeys::I, IE_Pressed, this, &AShooterCharacter::DoToggleBackpack);
	PlayerInputComponent->BindKey(EKeys::M, IE_Pressed, this, &AShooterCharacter::DoToggleMap);
	PlayerInputComponent->BindKey(EKeys::Z, IE_Pressed, this, &AShooterCharacter::DoPing);
	PlayerInputComponent->BindKey(EKeys::MiddleMouseButton, IE_Pressed, this, &AShooterCharacter::DoPing);

	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Firing
		EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &AShooterCharacter::DoStartFiring);
		EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Completed, this, &AShooterCharacter::DoStopFiring);

		// Switch weapon
		EnhancedInputComponent->BindAction(SwitchWeaponAction, ETriggerEvent::Triggered, this, &AShooterCharacter::DoSwitchWeapon);

		// Reload
		if (ReloadAction)
		{
			EnhancedInputComponent->BindAction(ReloadAction, ETriggerEvent::Started, this, &AShooterCharacter::DoReload);
		}

		// Sprint (hold)
		if (SprintAction)
		{
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &AShooterCharacter::DoSprintStart);
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &AShooterCharacter::DoSprintEnd);
		}

		// Aim down sights (hold)
		if (AimAction)
		{
			EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Started, this, &AShooterCharacter::DoAimStart);
			EnhancedInputComponent->BindAction(AimAction, ETriggerEvent::Completed, this, &AShooterCharacter::DoAimEnd);
		}
	}

}

float AShooterCharacter::TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	// ignore if already dead
	if (CurrentHP <= 0.0f)
	{
		return 0.0f;
	}

	// helmet / armour absorb part of the hit
	if (KestrelInventory)
	{
		bool bHead = false;
		if (DamageCauser)
		{
			const float HeadZ = GetActorLocation().Z + GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 30.0f;
			bHead = DamageCauser->GetActorLocation().Z >= HeadZ;
		}
		Damage = KestrelInventory->AbsorbDamage(Damage, bHead);
	}

	// Reduce HP
	CurrentHP -= Damage;

	// Have we depleted HP?
	if (CurrentHP <= 0.0f)
	{
		Die();
	}

	// update the HUD
	OnDamaged.Broadcast(FMath::Max(0.0f, CurrentHP / MaxHP));

	return Damage;
}

void AShooterCharacter::DoAim(float Yaw, float Pitch)
{
	// only route inputs if the character is not dead
	if (!IsDead())
	{
		Super::DoAim(Yaw, Pitch);

		// accumulate look input for weapon sway
		LookInput += FVector2D(Yaw, Pitch);
	}
}

void AShooterCharacter::DoMove(float Right, float Forward)
{
	// only route inputs if the character is not dead
	if (!IsDead())
	{
		Super::DoMove(Right, Forward);
	}
}

void AShooterCharacter::DoJumpStart()
{
	// only route inputs if the character is not dead
	if (!IsDead())
	{
		Super::DoJumpStart();
	}
}

void AShooterCharacter::DoJumpEnd()
{
	// only route inputs if the character is not dead
	if (!IsDead())
	{
		Super::DoJumpEnd();
	}
}

void AShooterCharacter::DoStartFiring()
{
	// no shooting while the loot screen is open
	if (IsLootUIOpen())
	{
		return;
	}

	// fire the current weapon
	if (CurrentWeapon && !IsDead())
	{
		// shooting interrupts sprinting
		bWantsToSprint = false;

		CurrentWeapon->StartFiring();
	}
}

void AShooterCharacter::DoStopFiring()
{
	// stop firing the current weapon
	if (CurrentWeapon && !IsDead())
	{
		CurrentWeapon->StopFiring();
	}
}

void AShooterCharacter::DoSwitchWeapon()
{
	// ensure we have at least two weapons two switch between
	if (OwnedWeapons.Num() > 1 && !IsDead())
	{
		// deactivate the old weapon
		CurrentWeapon->DeactivateWeapon();

		// find the index of the current weapon in the owned list
		int32 WeaponIndex = OwnedWeapons.Find(CurrentWeapon);

		// is this the last weapon?
		if (WeaponIndex == OwnedWeapons.Num() - 1)
		{
			// loop back to the beginning of the array
			WeaponIndex = 0;
		}
		else {
			// select the next weapon index
			++WeaponIndex;
		}

		// set the new weapon as current
		CurrentWeapon = OwnedWeapons[WeaponIndex];

		// activate the new weapon
		CurrentWeapon->ActivateWeapon(PlayerTag);
	}
}

void AShooterCharacter::DoReload()
{
	// reload the current weapon
	if (CurrentWeapon && !IsDead())
	{
		CurrentWeapon->Reload();
	}
}

void AShooterCharacter::AttachWeaponMeshes(AShooterWeapon* Weapon)
{
	const FAttachmentTransformRules AttachmentRule(EAttachmentRule::SnapToTarget, false);

	// attach the weapon actor
	Weapon->AttachToActor(this, AttachmentRule);

	if (Weapon->UsesArmsRig())
	{
		// weapons with their own arms: arms follow the camera, the weapon sits in the arms' hand
		USkeletalMeshComponent* Arms = Weapon->GetFirstPersonArms();
		Arms->AttachToComponent(GetFirstPersonCameraComponent(), FAttachmentTransformRules::KeepRelativeTransform);
		Arms->SetRelativeTransform(Weapon->GetArmsCameraOffset());

		Weapon->GetFirstPersonMesh()->AttachToComponent(Arms, FAttachmentTransformRules::KeepRelativeTransform, Weapon->GetArmsWeaponSocket());
		Weapon->GetFirstPersonMesh()->SetRelativeTransform(Weapon->GetWeaponArmsOffset());
	}
	else
	{
		// attach the first person weapon mesh to the character's arms
		Weapon->GetFirstPersonMesh()->AttachToComponent(GetFirstPersonMesh(), AttachmentRule, FirstPersonWeaponSocket);
	}

	// attach the third person weapon mesh
	Weapon->GetThirdPersonMesh()->AttachToComponent(GetMesh(), AttachmentRule, FirstPersonWeaponSocket);
}

void AShooterCharacter::PlayFiringMontage(UAnimMontage* Montage)
{
	// stub
}

void AShooterCharacter::AddWeaponRecoil(float Recoil)
{
	const float Now = GetWorld()->GetTimeSeconds();

	// consecutive shots climb harder (the first shot is the most accurate)
	ShotsInBurst = (Now - LastShotTime < 0.3f) ? ShotsInBurst + 1 : 0;
	LastShotTime = Now;

	// Kestrel guns give positive degrees; template weapons used small negative values
	float Vert = Recoil > 0.0f ? Recoil : FMath::Abs(Recoil) * 2.0f;
	float Horz = Vert * RecoilHorizontalRatio;
	if (CurrentWeapon && !CurrentWeapon->GunName.IsEmpty())
	{
		Horz = CurrentWeapon->RecoilHorizontal;
	}

	const float AimScale = bIsAiming ? 0.72f : 1.0f;
	const float MoveScale = GetVelocity().Size2D() > 50.0f ? 1.15f : 1.0f;
	const float Growth = (ShotsInBurst == 0 ? 0.8f : 1.0f) + FMath::Min(ShotsInBurst, 12) * RecoilBurstGrowth;

	// vertical climb plus a sideways drift that wanders (slight right bias, like a real rifle)
	const float Vertical = Vert * Growth * AimScale * MoveScale * FMath::FRandRange(0.9f, 1.1f);
	const float Horizontal = Horz * AimScale * MoveScale * (FMath::FRandRange(-1.0f, 1.0f) + 0.25f);

	// X = yaw, Y = pitch (degrees, positive = up)
	PendingRecoil += FVector2D(Horizontal, Vertical);
	RecoilToRecover += FVector2D(Horizontal, Vertical) * RecoilRecoveryFraction;

	// weapon kick, roll, FOV punch and a short camera shake scaled by how hard the gun kicks
	const float Punch = FMath::Clamp(Vert, 0.2f, 4.0f);
	RecoilKick = FMath::Min(RecoilKick + 0.6f + Punch * 0.5f, 3.0f);
	RecoilRollKick = FMath::Clamp(RecoilRollKick + FMath::FRandRange(-1.5f, 1.5f) * Punch, -5.0f, 5.0f);
	FovPunch = FMath::Min(FovPunch + 0.5f + Punch * 0.6f, 4.0f);
	ShakeVelocity += FRotator(FMath::FRandRange(0.6f, 1.0f) * Punch * 6.0f, FMath::FRandRange(-1.0f, 1.0f) * Punch * 4.0f, 0.0f);
}

void AShooterCharacter::UpdateRecoil(float DeltaTime)
{
	AController* C = GetController();
	if (!C) { return; }
	FRotator Rot = C->GetControlRotation();

	// feed pending recoil into the view over a few frames for a punchy but smooth kick
	FVector2D Applied = FVector2D::ZeroVector;
	if (!PendingRecoil.IsNearlyZero(0.0001f))
	{
		const FVector2D Step = PendingRecoil * FMath::Min(1.0f, DeltaTime * 30.0f);
		Applied += Step;
		PendingRecoil -= Step;
	}

	// after a short pause, pull the view back toward where the burst started
	const float SinceShot = GetWorld()->GetTimeSeconds() - LastShotTime;
	if (SinceShot > 0.14f && !RecoilToRecover.IsNearlyZero(0.0001f))
	{
		const FVector2D Step = RecoilToRecover * FMath::Min(1.0f, DeltaTime * RecoilRecoverySpeed);
		Applied -= Step;
		RecoilToRecover -= Step;
	}

	// spring-damped camera shake that is added and removed again (net zero over time)
	const FRotator PrevShake = ShakeOffset;
	ShakeVelocity += (FRotator::ZeroRotator - ShakeOffset) * (DeltaTime * 260.0f);
	ShakeVelocity *= FMath::Max(0.0f, 1.0f - DeltaTime * 22.0f);
	ShakeOffset += ShakeVelocity * DeltaTime;
	const FRotator ShakeDelta = ShakeOffset - PrevShake;

	if (!Applied.IsNearlyZero(0.00001f) || !ShakeDelta.IsNearlyZero(0.00001f))
	{
		Rot.Pitch += Applied.Y + ShakeDelta.Pitch;
		Rot.Yaw += Applied.X + ShakeDelta.Yaw;
		C->SetControlRotation(Rot);
	}
}

void AShooterCharacter::DoSprintStart()
{
	if (IsDead())
	{
		return;
	}

	bWantsToSprint = true;

	// sprinting lowers the weapon: stop aiming and shooting
	bIsAiming = false;
	if (CurrentWeapon)
	{
		CurrentWeapon->StopFiring();
		CurrentWeapon->SetAiming(false);
	}
}

void AShooterCharacter::DoSprintEnd()
{
	bWantsToSprint = false;
}

void AShooterCharacter::DoAimStart()
{
	if (IsDead() || IsLootUIOpen())
	{
		return;
	}

	bIsAiming = true;
	bWantsToSprint = false;

	if (CurrentWeapon)
	{
		CurrentWeapon->SetAiming(true);
	}
}

void AShooterCharacter::DoAimEnd()
{
	bIsAiming = false;

	if (CurrentWeapon)
	{
		CurrentWeapon->SetAiming(false);
	}
}

bool AShooterCharacter::IsSprinting() const
{
	if (!bWantsToSprint || bIsAiming || IsDead() || GetCharacterMovement()->IsFalling())
	{
		return false;
	}

	// only sprint when actually moving forward
	const FVector Velocity = GetVelocity().GetSafeNormal2D();
	return GetVelocity().Size2D() > 10.0f && FVector::DotProduct(Velocity, GetActorForwardVector()) > 0.5f;
}

void AShooterCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const bool bSprinting = IsSprinting();

	// movement speed
	GetCharacterMovement()->MaxWalkSpeed = bIsAiming ? AimWalkSpeed : (bSprinting ? SprintSpeed : WalkSpeed);

	// smooth state blends
	SprintAlpha = FMath::FInterpTo(SprintAlpha, bSprinting ? 1.0f : 0.0f, DeltaTime, 8.0f);
	AimAlpha = FMath::FInterpTo(AimAlpha, bIsAiming ? 1.0f : 0.0f, DeltaTime, AimZoomSpeed);

	// camera zoom while aiming
	UCameraComponent* Camera = GetFirstPersonCameraComponent();
	FovPunch = FMath::FInterpTo(FovPunch, 0.0f, DeltaTime, 14.0f);
	Camera->SetFieldOfView(FMath::Lerp(HipFieldOfView, AimFieldOfView, AimAlpha) + FovPunch);

	UpdateRecoil(DeltaTime);
	UpdateArmsAnimState();
	UpdateWeaponFeel(DeltaTime);
}

void AShooterCharacter::UpdateArmsAnimState()
{
	if (!CurrentWeapon || !CurrentWeapon->UsesArmsRig())
	{
		return;
	}

	UAnimInstance* AnimInstance = CurrentWeapon->GetFirstPersonArms()->GetAnimInstance();
	if (!AnimInstance)
	{
		return;
	}

	// the arms animation blueprint can't see this pawn, so push its variables directly
	const float Speed = GetVelocity().Size2D();
	auto SetFloat = [AnimInstance](const TCHAR* Name, float Value)
	{
		if (FFloatProperty* Prop = FindFProperty<FFloatProperty>(AnimInstance->GetClass(), Name))
		{
			Prop->SetPropertyValue_InContainer(AnimInstance, Value);
		}
		else if (FDoubleProperty* DProp = FindFProperty<FDoubleProperty>(AnimInstance->GetClass(), Name))
		{
			DProp->SetPropertyValue_InContainer(AnimInstance, Value);
		}
	};
	auto SetBool = [AnimInstance](const TCHAR* Name, bool bValue)
	{
		if (FBoolProperty* Prop = FindFProperty<FBoolProperty>(AnimInstance->GetClass(), Name))
		{
			Prop->SetPropertyValue_InContainer(AnimInstance, bValue);
		}
	};

	SetFloat(TEXT("Speed"), Speed);
	SetBool(TEXT("IsMoving"), Speed > 10.0f);
	SetBool(TEXT("bIsInAir"), GetCharacterMovement()->IsFalling());
	SetBool(TEXT("ADS"), bIsAiming);
}

void AShooterCharacter::UpdateWeaponFeel(float DeltaTime)
{
	if (!CurrentWeapon || !CurrentWeapon->UsesArmsRig())
	{
		LookInput = FVector2D::ZeroVector;
		return;
	}

	const float Speed = GetVelocity().Size2D();
	const bool bGrounded = !GetCharacterMovement()->IsFalling();

	// aiming steadies everything
	const float Steady = FMath::Lerp(1.0f, 0.12f, AimAlpha);

	// --- walk / sprint bob ---
	const float MoveFactor = bGrounded ? FMath::Clamp(Speed / WalkSpeed, 0.0f, 1.6f) : 0.0f;
	BobWeight = FMath::FInterpTo(BobWeight, MoveFactor, DeltaTime, 6.0f);
	const float BobFrequency = FMath::Lerp(8.0f, 12.5f, SprintAlpha);
	BobTime += DeltaTime * BobFrequency * FMath::Max(BobWeight, 0.3f);

	const float BobAmp = WalkBobAmount * FMath::Lerp(1.0f, SprintBobMultiplier, SprintAlpha) * BobWeight * Steady;
	const FVector BobLoc(
		0.0f,
		FMath::Sin(BobTime) * BobAmp * 1.4f,                     // side to side
		-FMath::Abs(FMath::Cos(BobTime)) * BobAmp);              // dip on each step
	const FRotator BobRot(
		FMath::Cos(BobTime * 2.0f) * BobAmp * 0.6f,              // pitch
		0.0f,
		FMath::Sin(BobTime) * BobAmp * 1.8f);                    // roll

	// --- idle breathing ---
	const float Time = GetWorld()->GetTimeSeconds();
	const float Breath = (1.0f - BobWeight * 0.7f) * Steady;
	const FVector BreathLoc(0.0f, FMath::Sin(Time * 0.9f) * 0.12f * Breath, FMath::Sin(Time * 1.6f) * 0.18f * Breath);

	// --- look sway: the weapon lags behind the camera ---
	const FRotator TargetSway(
		FMath::Clamp(LookInput.Y * LookSwayAmount, -6.0f, 6.0f),
		FMath::Clamp(-LookInput.X * LookSwayAmount, -6.0f, 6.0f),
		FMath::Clamp(-LookInput.X * LookSwayAmount * 0.6f, -5.0f, 5.0f));
	LookSway = FMath::RInterpTo(LookSway, TargetSway * Steady, DeltaTime, 9.0f);
	LookInput = FVector2D::ZeroVector;

	// --- sprint pose: weapon lowered and canted ---
	const FVector SprintLoc(-2.0f, 3.5f, -5.0f);
	const FRotator SprintRot(-12.0f, 14.0f, -16.0f);

	// --- visual recoil: kick back and up, then settle ---
	RecoilKick = FMath::FInterpTo(RecoilKick, 0.0f, DeltaTime, 12.0f);
	RecoilRollKick = FMath::FInterpTo(RecoilRollKick, 0.0f, DeltaTime, 10.0f);
	const float Kick = RecoilKick * VisualRecoilAmount * FMath::Lerp(1.0f, 0.55f, AimAlpha);
	const FVector KickLoc(-2.4f * Kick, 0.0f, 0.25f * Kick);
	const FRotator KickRot(2.2f * Kick, RecoilRollKick * 0.3f, RecoilRollKick * FMath::Lerp(1.0f, 0.4f, AimAlpha));

	// combine in camera space (X forward, Y right, Z up)
	const FVector OffsetLoc = BobLoc + BreathLoc + SprintLoc * SprintAlpha + KickLoc;
	const FRotator OffsetRot = BobRot + LookSway + SprintRot * SprintAlpha + KickRot;

	const FTransform Offset(OffsetRot, OffsetLoc);
	CurrentWeapon->GetFirstPersonArms()->SetRelativeTransform(CurrentWeapon->GetArmsCameraOffset() * Offset);
}

void AShooterCharacter::UpdateWeaponHUD(int32 CurrentAmmo, int32 MagazineSize)
{
	OnBulletCountUpdated.Broadcast(MagazineSize, CurrentAmmo);
}

FVector AShooterCharacter::GetWeaponTargetLocation()
{
	// trace ahead from the camera viewpoint
	FHitResult OutHit;

	const FVector Start = GetFirstPersonCameraComponent()->GetComponentLocation();
	const FVector End = Start + (GetFirstPersonCameraComponent()->GetForwardVector() * MaxAimDistance);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	GetWorld()->LineTraceSingleByChannel(OutHit, Start, End, ECC_Visibility, QueryParams);

	// return either the impact point or the trace end
	return OutHit.bBlockingHit ? OutHit.ImpactPoint : OutHit.TraceEnd;
}

void AShooterCharacter::AddWeaponClass(const TSubclassOf<AShooterWeapon>& WeaponClass)
{
	// do we already own this weapon?
	AShooterWeapon* OwnedWeapon = FindWeaponOfType(WeaponClass);

	if (!OwnedWeapon)
	{
		// spawn the new weapon
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.Instigator = this;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		SpawnParams.TransformScaleMethod = ESpawnActorScaleMethod::MultiplyWithRoot;

		AShooterWeapon* AddedWeapon = GetWorld()->SpawnActor<AShooterWeapon>(WeaponClass, GetActorTransform(), SpawnParams);

		if (AddedWeapon)
		{
			// add the weapon to the owned list
			OwnedWeapons.Add(AddedWeapon);

			// if we have an existing weapon, deactivate it
			if (CurrentWeapon)
			{
				CurrentWeapon->DeactivateWeapon();
			}

			// switch to the new weapon
			CurrentWeapon = AddedWeapon;
			CurrentWeapon->ActivateWeapon(PlayerTag);
		}
	}
}

void AShooterCharacter::OnWeaponActivated(AShooterWeapon* Weapon)
{
	// each gun has its own aim zoom (scopes magnify more)
	AimFieldOfView = (Weapon && Weapon->AdsFOV > 0.0f) ? Weapon->AdsFOV : 62.0f;

	// update the bullet counter
	OnBulletCountUpdated.Broadcast(Weapon->GetMagazineSize(), Weapon->GetBulletCount());

	// set the character mesh AnimInstances
	if (Weapon->GetFirstPersonAnimInstanceClass())
	{
		GetFirstPersonMesh()->SetAnimInstanceClass(Weapon->GetFirstPersonAnimInstanceClass());
	}
	GetMesh()->SetAnimInstanceClass(Weapon->GetThirdPersonAnimInstanceClass());

	// weapons with their own arms replace the character's first person arms
	GetFirstPersonMesh()->SetVisibility(!Weapon->UsesArmsRig(), false);

	// carry over the aiming state
	Weapon->SetAiming(bIsAiming);
}

void AShooterCharacter::OnWeaponDeactivated(AShooterWeapon* Weapon)
{
	// restore the character's first person arms
	GetFirstPersonMesh()->SetVisibility(true, false);
}

void AShooterCharacter::OnSemiWeaponRefire()
{
	// unused
}

AShooterWeapon* AShooterCharacter::FindWeaponOfType(TSubclassOf<AShooterWeapon> WeaponClass) const
{
	// check each owned weapon
	for (AShooterWeapon* Weapon : OwnedWeapons)
	{
		if (Weapon->IsA(WeaponClass))
		{
			return Weapon;
		}
	}

	// weapon not found
	return nullptr;

}

void AShooterCharacter::Die()
{
	// deactivate the weapon
	if (IsValid(CurrentWeapon))
	{
		CurrentWeapon->DeactivateWeapon();
	}

	// increment the team score
	if (AShooterGameMode* GM = Cast<AShooterGameMode>(GetWorld()->GetAuthGameMode()))
	{
		GM->IncrementTeamScore(TeamByte);
	}

	// grant the death tag to the character
	Tags.Add(DeathTag);
		
	// stop character movement
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();

	// disable collision
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// disable controls
	DisableInput(nullptr);

	// reset the bullet counter UI
	OnBulletCountUpdated.Broadcast(0, 0);

	// call the BP handler
	BP_OnDeath();

	// extraction rules: dying ends the raid and loses what you carried
	if (KestrelInventory && IsPlayerControlled())
	{
		KestrelInventory->FinishRaid(false);
		GetWorld()->GetTimerManager().SetTimer(RespawnTimer, this, &AShooterCharacter::RestartRaidAfterDeath, 12.0f, false);
		return;
	}

	// schedule character respawn
	GetWorld()->GetTimerManager().SetTimer(RespawnTimer, this, &AShooterCharacter::OnRespawn, RespawnTime, false);
}

void AShooterCharacter::RestartRaidAfterDeath()
{
	// back to the home screen (stash, shop, next deploy)
	UGameplayStatics::OpenLevel(this, FName(TEXT("Lvl_Home")));
}

void AShooterCharacter::DoInteractPressed()
{
	if (KestrelInventory && !IsDead()) { KestrelInventory->InteractPressed(); }
}

void AShooterCharacter::DoInteractReleased()
{
	if (KestrelInventory) { KestrelInventory->InteractReleased(); }
}

void AShooterCharacter::DoPickupToRig()
{
	if (KestrelInventory && !IsDead()) { KestrelInventory->PickupFocused(true); }
}

void AShooterCharacter::DoToggleBackpack()
{
	if (KestrelInventory && !IsDead()) { KestrelInventory->ToggleBackpack(); }
}

void AShooterCharacter::DoToggleMap()
{
	if (KestrelInventory && !IsDead()) { KestrelInventory->ToggleMap(); }
}

void AShooterCharacter::DoPing()
{
	if (KestrelInventory && !IsDead() && !KestrelInventory->IsUIOpen()) { KestrelInventory->PingLook(); }
}

bool AShooterCharacter::IsLootUIOpen() const
{
	return KestrelInventory && KestrelInventory->IsUIOpen();
}

void AShooterCharacter::OnRespawn()
{
	// destroy the character to force the PC to respawn
	Destroy();
}

bool AShooterCharacter::IsDead() const
{
	// the character is dead if their current HP drops to zero
	return CurrentHP <= 0.0f;
}

void AShooterCharacter::SetTeam(uint8 Team)
{
	TeamByte = Team;
}
