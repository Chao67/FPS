// Canvas HUD for looting: prompts, loot screen (grid boxes, searching), chest rig, backpack,
// extraction countdown and the end-of-raid summary.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "KestrelLoot.h"
#include "KestrelInventoryComponent.h"
#include "KestrelHUD.generated.h"

class UKestrelInventoryComponent;
class AKestrelLootContainer;
class UFont;
class UKestrelIconCache;

UCLASS()
class FPS_API AKestrelHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	virtual void BeginPlay() override;

private:
	enum class EHit : uint8 { None, Item, TakeAll, Close };

	struct FHitBox
	{
		FBox2f Rect;
		EHit Type = EHit::None;
		EKestrelSection Section = EKestrelSection::None;
		int32 Index = -1;
	};

	struct FDropZone
	{
		FBox2f Rect;
		EKestrelSection Section = EKestrelSection::None;
	};

	UPROPERTY()
	TObjectPtr<UKestrelIconCache> IconCache;

	TArray<FDropZone> Zones;

	// drag and drop
	bool bPressed = false;
	bool bDragging = false;
	EKestrelSection DragFrom = EKestrelSection::None;
	int32 DragIndex = -1;
	FVector2f PressPos = FVector2f::ZeroVector;

	/** Pack items into a grid by footprint. Returns the cell rect (x,y,w,h in cells) for each item and the rows used. */
	static int32 PackGrid(const TArray<FKestrelItem>& InItems, int32 Columns, TArray<FIntRect>& OutCells);
	void DrawSection(UKestrelInventoryComponent* Inv, EKestrelSection Sec, const FString& Title, float X, float Y, int32 Cols, int32 Rows, float& OutBottom);
	void DrawGearSlot(UKestrelInventoryComponent* Inv, int32 Slot, const FBox2f& R);
	void DrawIcon(const FKestrelItem& It, const FBox2f& R, float Alpha = 1.0f);
	void DrawMagnifier(const FBox2f& R);
	const FKestrelItem* ItemAt(UKestrelInventoryComponent* Inv, EKestrelSection Sec, int32 Index) const;

	UKestrelInventoryComponent* GetInventory() const;

	// --- map ---
	struct FMapLine { FVector2f A; FVector2f B; int32 Level = 0; uint8 Kind = 0; }; // Kind 0 room edge, 1 wall, 2 structure
	TArray<FMapLine> MapLines;
	bool bMapLoaded = false;
	void LoadMapData();
	void DrawMinimap(UKestrelInventoryComponent* Inv);
	void DrawFullMap(UKestrelInventoryComponent* Inv);
	int32 PlayerLevel() const;
	/** Clip a segment to a box (Liang-Barsky). Returns false if fully outside. */
	static bool ClipLine(FVector2f& A, FVector2f& B, const FBox2f& Clip);

	void DrawPrompt(UKestrelInventoryComponent* Inv);
	void DrawLootScreen(UKestrelInventoryComponent* Inv);
	void DrawContainerGrid(AKestrelLootContainer* C, float X, float Y);
	void DrawPlayerSide(UKestrelInventoryComponent* Inv, float X, float Y);
	void DrawToasts(UKestrelInventoryComponent* Inv);
	void DrawFooter(UKestrelInventoryComponent* Inv);
	void DrawExtraction(UKestrelInventoryComponent* Inv);
	void DrawRaidSummary(UKestrelInventoryComponent* Inv);
	void HandleClick(UKestrelInventoryComponent* Inv);
	void DrawHitMarker(UKestrelInventoryComponent* Inv);
	void DrawScope();
	void DrawWorldMarkers(UKestrelInventoryComponent* Inv);
	void DrawExtractList(UKestrelInventoryComponent* Inv);
	void Diamond(float X, float Y, float R, const FLinearColor& C);

	/** Lay items into a grid (Size cells wide each). Returns rects in item order and the number of rows used. */
	int32 LayoutGrid(const TArray<FKestrelItem>& InItems, int32 Columns, float X, float Y, TArray<FBox2f>& OutRects) const;

	void DrawItemBox(const FBox2f& R, const FKestrelItem& Item, bool bHover);
	void DrawEmptyCells(float X, float Y, int32 Columns, int32 Rows);
	void Outline(const FBox2f& R, const FLinearColor& Color, float T);
	void Panel(float X, float Y, float W, float H, float Alpha = 0.72f);
	void Text(const FString& S, float X, float Y, const FLinearColor& Color, UFont* Font, float Scale = 1.0f, bool bCenter = false);
	FString Fit(const FString& S, float MaxW, UFont* Font, float Scale);
	bool Hovered(const FBox2f& R) const { return R.IsInside(FVector2f(MouseX, MouseY)); }
	void AddHit(const FBox2f& R, EHit Type, int32 Index, EKestrelSection Sec = EKestrelSection::None) { FHitBox H; H.Rect = R; H.Type = Type; H.Index = Index; H.Section = Sec; Hits.Add(H); }

	float UI = 1.0f;
	float Cell = 88.0f;
	float MouseX = -1.0f;
	float MouseY = -1.0f;
	TArray<FHitBox> Hits;
};
