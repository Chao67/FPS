// Copyright Epic Games, Inc. All Rights Reserved.


#include "ShooterWeapon.h"
#include "Kismet/KismetMathLibrary.h"
#include "Engine/World.h"
#include "ShooterProjectile.h"
#include "ShooterWeaponHolder.h"
#include "Components/SceneComponent.h"
#include "TimerManager.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Pawn.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"
#include "KestrelGuns.h"

AShooterWeapon::AShooterWeapon()
{
	PrimaryActorTick.bCanEverTick = true;

	// create the root
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// create the first person mesh
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Mesh"));
	FirstPersonMesh->SetupAttachment(RootComponent);

	FirstPersonMesh->SetCollisionProfileName(FName("NoCollision"));
	FirstPersonMesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
	FirstPersonMesh->bOnlyOwnerSee = true;

	// create the third person mesh
	ThirdPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Third Person Mesh"));
	ThirdPersonMesh->SetupAttachment(RootComponent);

	ThirdPersonMesh->SetCollisionProfileName(FName("NoCollision"));
	ThirdPersonMesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::WorldSpaceRepresentation);
	ThirdPersonMesh->bOwnerNoSee = true;

	// create the optional first person arms rig. It stays empty unless a Blueprint assigns a mesh
	FirstPersonArms = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Arms"));
	FirstPersonArms->SetupAttachment(RootComponent);

	FirstPersonArms->SetCollisionProfileName(FName("NoCollision"));
	FirstPersonArms->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
	FirstPersonArms->bOnlyOwnerSee = true;
	FirstPersonArms->SetCastShadow(false);
	FirstPersonArms->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	// create the optional gloves, which copy the arms pose
	FirstPersonGloves = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Gloves"));
	FirstPersonGloves->SetupAttachment(FirstPersonArms);

	FirstPersonGloves->SetCollisionProfileName(FName("NoCollision"));
	FirstPersonGloves->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
	FirstPersonGloves->bOnlyOwnerSee = true;
	FirstPersonGloves->SetCastShadow(false);
	// muzzle flash light and sprite, hidden until we fire
	MuzzleFlashLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("Muzzle Flash Light"));
	MuzzleFlashLight->SetupAttachment(FirstPersonMesh);
	MuzzleFlashLight->SetIntensityUnits(ELightUnits::Candelas);
	MuzzleFlashLight->SetIntensity(1200.0f);
	MuzzleFlashLight->SetLightColor(FLinearColor(1.0f, 0.62f, 0.28f));
	MuzzleFlashLight->SetAttenuationRadius(650.0f);
	MuzzleFlashLight->SetCastShadows(false);
	MuzzleFlashLight->SetVisibility(false);

	MuzzleFlashMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Muzzle Flash Mesh"));
	MuzzleFlashMesh->SetupAttachment(FirstPersonMesh);
	MuzzleFlashMesh->SetCollisionProfileName(FName("NoCollision"));
	MuzzleFlashMesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
	MuzzleFlashMesh->bOnlyOwnerSee = true;
	MuzzleFlashMesh->SetCastShadow(false);
	MuzzleFlashMesh->SetVisibility(false);

	// default particle muzzle flashes (Neon Wex orange: medium + small, picked at random per shot)
	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> FlashMedium(TEXT("/Game/NW_MuzzleFX/Particle_FX/FXS_NS_MuzzleFlash_05.FXS_NS_MuzzleFlash_05"));
	static ConstructorHelpers::FObjectFinder<UNiagaraSystem> FlashSmall(TEXT("/Game/NW_MuzzleFX/Particle_FX/FXS_NS_MuzzleFlash_08.FXS_NS_MuzzleFlash_08"));
	if (FlashMedium.Succeeded()) { MuzzleFlashEffects.Add(FlashMedium.Object); }
	if (FlashSmall.Succeeded()) { MuzzleFlashEffects.Add(FlashSmall.Object); }
}

void AShooterWeapon::BeginPlay()
{
	Super::BeginPlay();

	// subscribe to the owner's destroyed delegate
	GetOwner()->OnDestroyed.AddDynamic(this, &AShooterWeapon::OnOwnerDestroyed);

	// cast the weapon owner
	WeaponOwner = Cast<IShooterWeaponHolder>(GetOwner());
	PawnOwner = Cast<APawn>(GetOwner());

	// fill the first ammo clip
	CurrentBullets = MagazineSize;

	// make the gloves follow the arms rig pose
	if (UsesArmsRig() && FirstPersonGloves->GetSkeletalMeshAsset())
	{
		FirstPersonGloves->SetLeaderPoseComponent(FirstPersonArms);
	}

	// attach the meshes to the owner
	WeaponOwner->AttachWeaponMeshes(this);

	// put the muzzle flash at the barrel tip
	USceneComponent* FlashParent = FirstPersonMesh;
	FName FlashSocket = MuzzleSocketName;
	if (UsesArmsRig() && FirstPersonArms->DoesSocketExist(MuzzleFlashSocket))
	{
		FlashParent = FirstPersonArms;
		FlashSocket = MuzzleFlashSocket;
	}
	MuzzleFlashBaseTransform = MuzzleFlashMesh->GetRelativeTransform();
	if (MuzzleFlashEffects.Num() > 0)
	{
		// particle flashes live on the gun itself, at the measured barrel tip
		const bool bHasSocket = FirstPersonMesh->DoesSocketExist(MuzzleSocketName);
		MuzzleFlashLight->AttachToComponent(FirstPersonMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, bHasSocket ? MuzzleSocketName : NAME_None);
		MuzzleFlashLight->SetRelativeLocation(bHasSocket ? FVector(8.0f, 0.0f, 0.0f) : MuzzleTipOffset + FVector(8.0f, 0.0f, 0.0f));
		MuzzleFlashMesh->SetVisibility(false);
	}
	else
	{
		MuzzleFlashLight->AttachToComponent(FlashParent, FAttachmentTransformRules::SnapToTargetNotIncludingScale, FlashSocket);
		MuzzleFlashMesh->AttachToComponent(FlashParent, FAttachmentTransformRules::KeepRelativeTransform, FlashSocket);
		MuzzleFlashMesh->SetRelativeTransform(MuzzleFlashBaseTransform);
	}
}

void AShooterWeapon::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// clear the refire and reload timers
	GetWorld()->GetTimerManager().ClearTimer(RefireTimer);
	GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);
}

void AShooterWeapon::OnOwnerDestroyed(AActor* DestroyedActor)
{
	// ensure this weapon is destroyed when the owner is destroyed
	Destroy();
}

void AShooterWeapon::ActivateWeapon(const FName& OwnerTag)
{
	// save the owner tag for perception noise detection
	NoiseOwnerTag = OwnerTag;

	// unhide this weapon
	SetActorHiddenInGame(false);

	// notify the owner
	WeaponOwner->OnWeaponActivated(this);

	// play the equip animation on the arms rig
	if (UsesArmsRig())
	{
		PlayMeshMontage(FirstPersonArms, ArmsEquipMontage);
	}
}

void AShooterWeapon::DeactivateWeapon()
{
	// ensure we're no longer firing, reloading or aiming this weapon while deactivated
	StopFiring();
	CancelReload();
	bIsAimingDownSights = false;

	// hide the weapon
	SetActorHiddenInGame(true);

	// notify the owner
	WeaponOwner->OnWeaponDeactivated(this);
}

void AShooterWeapon::StartFiring()
{
	// raise the firing flag
	bIsFiring = true;

	// check how much time has passed since we last shot
	// this may be under the refire rate if the weapon shoots slow enough and the player is spamming the trigger
	const float TimeSinceLastShot = GetWorld()->GetTimeSeconds() - TimeOfLastShot;

	if (TimeSinceLastShot > RefireRate)
	{
		// fire the weapon right away
		Fire();

	} else {

		// if we're full auto, schedule the next shot
		if (bFullAuto)
		{
			GetWorld()->GetTimerManager().SetTimer(RefireTimer, this, &AShooterWeapon::Fire, TimeSinceLastShot, false);
		}

	}
}

void AShooterWeapon::StopFiring()
{
	// lower the firing flag
	bIsFiring = false;

	// clear the refire timer
	GetWorld()->GetTimerManager().ClearTimer(RefireTimer);
}

void AShooterWeapon::Fire()
{
	// ensure the player still wants to fire. They may have let go of the trigger
	if (!bIsFiring || bIsReloading)
	{
		return;
	}

	// an empty magazine needs a reload before we can shoot again
	if (CurrentBullets <= 0)
	{
		Reload();
		return;
	}
	
	// fire a projectile at the target
	FireProjectile(WeaponOwner->GetWeaponTargetLocation());

	// update the time of our last shot
	TimeOfLastShot = GetWorld()->GetTimeSeconds();

	// make noise so the AI perception system can hear us
	MakeNoise(ShotLoudness, PawnOwner, PawnOwner->GetActorLocation(), ShotNoiseRange, NoiseOwnerTag);

	// are we full auto?
	if (bFullAuto)
	{
		// schedule the next shot
		GetWorld()->GetTimerManager().SetTimer(RefireTimer, this, &AShooterWeapon::Fire, RefireRate, false);
	} else {

		// for semi-auto weapons, schedule the cooldown notification
		GetWorld()->GetTimerManager().SetTimer(RefireTimer, this, &AShooterWeapon::FireCooldownExpired, RefireRate, false);

	}
}

void AShooterWeapon::FireCooldownExpired()
{
	// notify the owner
	WeaponOwner->OnSemiWeaponRefire();
}

void AShooterWeapon::FireProjectile(const FVector& TargetLocation)
{
	// get the projectile transform
	FTransform ProjectileTransform = CalculateProjectileSpawnTransform(TargetLocation);
	
	// spawn the projectile
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.TransformScaleMethod = ESpawnActorScaleMethod::OverrideRootScale;
	SpawnParams.Owner = GetOwner();
	SpawnParams.Instigator = PawnOwner;

	AShooterProjectile* Projectile = GetWorld()->SpawnActor<AShooterProjectile>(ProjectileClass, ProjectileTransform, SpawnParams);

	// set the noise tag on the projectile
	if (Projectile)
	{
		Projectile->SetNoiseTag(NoiseOwnerTag);
		if (DamageOverride > 0.0f || MuzzleVelocity > 0.0f)
		{
			Projectile->SetBallistics(DamageOverride, MuzzleVelocity);
		}
	}

	// sustained fire opens the cone; it settles again within about half a second
	{
		const float Now = GetWorld()->GetTimeSeconds();
		Bloom = FMath::Max(0.0f, Bloom - (Now - LastBloomTime) * 2.0f);
		Bloom = FMath::Min(1.0f, Bloom + (bFullAuto ? 0.12f : 0.3f));
		LastBloomTime = Now;
	}

	// play the firing montage
	WeaponOwner->PlayFiringMontage(FiringMontage);

	// muzzle flash
	ShowMuzzleFlash();

	// arms rig weapons animate their own arms and weapon mesh
	if (UsesArmsRig())
	{
		PlayMeshMontage(FirstPersonArms, ArmsFireMontage);
		PlayMeshMontage(FirstPersonMesh, WeaponFireMontage);
	}

	// add recoil
	WeaponOwner->AddWeaponRecoil(FiringRecoil);

	// consume bullets
	--CurrentBullets;

	// update the weapon HUD
	WeaponOwner->UpdateWeaponHUD(CurrentBullets, MagazineSize);

	// if the clip is depleted, reload it
	if (CurrentBullets <= 0)
	{
		Reload();
	}
}

void AShooterWeapon::Reload()
{
	// ignore if we're already reloading or the magazine is full
	if (bIsReloading || CurrentBullets >= MagazineSize)
	{
		return;
	}

	const bool bEmpty = CurrentBullets <= 0;

	// stop any pending shots while we reload
	GetWorld()->GetTimerManager().ClearTimer(RefireTimer);

	bIsReloading = true;

	float ReloadTime = bEmpty ? ReloadEmptyDuration : ReloadDuration;

	if (UsesArmsRig())
	{
		// pick the empty or tactical reload animations, falling back to the tactical ones
		UAnimMontage* ArmsMontage = (bEmpty && ArmsReloadEmptyMontage) ? ArmsReloadEmptyMontage : ArmsReloadMontage;
		UAnimMontage* WeaponMontage = (bEmpty && WeaponReloadEmptyMontage) ? WeaponReloadEmptyMontage : WeaponReloadMontage;

		const float ArmsLength = PlayMeshMontage(FirstPersonArms, ArmsMontage);
		PlayMeshMontage(FirstPersonMesh, WeaponMontage);

		// match the reload to the animation so bullets appear when the new magazine is seated
		if (ArmsLength > 0.0f)
		{
			ReloadTime = ArmsLength;
		}
	}

	GetWorld()->GetTimerManager().SetTimer(ReloadTimer, this, &AShooterWeapon::FinishReload, FMath::Max(ReloadTime, 0.1f), false);
}

void AShooterWeapon::CancelReload()
{
	if (!bIsReloading)
	{
		return;
	}

	bIsReloading = false;
	GetWorld()->GetTimerManager().ClearTimer(ReloadTimer);

	// stop the reload animations
	for (USkeletalMeshComponent* Mesh : { FirstPersonArms, FirstPersonMesh })
	{
		if (Mesh && Mesh->GetAnimInstance())
		{
			Mesh->GetAnimInstance()->Montage_Stop(0.15f);
		}
	}
}

void AShooterWeapon::FinishReload()
{
	bIsReloading = false;

	// refill the magazine
	CurrentBullets = MagazineSize;

	// update the weapon HUD
	WeaponOwner->UpdateWeaponHUD(CurrentBullets, MagazineSize);

	// resume full auto fire if the trigger is still held
	if (bIsFiring && bFullAuto)
	{
		Fire();
	}
}

void AShooterWeapon::ShowMuzzleFlash()
{
	// pick one of the particle flashes at random
	TArray<UNiagaraSystem*> ValidEffects;
	for (UNiagaraSystem* Effect : MuzzleFlashEffects)
	{
		if (Effect)
		{
			ValidEffects.Add(Effect);
		}
	}

	if (ValidEffects.Num() > 0)
	{
		UNiagaraSystem* Effect = ValidEffects[FMath::RandRange(0, ValidEffects.Num() - 1)];
		const bool bHasSocket = FirstPersonMesh->DoesSocketExist(MuzzleSocketName);
		const FRotator Spin(0.0f, 0.0f, FMath::FRandRange(0.0f, 360.0f));
		const float Scale = MuzzleFlashEffectScale * FMath::FRandRange(0.85f, 1.15f);

		if (UNiagaraComponent* FX = UNiagaraFunctionLibrary::SpawnSystemAttached(Effect, FirstPersonMesh,
			bHasSocket ? MuzzleSocketName : NAME_None, bHasSocket ? FVector::ZeroVector : MuzzleTipOffset,
			Spin, FVector(Scale), EAttachLocation::KeepRelativeOffset, true, ENCPoolMethod::AutoRelease))
		{
			FX->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
			FX->SetOnlyOwnerSee(true);
			FX->SetCastShadow(false);
		}
	}
	else if (MuzzleFlashMesh->GetStaticMesh())
	{
		// vary the flash so consecutive shots don't look identical
		const float Scale = FMath::FRandRange(0.75f, 1.25f);
		const FQuat Spin(FVector::ForwardVector, FMath::DegreesToRadians(FMath::FRandRange(0.0f, 360.0f)));
		MuzzleFlashMesh->SetRelativeRotation(Spin * MuzzleFlashBaseTransform.GetRotation());
		MuzzleFlashMesh->SetRelativeScale3D(MuzzleFlashBaseTransform.GetScale3D() * Scale);
		MuzzleFlashMesh->SetVisibility(true);
	}

	MuzzleFlashLight->SetIntensity(FMath::FRandRange(900.0f, 1500.0f));
	MuzzleFlashLight->SetVisibility(true);

	GetWorld()->GetTimerManager().SetTimer(MuzzleFlashTimer, this, &AShooterWeapon::HideMuzzleFlash, MuzzleFlashDuration, false);
}

void AShooterWeapon::HideMuzzleFlash()
{
	MuzzleFlashMesh->SetVisibility(false);
	MuzzleFlashLight->SetVisibility(false);
}

bool AShooterWeapon::UsesArmsRig() const
{
	return FirstPersonArms && FirstPersonArms->GetSkeletalMeshAsset() != nullptr;
}

float AShooterWeapon::PlayMeshMontage(USkeletalMeshComponent* Mesh, UAnimMontage* Montage) const
{
	if (!Mesh || !Montage)
	{
		return 0.0f;
	}

	if (UAnimInstance* AnimInstance = Mesh->GetAnimInstance())
	{
		return AnimInstance->Montage_Play(Montage);
	}

	return 0.0f;
}

FTransform AShooterWeapon::CalculateProjectileSpawnTransform(const FVector& TargetLocation) const
{
	// find the muzzle location. Weapons without a muzzle socket shoot from the owner's viewpoint
	FVector MuzzleLoc;
	if (FirstPersonMesh->DoesSocketExist(MuzzleSocketName))
	{
		MuzzleLoc = FirstPersonMesh->GetSocketLocation(MuzzleSocketName);
	}
	else
	{
		MuzzleLoc = PawnOwner ? PawnOwner->GetPawnViewLocation() : GetActorLocation();
	}

	// calculate the spawn location ahead of the muzzle
	const FVector SpawnLoc = MuzzleLoc + ((TargetLocation - MuzzleLoc).GetSafeNormal() * MuzzleOffset);

	// find the aim rotation vector while applying some variance to the target 
	FRotator AimRot;
	if (SpreadDegrees > 0.0f)
	{
		// Kestrel guns: angular cone that tightens when aiming and blooms with sustained fire
		const float Cone = SpreadDegrees * (bIsAimingDownSights ? AdsSpreadScale : 1.0f) * (1.0f + Bloom * 1.5f);
		const FVector Dir = (TargetLocation - SpawnLoc).GetSafeNormal();
		AimRot = (Cone > 0.001f ? FMath::VRandCone(Dir, FMath::DegreesToRadians(Cone * 0.5f)) : Dir).Rotation();
	}
	else
	{
		AimRot = UKismetMathLibrary::FindLookAtRotation(SpawnLoc, TargetLocation + (UKismetMathLibrary::RandomUnitVector() * AimVariance * (bIsAimingDownSights ? AimingVarianceScale : 1.0f)));
	}

	// return the built transform
	return FTransform(AimRot, SpawnLoc, FVector::OneVector);
}

const TSubclassOf<UAnimInstance>& AShooterWeapon::GetFirstPersonAnimInstanceClass() const
{
	return FirstPersonAnimInstanceClass;
}

const TSubclassOf<UAnimInstance>& AShooterWeapon::GetThirdPersonAnimInstanceClass() const
{
	return ThirdPersonAnimInstanceClass;
}

void AShooterWeapon::ApplyGunDef(const FKestrelGunDef& Def)
{
	GunName = Def.Name;
	GunCaliber = Def.Caliber;
	MagazineSize = Def.Magazine;
	CurrentBullets = Def.Magazine;
	RefireRate = 60.0f / FMath::Max(1.0f, Def.RPM);
	bFullAuto = Def.bFullAuto;
	FiringRecoil = Def.RecoilVertical;
	RecoilHorizontal = Def.RecoilHorizontal;
	SpreadDegrees = Def.HipSpread;
	AdsSpreadScale = Def.AdsSpreadScale;
	DamageOverride = Def.Damage;
	MuzzleVelocity = Def.MuzzleVelocity;
	AdsFOV = Def.AdsFOV;
	bHasScope = Def.bScope;
	ReloadDuration = Def.ReloadTime;
	ReloadEmptyDuration = Def.ReloadTime + 0.5f;

	if (WeaponOwner)
	{
		WeaponOwner->UpdateWeaponHUD(CurrentBullets, MagazineSize);
	}
}
