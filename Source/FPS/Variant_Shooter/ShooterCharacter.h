// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "FPSCharacter.h"
#include "ShooterWeaponHolder.h"
#include "ShooterCharacter.generated.h"

class AShooterWeapon;
class UInputAction;
class UInputComponent;
class UPawnNoiseEmitterComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBulletCountUpdatedDelegate, int32, MagazineSize, int32, Bullets);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDamagedDelegate, float, LifePercent);

/**
 *  A player controllable first person shooter character
 *  Manages a weapon inventory through the IShooterWeaponHolder interface
 *  Manages health and death
 */
UCLASS(abstract)
class FPS_API AShooterCharacter : public AFPSCharacter, public IShooterWeaponHolder
{
	GENERATED_BODY()
	
	/** AI Noise emitter component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UPawnNoiseEmitterComponent* PawnNoiseEmitter;

	/** Backpack, chest rig, gear and raid stats */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	class UKestrelInventoryComponent* KestrelInventory;

protected:

	/** Fire weapon input action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* FireAction;

	/** Switch weapon input action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* SwitchWeaponAction;

	/** Reload input action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* ReloadAction;

	/** Name of the first person mesh weapon socket */
	UPROPERTY(EditAnywhere, Category ="Weapons")
	FName FirstPersonWeaponSocket = FName("HandGrip_R");

	/** Name of the third person mesh weapon socket */
	UPROPERTY(EditAnywhere, Category ="Weapons")
	FName ThirdPersonWeaponSocket = FName("HandGrip_R");

	/** Max distance to use for aim traces */
	UPROPERTY(EditAnywhere, Category ="Aim", meta = (ClampMin = 0, ClampMax = 100000, Units = "cm"))
	float MaxAimDistance = 10000.0f;

	/** Max HP this character can have */
	UPROPERTY(EditAnywhere, Category="Health")
	float MaxHP = 500.0f;

	/** Current HP remaining to this character */
	float CurrentHP = 0.0f;

	/** Team ID for this character*/
	UPROPERTY(EditAnywhere, Category="Team")
	uint8 TeamByte = 0;

	/** Actor tag to grant this character when it dies */
	UPROPERTY(EditAnywhere, Category="Team")
	FName DeathTag = FName("Dead");

	/** Tag to pass to weapons and projectiles to identify their AI perception noise as player-generated */
	UPROPERTY(EditAnywhere, Category="Tags")
	FName PlayerTag = FName("Player");

	/** List of weapons picked up by the character */
	UPROPERTY()
	TArray<AShooterWeapon*> OwnedWeapons;

	/** Weapon currently equipped and ready to shoot with */
	UPROPERTY()
	TObjectPtr<AShooterWeapon> CurrentWeapon;

	UPROPERTY(EditAnywhere, Category ="Destruction", meta = (ClampMin = 0, ClampMax = 10, Units = "s"))
	float RespawnTime = 5.0f;

	FTimerHandle RespawnTimer;

	/** Sprint input action (hold) */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* SprintAction;

	/** Aim down sights input action (hold) */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* AimAction;

	/** Movement speeds */
	UPROPERTY(EditAnywhere, Category ="Movement", meta = (Units = "cm/s"))
	float WalkSpeed = 420.0f;

	UPROPERTY(EditAnywhere, Category ="Movement", meta = (Units = "cm/s"))
	float SprintSpeed = 680.0f;

	UPROPERTY(EditAnywhere, Category ="Movement", meta = (Units = "cm/s"))
	float AimWalkSpeed = 230.0f;

	/** Camera field of view while aiming down sights */
	UPROPERTY(EditAnywhere, Category ="Aim", meta = (ClampMin = 20, ClampMax = 120, Units = "Degrees"))
	float AimFieldOfView = 62.0f;

	/** How fast the camera zooms in and out when aiming */
	UPROPERTY(EditAnywhere, Category ="Aim", meta = (ClampMin = 1, ClampMax = 40))
	float AimZoomSpeed = 12.0f;

	/** Weapon bob amount while walking (cm) and the multiplier while sprinting */
	UPROPERTY(EditAnywhere, Category ="Weapon Feel")
	float WalkBobAmount = 0.7f;

	UPROPERTY(EditAnywhere, Category ="Weapon Feel")
	float SprintBobMultiplier = 2.6f;

	/** How much the weapon lags behind mouse movement */
	UPROPERTY(EditAnywhere, Category ="Weapon Feel")
	float LookSwayAmount = 1.6f;

	/** Strength of the visual kick on each shot */
	UPROPERTY(EditAnywhere, Category ="Weapon Feel")
	float VisualRecoilAmount = 1.0f;

	/** Sideways recoil as a fraction of vertical recoil */
	UPROPERTY(EditAnywhere, Category ="Recoil", meta = (ClampMin = 0, ClampMax = 2))
	float RecoilHorizontalRatio = 0.45f;

	/** Extra climb per consecutive shot in a burst (fraction), capped after 10 shots */
	UPROPERTY(EditAnywhere, Category ="Recoil", meta = (ClampMin = 0, ClampMax = 1))
	float RecoilBurstGrowth = 0.07f;

	/** Fraction of the accumulated recoil the view returns after you stop shooting */
	UPROPERTY(EditAnywhere, Category ="Recoil", meta = (ClampMin = 0, ClampMax = 1))
	float RecoilRecoveryFraction = 0.65f;

	/** How fast the view recovers after shooting */
	UPROPERTY(EditAnywhere, Category ="Recoil", meta = (ClampMin = 0, ClampMax = 30))
	float RecoilRecoverySpeed = 7.0f;

	/** Recoil runtime state */
	FVector2D PendingRecoil = FVector2D::ZeroVector;     // X = yaw, Y = pitch still to apply
	FVector2D RecoilToRecover = FVector2D::ZeroVector;
	float LastShotTime = -100.0f;
	int32 ShotsInBurst = 0;
	float RecoilRollKick = 0.0f;

	/** Runtime state */
	bool bWantsToSprint = false;
	bool bIsAiming = false;
	float HipFieldOfView = 90.0f;
	float SprintAlpha = 0.0f;
	float AimAlpha = 0.0f;
	float BobTime = 0.0f;
	float BobWeight = 0.0f;
	float RecoilKick = 0.0f;

	/** Camera punch from firing: extra FOV and a small view shake that settle quickly. */
	float FovPunch = 0.0f;
	FRotator ShakeOffset = FRotator::ZeroRotator;
	FRotator ShakeVelocity = FRotator::ZeroRotator;
	FVector2D LookInput = FVector2D::ZeroVector;
	FRotator LookSway = FRotator::ZeroRotator;

public:

	/** Bullet count updated delegate */
	FBulletCountUpdatedDelegate OnBulletCountUpdated;

	/** Damaged delegate */
	FDamagedDelegate OnDamaged;

public:

	/** Constructor */
	AShooterCharacter();

protected:

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Gameplay cleanup */
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	/** Set up input action bindings */
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;

public:

	/** Handle incoming damage */
	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

public:

	/** Handles aim inputs from either controls or UI interfaces */
	virtual void DoAim(float Yaw, float Pitch) override;

	/** Handles move inputs from either controls or UI interfaces */
	virtual void DoMove(float Right, float Forward)  override;

	/** Handles jump start inputs from either controls or UI interfaces */
	virtual void DoJumpStart()  override;

	/** Handles jump end inputs from either controls or UI interfaces */
	virtual void DoJumpEnd()  override;

	/** Handles start firing input */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoStartFiring();

	/** Handles stop firing input */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoStopFiring();

	/** Handles switch weapon input */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoSwitchWeapon();

	/** Handles reload inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoReload();

	/** Sprint inputs */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoSprintStart();

	UFUNCTION(BlueprintCallable, Category="Input")
	void DoSprintEnd();

	/** Aim down sights inputs */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoAimStart();

	UFUNCTION(BlueprintCallable, Category="Input")
	void DoAimEnd();

	/** Returns true while sprinting */
	UFUNCTION(BlueprintPure, Category="Movement")
	bool IsSprinting() const;

	/** Returns true while aiming down sights */
	UFUNCTION(BlueprintPure, Category="Aim")
	bool IsAiming() const { return bIsAiming; }

	/** 0..1 aim blend, for scope overlays. */
	float GetAimAlpha() const { return AimAlpha; }

	AShooterWeapon* GetCurrentWeapon() const { return CurrentWeapon; }

	/** Give a Kestrel gun by name (spawns its base blueprint and applies the stats). */
	void GiveGun(const FString& GunName);

	/** Apply the loadout chosen on the home screen. */
	void ApplyLoadout();

	/** Per frame update for movement speed, camera zoom and weapon feel */
	virtual void Tick(float DeltaTime) override;

protected:

	/** Updates procedural weapon sway, bob, sprint pose and recoil on the arms rig */
	void UpdateWeaponFeel(float DeltaTime);

	/** Smoothly applies camera recoil and recovers it after shooting stops */
	void UpdateRecoil(float DeltaTime);

	/** Feeds locomotion and aim state into the arms rig animation blueprint */
	void UpdateArmsAnimState();

public:

public:

	//~Begin IShooterWeaponHolder interface

	/** Attaches a weapon's meshes to the owner */
	virtual void AttachWeaponMeshes(AShooterWeapon* Weapon) override;

	/** Plays the firing montage for the weapon */
	virtual void PlayFiringMontage(UAnimMontage* Montage) override;

	/** Applies weapon recoil to the owner */
	virtual void AddWeaponRecoil(float Recoil) override;

	/** Updates the weapon's HUD with the current ammo count */
	virtual void UpdateWeaponHUD(int32 CurrentAmmo, int32 MagazineSize) override;

	/** Calculates and returns the aim location for the weapon */
	virtual FVector GetWeaponTargetLocation() override;

	/** Gives a weapon of this class to the owner */
	virtual void AddWeaponClass(const TSubclassOf<AShooterWeapon>& WeaponClass) override;

	/** Activates the passed weapon */
	virtual void OnWeaponActivated(AShooterWeapon* Weapon) override;

	/** Deactivates the passed weapon */
	virtual void OnWeaponDeactivated(AShooterWeapon* Weapon) override;

	/** Notifies the owner that the weapon cooldown has expired and it's ready to shoot again */
	virtual void OnSemiWeaponRefire() override;

	//~End IShooterWeaponHolder interface

protected:

	/** Returns true if the character already owns a weapon of the given class */
	AShooterWeapon* FindWeaponOfType(TSubclassOf<AShooterWeapon> WeaponClass) const;

	/** Called when this character's HP is depleted */
	void Die();

	/** Called to allow Blueprint code to react to this character's death */
	UFUNCTION(BlueprintImplementableEvent, Category="Shooter", meta = (DisplayName = "On Death"))
	void BP_OnDeath();

	/** Called from the respawn timer to destroy this character and force the PC to respawn */
	void OnRespawn();

	/** Reload the raid after the KIA summary. */
	void RestartRaidAfterDeath();

	// looting input
	void DoInteractPressed();
	void DoInteractReleased();
	void DoPickupToRig();
	void DoToggleBackpack();
	void DoToggleMap();
	void DoPing();
	bool IsLootUIOpen() const;

public:

	/** Returns true if the character is dead */
	bool IsDead() const;

	/** Sets the team ID for this character */
	void SetTeam(uint8 Team);
};
