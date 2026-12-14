// Gun definitions.

#include "KestrelGuns.h"

namespace
{
	const TCHAR* AR = TEXT("/Game/Variant_Shooter/Blueprints/Pickups/Weapons/BP_ShooterWeapon_AR.BP_ShooterWeapon_AR_C");
	const TCHAR* RIFLE = TEXT("/Game/Variant_Shooter/Blueprints/Pickups/Weapons/BP_ShooterWeapon_Rifle.BP_ShooterWeapon_Rifle_C");
	const TCHAR* PISTOL = TEXT("/Game/Variant_Shooter/Blueprints/Pickups/Weapons/BP_ShooterWeapon_Pistol.BP_ShooterWeapon_Pistol_C");

	FKestrelGunDef Make(const TCHAR* Name, const TCHAR* Base, const TCHAR* Cat, const TCHAR* Cal, int32 Mag, float RPM, bool bAuto, float Dmg,
		float RV, float RH, float Hip, float AdsScale, float FOV, bool bScope, float Vel, float Reload, int32 Price)
	{
		FKestrelGunDef D;
		D.Name = Name; D.BaseClass = Base; D.Category = Cat; D.Caliber = Cal;
		D.Magazine = Mag; D.RPM = RPM; D.bFullAuto = bAuto; D.Damage = Dmg;
		D.RecoilVertical = RV; D.RecoilHorizontal = RH; D.HipSpread = Hip; D.AdsSpreadScale = AdsScale;
		D.AdsFOV = FOV; D.bScope = bScope; D.MuzzleVelocity = Vel; D.ReloadTime = Reload; D.Price = Price;
		return D;
	}
}

const TArray<FKestrelGunDef>& KestrelGuns::All()
{
	static TArray<FKestrelGunDef> Guns;
	if (Guns.Num() == 0)
	{
		//                 name                     base    category          calibre         mag  rpm    auto   dmg   rV    rH    hip  ads   fov  scope  vel     reload price
		Guns.Add(Make(TEXT("M1911 Pistol"),         PISTOL, TEXT("Pistol"),        TEXT(".45 ACP"),   8, 420, false, 36, 1.10f, 0.45f, 2.6f, 0.15f, 70, false, 25000, 1.9f,     0));
		Guns.Add(Make(TEXT("G18 Pistol"),           PISTOL, TEXT("Pistol"),        TEXT("9x19"),     17, 1100, true, 20, 0.50f, 0.45f, 3.0f, 0.18f, 70, false, 37000, 1.9f,  1500));
		Guns.Add(Make(TEXT("Desert Eagle"),         PISTOL, TEXT("Pistol"),        TEXT(".50 AE"),    7, 220, false, 64, 2.60f, 0.70f, 3.2f, 0.15f, 68, false, 47000, 2.1f,  3800));
		Guns.Add(Make(TEXT("MP5 SMG"),              AR,     TEXT("SMG"),           TEXT("9x19"),     30, 850,  true, 24, 0.38f, 0.26f, 2.8f, 0.12f, 60, false, 40000, 2.3f,  4200));
		Guns.Add(Make(TEXT("AKM Rifle"),            AR,     TEXT("Assault Rifle"), TEXT("7.62x39"),  30, 600,  true, 42, 0.95f, 0.50f, 3.8f, 0.10f, 56, false, 71500, 2.6f,  5200));
		Guns.Add(Make(TEXT("M4A1 Rifle"),           AR,     TEXT("Assault Rifle"), TEXT("5.56x45"),  30, 800,  true, 34, 0.62f, 0.32f, 3.4f, 0.08f, 56, false, 88000, 2.4f,  8800));
		Guns.Add(Make(TEXT("SCAR-H Rifle"),         RIFLE,  TEXT("Battle Rifle"),  TEXT("7.62x51"),  20, 600,  true, 50, 1.15f, 0.55f, 4.0f, 0.08f, 52, false, 80000, 2.7f, 12000));
		Guns.Add(Make(TEXT("SR-25 Marksman Rifle"), RIFLE,  TEXT("Marksman"),      TEXT("7.62x51"),  20, 280, false, 70, 1.80f, 0.40f, 5.0f, 0.04f, 34, false, 85000, 2.8f, 19000));
		Guns.Add(Make(TEXT("AWM Sniper Rifle"),     RIFLE,  TEXT("Sniper"),        TEXT(".338 Lapua"),5,  45, false,155, 4.00f, 0.60f, 8.0f, 0.00f, 11,  true, 90000, 3.6f, 52000));
		Guns.Add(Make(TEXT("Prototype Rifle"),      RIFLE,  TEXT("Battle Rifle"),  TEXT("Kestrelite"),30, 750,  true, 58, 0.70f, 0.30f, 3.0f, 0.06f, 48, false,120000, 2.4f, 70000));
	}
	return Guns;
}

const FKestrelGunDef* KestrelGuns::Find(const FString& Name)
{
	for (const FKestrelGunDef& G : All())
	{
		if (G.Name == Name) { return &G; }
	}
	return nullptr;
}

const FKestrelGunDef& KestrelGuns::Starter()
{
	return All()[0];
}
