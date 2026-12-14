// Gun definitions: stats for every weapon the player can buy, loot and deploy with.

#pragma once

#include "CoreMinimal.h"

struct FKestrelGunDef
{
	/** Must match the weapon item name in the loot catalogue. */
	FString Name;

	/** Blueprint used for the mesh / animations. */
	FString BaseClass;

	FString Caliber;
	FString Category;	// "Assault Rifle", "SMG", "Battle Rifle", "Marksman", "Sniper", "Pistol"

	int32 Magazine = 30;
	float RPM = 600.0f;
	bool bFullAuto = true;
	float Damage = 30.0f;

	/** Degrees of upward kick per shot and max sideways kick per shot. */
	float RecoilVertical = 0.6f;
	float RecoilHorizontal = 0.3f;

	/** Hip-fire cone (degrees) and the fraction kept when aiming. */
	float HipSpread = 3.5f;
	float AdsSpreadScale = 0.1f;

	/** Camera FOV when aiming; low values = magnified optic. */
	float AdsFOV = 55.0f;
	bool bScope = false;

	/** Bullet speed in cm/s (real-world muzzle velocity). */
	float MuzzleVelocity = 80000.0f;

	float ReloadTime = 2.4f;
	int32 Price = 0;
};

namespace KestrelGuns
{
	FPS_API const TArray<FKestrelGunDef>& All();
	FPS_API const FKestrelGunDef* Find(const FString& Name);
	FPS_API const FKestrelGunDef& Starter();
}
