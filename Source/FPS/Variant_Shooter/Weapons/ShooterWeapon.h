// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShooterWeaponHolder.h"
#include "Animation/AnimInstance.h"
#include "ShooterWeapon.generated.h"

class IShooterWeaponHolder;
class AShooterProjectile;
class USkeletalMeshComponent;
class UAnimMontage;
class UAnimInstance;
class UPointLightComponent;
class UStaticMeshComponent;
class UNiagaraSystem;

/**
 *  Base class for a simple first person shooter weapon
 *  Provides both first person and third person perspective meshes
 *  Handles ammo and firing logic
 *  Interacts with the weapon owner through the ShooterWeaponHolder interface
 */
UCLASS(abstract)
class FPS_API AShooterWeapon : public AActor
{
	GENERATED_BODY()
	
	/** First person perspective mesh */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* FirstPersonMesh;

	/** Third person perspective mesh */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* ThirdPersonMesh;

	/** Optional first person arms rig. Weapons that ship with their own animated arms set a mesh here.
	 *  When set, the arms are attached to the owner's camera and the first person weapon mesh is attached to the arms. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* FirstPersonArms;

	/** Optional cosmetic mesh (e.g. gloves) that copies the arms rig pose */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* FirstPersonGloves;

	/** Brief light burst at the muzzle when firing */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UPointLightComponent* MuzzleFlashLight;

	/** Flash sprite mesh at the muzzle when firing (assign a mesh and additive material in the Blueprint) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* MuzzleFlashMesh;

protected:

	/** Bone or socket on the arms rig the first person weapon mesh attaches to */
	UPROPERTY(EditAnywhere, Category="Arms Rig")
	FName ArmsWeaponSocket = FName("hand_r");

	/** Transform of the arms rig relative to the owner's first person camera */
	UPROPERTY(EditAnywhere, Category="Arms Rig")
	FTransform ArmsCameraOffset = FTransform(FRotator(0.0f, -90.0f, 0.0f), FVector(7.0f, 0.0f, -162.6f));

	/** Transform of the first person weapon mesh relative to the arms weapon socket */
	UPROPERTY(EditAnywhere, Category="Arms Rig")
	FTransform WeaponArmsOffset = FTransform(FRotator(-10.45f, 167.6f, 11.11f), FVector(-8.66f, 2.84f, 0.83f));

	/** Arms montage played when firing (arms rig weapons only) */
	UPROPERTY(EditAnywhere, Category="Animation|Arms Rig")
	UAnimMontage* ArmsFireMontage;

	/** Weapon mesh montage played when firing (arms rig weapons only) */
	UPROPERTY(EditAnywhere, Category="Animation|Arms Rig")
	UAnimMontage* WeaponFireMontage;

	/** Arms montage played when reloading with bullets left in the magazine */
	UPROPERTY(EditAnywhere, Category="Animation|Arms Rig")
	UAnimMontage* ArmsReloadMontage;

	/** Weapon mesh montage played when reloading with bullets left in the magazine */
	UPROPERTY(EditAnywhere, Category="Animation|Arms Rig")
	UAnimMontage* WeaponReloadMontage;

	/** Arms montage played when reloading an empty magazine */
	UPROPERTY(EditAnywhere, Category="Animation|Arms Rig")
	UAnimMontage* ArmsReloadEmptyMontage;

	/** Weapon mesh montage played when reloading an empty magazine */
	UPROPERTY(EditAnywhere, Category="Animation|Arms Rig")
	UAnimMontage* WeaponReloadEmptyMontage;

	/** Arms montage played when the weapon is equipped */
	UPROPERTY(EditAnywhere, Category="Animation|Arms Rig")
	UAnimMontage* ArmsEquipMontage;

	/** Socket the muzzle flash attaches to: looked up on the arms rig first, then on the first person weapon mesh */
	UPROPERTY(EditAnywhere, Category="Muzzle Flash")
	FName MuzzleFlashSocket = FName("weapon_r_muzzle");

	/** Particle muzzle flashes; one is picked at random per shot. When set, the flash mesh is not used */
	UPROPERTY(EditAnywhere, Category="Muzzle Flash")
	TArray<TObjectPtr<UNiagaraSystem>> MuzzleFlashEffects;

	/** Barrel tip position in the first person weapon mesh's local space (used when the mesh has no MuzzleSocketName socket) */
	UPROPERTY(EditAnywhere, Category="Muzzle Flash")
	FVector MuzzleTipOffset = FVector(60.5f, 0.0f, 8.0f);

	/** Size multiplier for the particle muzzle flash */
	UPROPERTY(EditAnywhere, Category="Muzzle Flash", meta = (ClampMin = 0.05, ClampMax = 5))
	float MuzzleFlashEffectScale = 0.7f;

	/** How long each muzzle flash is visible */
	UPROPERTY(EditAnywhere, Category="Muzzle Flash", meta = (ClampMin = 0, ClampMax = 0.5, Units = "s"))
	float MuzzleFlashDuration = 0.045f;

	/** Timer that hides the muzzle flash */
	FTimerHandle MuzzleFlashTimer;

	/** Muzzle flash mesh transform as authored in the Blueprint */
	FTransform MuzzleFlashBaseTransform;

	/** Reload time used when no reload montage is available (e.g. AI owners) */
	UPROPERTY(EditAnywhere, Category="Ammo", meta = (ClampMin = 0, ClampMax = 10, Units = "s"))
	float ReloadDuration = 2.4f;

	/** Reload time for an empty magazine when no reload montage is available */
	UPROPERTY(EditAnywhere, Category="Ammo", meta = (ClampMin = 0, ClampMax = 10, Units = "s"))
	float ReloadEmptyDuration = 2.9f;

	/** If true, the weapon is currently reloading and cannot fire */
	bool bIsReloading = false;

	/** Multiplier applied to aim variance while aiming down sights */
	UPROPERTY(EditAnywhere, Category="Aim", meta = (ClampMin = 0, ClampMax = 1))
	float AimingVarianceScale = 0.15f;

	/** True while the owner is aiming down sights */
	bool bIsAimingDownSights = false;

	/** Timer that completes the reload */
	FTimerHandle ReloadTimer;

	/** Cast pointer to the weapon owner */
	IShooterWeaponHolder* WeaponOwner;

	/** Type of projectiles this weapon will shoot */
	UPROPERTY(EditAnywhere, Category="Ammo")
	TSubclassOf<AShooterProjectile> ProjectileClass;

	/** Number of bullets in a magazine */
	UPROPERTY(EditAnywhere, Category="Ammo", meta = (ClampMin = 0, ClampMax = 100))
	int32 MagazineSize = 10;

	/** Number of bullets in the current magazine */
	int32 CurrentBullets = 0;
	
	/** Animation montage to play when firing this weapon */
	UPROPERTY(EditAnywhere, Category="Animation")
	UAnimMontage* FiringMontage;

	/** AnimInstance class to set for the first person character mesh when this weapon is active */
	UPROPERTY(EditAnywhere, Category="Animation")
	TSubclassOf<UAnimInstance> FirstPersonAnimInstanceClass;

	/** AnimInstance class to set for the third person character mesh when this weapon is active */
	UPROPERTY(EditAnywhere, Category="Animation")
	TSubclassOf<UAnimInstance> ThirdPersonAnimInstanceClass;

	/** Cone half-angle for variance while aiming */
	UPROPERTY(EditAnywhere, Category="Aim", meta = (ClampMin = 0, ClampMax = 90, Units = "Degrees"))
	float AimVariance = 0.0f;

	/** Amount of firing recoil to apply to the owner */
	UPROPERTY(EditAnywhere, Category="Aim", meta = (ClampMin = 0, ClampMax = 100))
	float FiringRecoil = 0.0f;

	/** Name of the first person muzzle socket where projectiles will spawn */
	UPROPERTY(EditAnywhere, Category="Aim")
	FName MuzzleSocketName;

	/** Distance ahead of the muzzle that bullets will spawn at */
	UPROPERTY(EditAnywhere, Category="Aim", meta = (ClampMin = 0, ClampMax = 1000, Units = "cm"))
	float MuzzleOffset = 10.0f;

	/** If true, this weapon will automatically fire at the refire rate */
	UPROPERTY(EditAnywhere, Category="Refire")
	bool bFullAuto = false;

	/** Time between shots for this weapon. Affects both full auto and semi auto modes */
	UPROPERTY(EditAnywhere, Category="Refire", meta = (ClampMin = 0, ClampMax = 5, Units = "s"))
	float RefireRate = 0.5f;

	/** Game time of last shot fired, used to enforce refire rate on semi auto */
	float TimeOfLastShot = 0.0f;

	/** If true, the weapon is currently firing */
	bool bIsFiring = false;

	/** Timer to handle full auto refiring */
	FTimerHandle RefireTimer;

	/** Cast pawn pointer to the owner for AI perception system interactions */
	UPROPERTY()
	TObjectPtr<APawn> PawnOwner;

	/** Loudness of the shot for AI perception system interactions */
	UPROPERTY(EditAnywhere, Category="Perception", meta = (ClampMin = 0, ClampMax = 100))
	float ShotLoudness = 1.0f;

	/** Max range of shot AI perception noise */
	UPROPERTY(EditAnywhere, Category="Perception", meta = (ClampMin = 0, ClampMax = 100000, Units = "cm"))
	float ShotNoiseRange = 300.0f;

	/** Tag to apply to noise generated by shooting this weapon */
	UPROPERTY(EditAnywhere, Category="Perception")
	FName NoiseOwnerTag = FName("Shot");

public:	

	/** Constructor */
	AShooterWeapon();

protected:
	
	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Gameplay Cleanup */
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

protected:

	/** Called when the weapon's owner is destroyed */
	UFUNCTION()
	void OnOwnerDestroyed(AActor* DestroyedActor);

public:

	/** Activates this weapon and gets it ready to fire */
	void ActivateWeapon(const FName& OwnerTag);

	/** Deactivates this weapon */
	void DeactivateWeapon();

	/** Start firing this weapon */
	void StartFiring();

	/** Stop firing this weapon */
	void StopFiring();

	/** Reloads the magazine. Plays reload montages for arms rig weapons. Does nothing if full or already reloading */
	UFUNCTION(BlueprintCallable, Category="Weapon")
	void Reload();

	/** Interrupts an in-progress reload without refilling the magazine */
	void CancelReload();

	/** Sets whether the owner is aiming down sights (tightens spread) */
	void SetAiming(bool bAiming) { bIsAimingDownSights = bAiming; }

	/** Returns true while the weapon is reloading */
	UFUNCTION(BlueprintPure, Category="Weapon")
	bool IsReloading() const { return bIsReloading; }

	/** Returns true if this weapon provides its own first person arms rig */
	UFUNCTION(BlueprintPure, Category="Weapon")
	bool UsesArmsRig() const;

protected:

	/** Refills the magazine once the reload time has elapsed */
	void FinishReload();

	/** Shows the muzzle flash for a moment */
	void ShowMuzzleFlash();

	/** Hides the muzzle flash */
	void HideMuzzleFlash();

	/** Plays a montage on a mesh if both are valid. Returns the montage length, or 0 if nothing played */
	float PlayMeshMontage(USkeletalMeshComponent* Mesh, UAnimMontage* Montage) const;

	/** Fire the weapon */
	virtual void Fire();

	/** Called when the refire rate time has passed while shooting semi auto weapons */
	void FireCooldownExpired();

	/** Fire a projectile towards the target location */
	virtual void FireProjectile(const FVector& TargetLocation);

	/** Calculates the spawn transform for projectiles shot by this weapon */
	FTransform CalculateProjectileSpawnTransform(const FVector& TargetLocation) const;

public:

	/** Returns the first person mesh */
	UFUNCTION(BlueprintPure, Category="Weapon")
	USkeletalMeshComponent* GetFirstPersonMesh() const { return FirstPersonMesh; };

	/** Returns the third person mesh */
	UFUNCTION(BlueprintPure, Category="Weapon")
	USkeletalMeshComponent* GetThirdPersonMesh() const { return ThirdPersonMesh; };

	/** Returns the first person arms rig mesh */
	UFUNCTION(BlueprintPure, Category="Weapon")
	USkeletalMeshComponent* GetFirstPersonArms() const { return FirstPersonArms; };

	/** Returns the arms rig transform relative to the owner camera */
	const FTransform& GetArmsCameraOffset() const { return ArmsCameraOffset; }

	/** Returns the weapon mesh transform relative to the arms socket */
	const FTransform& GetWeaponArmsOffset() const { return WeaponArmsOffset; }

	/** Returns the arms socket the weapon mesh attaches to */
	FName GetArmsWeaponSocket() const { return ArmsWeaponSocket; }

	/** Returns the first person anim instance class */
	const TSubclassOf<UAnimInstance>& GetFirstPersonAnimInstanceClass() const;

	/** Returns the third person anim instance class */
	const TSubclassOf<UAnimInstance>& GetThirdPersonAnimInstanceClass() const;

	/** Returns the magazine size */
	int32 GetMagazineSize() const { return MagazineSize; };

	/** Returns the current bullet count */
	int32 GetBulletCount() const { return CurrentBullets; }

	// --- Kestrel gun stats (filled by ApplyGunDef) ---

	/** Display name, e.g. "M4A1 Rifle". Empty = template weapon. */
	FString GunName;
	FString GunCaliber;

	/** Angular hip-fire cone in degrees (0 = use template AimVariance). */
	float SpreadDegrees = 0.0f;
	float AdsSpreadScale = 0.1f;

	/** Sideways kick per shot (degrees). FiringRecoil holds the vertical kick. */
	float RecoilHorizontal = 0.3f;

	/** Projectile overrides (<= 0 keeps the projectile blueprint values). */
	float DamageOverride = 0.0f;
	float MuzzleVelocity = 0.0f;

	/** Aim FOV for this gun and whether it uses a magnified scope overlay. */
	float AdsFOV = 0.0f;
	bool bHasScope = false;

	/** Spread bloom from sustained fire (0..1). */
	float Bloom = 0.0f;
	float LastBloomTime = 0.0f;

	void ApplyGunDef(const struct FKestrelGunDef& Def);
	bool IsFullAuto() const { return bFullAuto; }
	float GetRecoilVertical() const { return FiringRecoil; }
};
