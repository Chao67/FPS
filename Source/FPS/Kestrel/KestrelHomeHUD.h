// Home screen: operation (map, squad, deploy with matchmaking), loadout, stash, market, gunsmith and profile.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "KestrelLoot.h"
#include "KestrelHomeHUD.generated.h"

class UKestrelSaveGame;
class UFont;
struct FKestrelGunDef;

UCLASS()
class FPS_API AKestrelHomeHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	virtual void BeginPlay() override;

private:
	enum class EAct : uint8 { None, Tab, PickPrimary, PickHelmet, PickArmor, Deploy, CancelQueue, ToggleLoadout, ToggleDifficulty, ToggleSquadFill, ToggleMeds, StashItem, SellCommon, Buy, PickGunsmith };

	struct FButton
	{
		FBox2f Rect;
		EAct Act = EAct::None;
		int32 Index = -1;
	};

	UPROPERTY()
	TObjectPtr<UKestrelSaveGame> Save;

	UPROPERTY()
	TObjectPtr<class UKestrelIconCache> IconCache;

	int32 TabIndex = 0;		// 0 operation, 1 stash, 2 market, 3 gunsmith, 4 profile
	int32 SelPrimary = -1;	// stash index, -1 = free M1911
	int32 SelHelmet = -1;
	int32 SelArmor = -1;
	int32 SelStash = -1;
	int32 SelGunsmith = 0;
	bool bBringMeds = true;
	bool bLoadoutOpen = false;
	bool bQueueing = false;
	float QueueTime = 0.0f;
	FString Message;
	float MessageTime = 0.0f;

	float UI = 1.0f;
	float MouseX = -1.0f, MouseY = -1.0f;
	TArray<FButton> Buttons;

	struct FShopEntry { FKestrelItem Item; int32 Price = 0; };
	TArray<FShopEntry> Shop;

	struct FMapLine { FVector2f A; FVector2f B; };
	TArray<FMapLine> MapPreview;

	void BuildShop();
	void LoadMapPreview();
	void DrawTopBar();
	void DrawQueuePill();
	void DrawOperation();
	void DrawLoadoutPanel(float X, float Y, float W, float H);
	void DrawStash();
	void DrawShop();
	void DrawGunsmith();
	void DrawProfile();
	void HandleClick();
	void DoDeploy();
	void SetMessage(const FString& M) { Message = M; MessageTime = 3.0f; }

	bool Button(const FBox2f& R, const FString& Label, EAct Act, int32 Index, bool bSelected = false, const FLinearColor* Accent = nullptr);
	void AddHit(const FBox2f& R, EAct Act, int32 Index = 0) { FButton B; B.Rect = R; B.Act = Act; B.Index = Index; Buttons.Add(B); }
	void Bar(float X, float Y, float W, const FString& Label, float Pct, const FString& ValueText);
	void ItemBox(const FBox2f& R, const FKestrelItem& It, bool bSelected);
	void Panel(float X, float Y, float W, float H, float A = 0.78f);
	void Text(const FString& S, float X, float Y, const FLinearColor& C, UFont* Font, float Scale = 1.0f, bool bCenter = false);
	FString Fit(const FString& S, float MaxW, UFont* Font, float Scale);
	bool Hover(const FBox2f& R) const { return R.IsInside(FVector2f(MouseX, MouseY)); }

	const FKestrelGunDef* SelectedGun() const;
};
