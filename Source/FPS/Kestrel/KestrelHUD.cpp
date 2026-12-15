// Canvas HUD for looting and the raid summary.

#include "KestrelHUD.h"
#include "KestrelInventoryComponent.h"
#include "KestrelLootContainer.h"
#include "KestrelLootPickup.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "KestrelIcons.h"
#include "Engine/TextureRenderTarget2D.h"
#include "KestrelExtractionZone.h"
#include "EngineUtils.h"
#include "ShooterNPC.h"
#include "ShooterCharacter.h"
#include "ShooterWeapon.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	const int32 GCols = 5;

	FLinearColor Shown(EKestrelRarity R)
	{
		// black items are drawn with a pale outline colour so they stay readable
		return R == EKestrelRarity::Anomalous ? FLinearColor(0.92f, 0.92f, 0.95f) : KestrelLoot::RarityColor(R);
	}

	FBox2f Box(float X, float Y, float W, float H) { return FBox2f(FVector2f(X, Y), FVector2f(X + W, Y + H)); }

	FString TimeString(float Seconds)
	{
		const int32 S = FMath::Max(0, (int32)Seconds);
		return FString::Printf(TEXT("%02d:%02d"), S / 60, S % 60);
	}

	FString ShortGear(const FKestrelItem& G)
	{
		if (!G.IsValid()) { return TEXT("none"); }
		return FString::Printf(TEXT("Lv%d  %d/%d"), G.Tier, FMath::RoundToInt(G.Durability), FMath::RoundToInt(G.MaxDurability));
	}
}

UKestrelInventoryComponent* AKestrelHUD::GetInventory() const
{
	const APawn* Pawn = GetOwningPawn();
	return Pawn ? Pawn->FindComponentByClass<UKestrelInventoryComponent>() : nullptr;
}

// ---------------------------------------------------------------- primitives

void AKestrelHUD::Panel(float X, float Y, float W, float H, float Alpha)
{
	DrawRect(FLinearColor(0.02f, 0.03f, 0.04f, Alpha), X, Y, W, H);
}

void AKestrelHUD::Outline(const FBox2f& R, const FLinearColor& C, float T)
{
	const float W = R.Max.X - R.Min.X, H = R.Max.Y - R.Min.Y;
	DrawRect(C, R.Min.X, R.Min.Y, W, T);
	DrawRect(C, R.Min.X, R.Max.Y - T, W, T);
	DrawRect(C, R.Min.X, R.Min.Y, T, H);
	DrawRect(C, R.Max.X - T, R.Min.Y, T, H);
}

void AKestrelHUD::Text(const FString& S, float X, float Y, const FLinearColor& Color, UFont* Font, float Scale, bool bCenter)
{
	if (bCenter)
	{
		float TW = 0, TH = 0;
		GetTextSize(S, TW, TH, Font, Scale);
		X -= TW * 0.5f;
	}
	DrawText(S, Color, X, Y, Font, Scale, false);
}

FString AKestrelHUD::Fit(const FString& S, float MaxW, UFont* Font, float Scale)
{
	float TW = 0, TH = 0;
	GetTextSize(S, TW, TH, Font, Scale);
	if (TW <= MaxW) { return S; }
	FString Out = S;
	while (Out.Len() > 2)
	{
		Out.LeftChopInline(1);
		GetTextSize(Out + TEXT(".."), TW, TH, Font, Scale);
		if (TW <= MaxW) { break; }
	}
	return Out + TEXT("..");
}

// ---------------------------------------------------------------- main

void AKestrelHUD::DrawHUD()
{
	Super::DrawHUD();

	UKestrelInventoryComponent* Inv = GetInventory();
	if (!Inv || !Canvas) { return; }

	UI = FMath::Clamp(Canvas->ClipY / 1080.0f, 0.6f, 2.0f);
	Cell = 88.0f * UI;
	Hits.Reset();
	Zones.Reset();
	if (IconCache) { IconCache->NewFrame(); }

	MouseX = MouseY = -1.0f;
	if (APlayerController* PC = GetOwningPlayerController())
	{
		PC->GetMousePosition(MouseX, MouseY);
	}

	if (Inv->RaidResult != 0)
	{
		DrawRaidSummary(Inv);
		return;
	}

	if (Inv->IsMapOpen())
	{
		DrawFullMap(Inv);
	}
	else if (Inv->IsUIOpen())
	{
		DrawLootScreen(Inv);
		HandleClick(Inv);
	}
	else
	{
		DrawScope();
		DrawPrompt(Inv);
		DrawFooter(Inv);
		DrawWorldMarkers(Inv);
		DrawMinimap(Inv);
		DrawExtractList(Inv);
		DrawHitMarker(Inv);
	}

	DrawExtraction(Inv);
	DrawToasts(Inv);
}

// ---------------------------------------------------------------- world prompt

void AKestrelHUD::DrawPrompt(UKestrelInventoryComponent* Inv)
{
	AActor* Focus = Inv->GetFocusActor();
	if (!Focus) { return; }

	UFont* Font = GEngine->GetMediumFont();
	UFont* Small = GEngine->GetSmallFont();
	const float CX = Canvas->ClipX * 0.5f;
	const float Y = Canvas->ClipY * 0.5f + 58.0f * UI;

	FString Title, Line, Sub;
	FLinearColor TitleColor = FLinearColor::White;

	if (AKestrelLootPickup* P = Cast<AKestrelLootPickup>(Focus))
	{
		Title = P->Item.Name;
		TitleColor = Shown(P->Item.Rarity);
		Sub = FString::Printf(TEXT("%s %s  -  %s  -  %d slot%s"), *KestrelLoot::RarityName(P->Item.Rarity), *KestrelLoot::KindName(P->Item.Kind), *KestrelLoot::FormatValue(P->Item.Value), P->Item.Size, P->Item.Size > 1 ? TEXT("s") : TEXT(""));
		Line = P->Item.Size == 1 ? TEXT("[F] Backpack      [G] Chest rig") : TEXT("[F] Backpack");
	}
	else if (AKestrelLootContainer* C = Cast<AKestrelLootContainer>(Focus))
	{
		Title = C->GetLabel();
		if (C->IsEmpty())
		{
			Line = TEXT("Empty");
			TitleColor = FLinearColor(0.6f, 0.6f, 0.6f);
		}
		else if (C->bOpened || C->GetOpenTime() <= 0.0f)
		{
			Line = C->bOpened ? TEXT("[F] Open  (searched)") : TEXT("[F] Search");
		}
		else
		{
			Line = TEXT("[Hold F] Crack open");
		}
	}

	const float W = 460.0f * UI;
	const float H = (Sub.IsEmpty() ? 62.0f : 84.0f) * UI;
	Panel(CX - W * 0.5f, Y - 8.0f * UI, W, H, 0.55f);
	DrawRect(TitleColor, CX - W * 0.5f, Y - 8.0f * UI, 4.0f * UI, H);
	Text(Title, CX, Y, TitleColor, Font, UI, true);
	float LY = Y + 26.0f * UI;
	if (!Sub.IsEmpty())
	{
		Text(Sub, CX, LY, FLinearColor(0.72f, 0.75f, 0.78f), Small, UI * 1.05f, true);
		LY += 22.0f * UI;
	}
	Text(Line, CX, LY, FLinearColor(1.0f, 0.85f, 0.4f), Small, UI * 1.15f, true);

	// safe cracking progress
	if (AKestrelLootContainer* Opening = Inv->GetOpeningContainer())
	{
		const float Pct = FMath::Clamp(Opening->OpenProgress / FMath::Max(0.01f, Opening->GetOpenTime()), 0.0f, 1.0f);
		const float BW = 320.0f * UI, BH = 8.0f * UI;
		DrawRect(FLinearColor(0.1f, 0.1f, 0.1f, 0.85f), CX - BW * 0.5f, Y + H, BW, BH);
		DrawRect(FLinearColor(1.0f, 0.78f, 0.2f, 0.95f), CX - BW * 0.5f, Y + H, BW * Pct, BH);
	}
}

// ---------------------------------------------------------------- loot screen

int32 AKestrelHUD::LayoutGrid(const TArray<FKestrelItem>& InItems, int32 Columns, float X, float Y, TArray<FBox2f>& OutRects) const
{
	OutRects.Reset();
	int32 Col = 0, Row = 0;
	const float Gap = 4.0f * UI;
	for (const FKestrelItem& It : InItems)
	{
		const int32 W = FMath::Clamp(It.Size, 1, Columns);
		if (Col + W > Columns) { Col = 0; ++Row; }
		OutRects.Add(Box(X + Col * Cell, Y + Row * Cell, W * Cell - Gap, Cell - Gap));
		Col += W;
	}
	return InItems.Num() == 0 ? 0 : Row + 1;
}

void AKestrelHUD::DrawEmptyCells(float X, float Y, int32 Columns, int32 Rows)
{
	const float Gap = 4.0f * UI;
	for (int32 r = 0; r < Rows; ++r)
	{
		for (int32 c = 0; c < Columns; ++c)
		{
			DrawRect(FLinearColor(1, 1, 1, 0.05f), X + c * Cell, Y + r * Cell, Cell - Gap, Cell - Gap);
		}
	}
}

void AKestrelHUD::BeginPlay()
{
	Super::BeginPlay();
	IconCache = NewObject<UKestrelIconCache>(this);
}

void AKestrelHUD::DrawIcon(const FKestrelItem& It, const FBox2f& R, float Alpha)
{
	if (!IconCache) { return; }
	UTextureRenderTarget2D* Tex = IconCache->Get(GetWorld(), KestrelLoot::IconMesh(It));
	if (!Tex) { return; }
	const float W = R.Max.X - R.Min.X, H = R.Max.Y - R.Min.Y;
	const float S = FMath::Min(W, H) * 0.92f;
	// additive so the black background disappears into the cell colour
	DrawTexture(Tex, R.Min.X + (W - S) * 0.5f, R.Min.Y + (H - S) * 0.5f + 4.0f * UI, S, S, 0, 0, 1, 1, FLinearColor(Alpha, Alpha, Alpha, 1.0f), BLEND_Additive);
}

void AKestrelHUD::DrawItemBox(const FBox2f& R, const FKestrelItem& It, bool bHover)
{
	UFont* Small = GEngine->GetSmallFont();
	const float W = R.Max.X - R.Min.X, H = R.Max.Y - R.Min.Y;
	const FLinearColor RC = KestrelLoot::RarityColor(It.Rarity);

	// dark cell with a rarity tint that is stronger at the bottom
	DrawRect(FLinearColor(0.06f, 0.07f, 0.075f, 0.97f), R.Min.X, R.Min.Y, W, H);
	DrawRect(FLinearColor(RC.R, RC.G, RC.B, It.Rarity == EKestrelRarity::Anomalous ? 0.75f : 0.16f), R.Min.X, R.Min.Y, W, H);
	DrawRect(FLinearColor(RC.R, RC.G, RC.B, It.Rarity == EKestrelRarity::Anomalous ? 0.0f : 0.22f), R.Min.X, R.Min.Y + H * 0.55f, W, H * 0.45f);
	DrawIcon(It, R);
	DrawRect(Shown(It.Rarity), R.Min.X, R.Max.Y - 3.0f * UI, W, 3.0f * UI);

	const float Pad = 4.0f * UI;
	Text(Fit(It.Name, W - Pad * 2, Small, UI * 0.78f), R.Min.X + Pad, R.Min.Y + Pad * 0.5f, FLinearColor(1, 1, 1, 0.92f), Small, UI * 0.78f);

	FString Corner;
	if (It.MaxDurability > 0.0f) { Corner = FString::Printf(TEXT("%d/%d"), FMath::RoundToInt(It.Durability), FMath::RoundToInt(It.MaxDurability)); }
	else if (It.Kind == EKestrelItemKind::Ammo) { Corner = FString::Printf(TEXT("P%d"), It.Tier); }
	else if (W >= 60.0f * UI) { Corner = KestrelLoot::FormatValue(It.Value); }
	if (!Corner.IsEmpty())
	{
		float TW = 0, TH = 0;
		GetTextSize(Corner, TW, TH, Small, UI * 0.8f);
		Text(Corner, R.Max.X - TW - Pad, R.Max.Y - TH - 4.0f * UI, FLinearColor(1, 1, 1, 0.85f), Small, UI * 0.8f);
	}

	if (bHover) { Outline(R, FLinearColor(1, 1, 1, 0.9f), 2.0f * UI); }
}

int32 AKestrelHUD::PackGrid(const TArray<FKestrelItem>& InItems, int32 Columns, TArray<FIntRect>& OutCells)
{
	OutCells.Reset();
	TArray<TArray<bool>> Used;
	auto Free = [&](int32 X, int32 Y, int32 W, int32 H)
	{
		for (int32 y = Y; y < Y + H; ++y)
		{
			while (Used.Num() <= y) { TArray<bool> Row; Row.Init(false, Columns); Used.Add(Row); }
			for (int32 x = X; x < X + W; ++x) { if (Used[y][x]) { return false; } }
		}
		return true;
	};
	int32 Rows = 0;
	for (const FKestrelItem& It : InItems)
	{
		FIntPoint F = KestrelLoot::Footprint(It);
		F.X = FMath::Min(F.X, Columns);
		bool bPlaced = false;
		for (int32 y = 0; !bPlaced && y < 200; ++y)
		{
			for (int32 x = 0; x + F.X <= Columns; ++x)
			{
				if (Free(x, y, F.X, F.Y))
				{
					for (int32 yy = y; yy < y + F.Y; ++yy) { for (int32 xx = x; xx < x + F.X; ++xx) { Used[yy][xx] = true; } }
					OutCells.Add(FIntRect(x, y, x + F.X, y + F.Y));
					Rows = FMath::Max(Rows, y + F.Y);
					bPlaced = true;
					break;
				}
			}
		}
	}
	return Rows;
}

const FKestrelItem* AKestrelHUD::ItemAt(UKestrelInventoryComponent* Inv, EKestrelSection Sec, int32 Index) const
{
	if (Sec == EKestrelSection::Gear) { return Index == 0 ? &Inv->Helmet : (Index == 1 ? &Inv->Armor : &Inv->PrimaryWeapon); }
	if (TArray<FKestrelItem>* Arr = Inv->SectionItems(Sec)) { return Arr->IsValidIndex(Index) ? &(*Arr)[Index] : nullptr; }
	return nullptr;
}

void AKestrelHUD::DrawMagnifier(const FBox2f& R)
{
	const float T = GetWorld()->GetTimeSeconds();
	const FVector2f C((R.Min.X + R.Max.X) * 0.5f + FMath::Cos(T * 3.0f) * 6.0f * UI, (R.Min.Y + R.Max.Y) * 0.5f + FMath::Sin(T * 3.0f) * 6.0f * UI);
	const float Rad = 11.0f * UI;
	const FLinearColor Col(1, 1, 1, 0.95f);
	for (int32 i = 0; i < 20; ++i)
	{
		const float A0 = i / 20.0f * 2.0f * PI, A1 = (i + 1) / 20.0f * 2.0f * PI;
		DrawLine(C.X + FMath::Cos(A0) * Rad, C.Y + FMath::Sin(A0) * Rad, C.X + FMath::Cos(A1) * Rad, C.Y + FMath::Sin(A1) * Rad, Col, 2.5f * UI);
	}
	DrawLine(C.X + Rad * 0.7f, C.Y + Rad * 0.7f, C.X + Rad * 1.6f, C.Y + Rad * 1.6f, Col, 4.0f * UI);
}

void AKestrelHUD::DrawSection(UKestrelInventoryComponent* Inv, EKestrelSection Sec, const FString& Title, float X, float Y, int32 Cols, int32 Rows, float& OutBottom)
{
	UFont* Small = GEngine->GetSmallFont();
	const float G = 2.0f * UI;
	const float W = Cols * Cell;

	// title bar
	DrawRect(FLinearColor(1, 1, 1, 0.07f), X, Y, W, 26.0f * UI);
	Text(FString::Printf(TEXT("%s   %d/%d"), *Title, Inv->UsedCells(Sec), Inv->CapacityOf(Sec)), X + 8.0f * UI, Y + 4.0f * UI, FLinearColor(0.9f, 0.9f, 0.9f), Small, UI * 1.05f);
	const float GY = Y + 30.0f * UI;

	// empty cells
	for (int32 r = 0; r < Rows; ++r)
	{
		for (int32 c = 0; c < Cols; ++c)
		{
			DrawRect(FLinearColor(0.1f, 0.11f, 0.12f, 0.9f), X + c * Cell, GY + r * Cell, Cell - G, Cell - G);
		}
	}
	FDropZone Z; Z.Rect = Box(X, Y, W, 30.0f * UI + Rows * Cell); Z.Section = Sec; Zones.Add(Z);
	if (bDragging && Hovered(Z.Rect) && DragFrom != Sec) { Outline(Z.Rect, FLinearColor(1.0f, 0.75f, 0.25f, 0.9f), 2.0f * UI); }

	TArray<FKestrelItem>* Arr = Inv->SectionItems(Sec);
	if (!Arr) { OutBottom = GY + Rows * Cell; return; }
	TArray<FIntRect> CellsOut;
	PackGrid(*Arr, Cols, CellsOut);
	for (int32 i = 0; i < Arr->Num(); ++i)
	{
		const FIntRect& CR = CellsOut[i];
		const FBox2f R = Box(X + CR.Min.X * Cell, GY + CR.Min.Y * Cell, CR.Width() * Cell - G, CR.Height() * Cell - G);
		const bool bBeingDragged = bDragging && DragFrom == Sec && DragIndex == i;
		if (bBeingDragged) { DrawRect(FLinearColor(1, 1, 1, 0.05f), R.Min.X, R.Min.Y, R.Max.X - R.Min.X, R.Max.Y - R.Min.Y); continue; }
		DrawItemBox(R, (*Arr)[i], Hovered(R) && !bDragging);
		AddHit(R, EHit::Item, i, Sec);
	}
	OutBottom = GY + Rows * Cell;
}

void AKestrelHUD::DrawGearSlot(UKestrelInventoryComponent* Inv, int32 Slot, const FBox2f& R)
{
	const FKestrelItem* It = ItemAt(Inv, EKestrelSection::Gear, Slot);
	const TCHAR* Names[3] = { TEXT("HELMET"), TEXT("BODY ARMOUR"), TEXT("PRIMARY WEAPON") };
	const float W = R.Max.X - R.Min.X, H = R.Max.Y - R.Min.Y;
	FDropZone Z; Z.Rect = R; Z.Section = EKestrelSection::Gear; Zones.Add(Z);
	if (It && It->IsValid() && !(bDragging && DragFrom == EKestrelSection::Gear && DragIndex == Slot))
	{
		DrawItemBox(R, *It, Hovered(R) && !bDragging);
		AddHit(R, EHit::Item, Slot, EKestrelSection::Gear);
	}
	else
	{
		DrawRect(FLinearColor(0.1f, 0.11f, 0.12f, 0.9f), R.Min.X, R.Min.Y, W, H);
		Text(Names[Slot], (R.Min.X + R.Max.X) * 0.5f, R.Min.Y + H * 0.42f, FLinearColor(0.4f, 0.42f, 0.45f), GEngine->GetSmallFont(), UI, true);
	}
}

void AKestrelHUD::DrawPlayerSide(UKestrelInventoryComponent* Inv, float X, float Y)
{
	// gear column
	const float GW = 190.0f * UI;
	DrawGearSlot(Inv, 0, Box(X, Y + 30.0f * UI, GW, 150.0f * UI));
	DrawGearSlot(Inv, 1, Box(X, Y + 190.0f * UI, GW, 170.0f * UI));
	DrawGearSlot(Inv, 2, Box(X, Y + 370.0f * UI, GW, 120.0f * UI));
	Text(TEXT("EQUIPMENT"), X, Y, FLinearColor(0.7f, 0.72f, 0.75f), GEngine->GetSmallFont(), UI * 1.05f);

	// storage column
	const float SX = X + GW + 24.0f * UI;
	float Bottom = Y;
	DrawSection(Inv, EKestrelSection::Rig, TEXT("CHEST RIG"), SX, Y, 6, 2, Bottom);
	DrawSection(Inv, EKestrelSection::Pockets, TEXT("POCKETS"), SX, Bottom + 12.0f * UI, 5, 1, Bottom);
	DrawSection(Inv, EKestrelSection::Backpack, TEXT("BACKPACK"), SX, Bottom + 12.0f * UI, 5, FMath::CeilToInt(Inv->Capacity / 5.0f), Bottom);
	DrawSection(Inv, EKestrelSection::Secure, TEXT("SECURE CONTAINER  (kept on death)"), SX, Bottom + 12.0f * UI, 3, 2, Bottom);
}

void AKestrelHUD::DrawContainerGrid(AKestrelLootContainer* C, float X, float Y)
{
	UFont* Small = GEngine->GetSmallFont();
	const int32 Cols = 6;
	const float G = 2.0f * UI;
	const float W = Cols * Cell;
	const bool bDone = C->RevealedCount >= C->Items.Num();

	// header bar: red while searching
	DrawRect(bDone ? FLinearColor(0.16f, 0.18f, 0.2f, 0.97f) : FLinearColor(0.42f, 0.09f, 0.11f, 0.97f), X, Y, W, 34.0f * UI);
	Text(FString::Printf(TEXT("%s   %s"), bDone ? TEXT("SEARCH COMPLETE") : TEXT("SEARCHING FOR SUPPLIES"), *C->GetLabel().ToUpper()), X + 10.0f * UI, Y + 8.0f * UI, FLinearColor::White, Small, UI * 1.1f);

	TArray<FIntRect> CellsOut;
	const int32 Used = PackGrid(C->Items, Cols, CellsOut);
	const int32 Rows = FMath::Max(6, Used);
	const float GY = Y + 38.0f * UI;
	for (int32 r = 0; r < Rows; ++r)
	{
		for (int32 c = 0; c < Cols; ++c)
		{
			DrawRect(FLinearColor(0.09f, 0.1f, 0.11f, 0.95f), X + c * Cell, GY + r * Cell, Cell - G, Cell - G);
		}
	}
	FDropZone Z; Z.Rect = Box(X, Y, W, 38.0f * UI + Rows * Cell); Z.Section = EKestrelSection::Container; Zones.Add(Z);

	for (int32 i = 0; i < C->Items.Num(); ++i)
	{
		const FIntRect& CR = CellsOut[i];
		const FBox2f R = Box(X + CR.Min.X * Cell, GY + CR.Min.Y * Cell, CR.Width() * Cell - G, CR.Height() * Cell - G);
		if (i < C->RevealedCount)
		{
			if (bDragging && DragFrom == EKestrelSection::Container && DragIndex == i) { continue; }
			DrawItemBox(R, C->Items[i], Hovered(R) && !bDragging);
			AddHit(R, EHit::Item, i, EKestrelSection::Container);
		}
		else if (i == C->RevealedCount)
		{
			// the item being searched: its footprint darkens and a magnifier circles over it
			DrawRect(FLinearColor(0.16f, 0.17f, 0.18f, 0.95f), R.Min.X, R.Min.Y, R.Max.X - R.Min.X, R.Max.Y - R.Min.Y);
			DrawMagnifier(R);
			const float Pct = FMath::Clamp(C->RevealProgress / KestrelLoot::RevealTime(C->Items[i].Rarity), 0.0f, 1.0f);
			DrawRect(FLinearColor(1.0f, 0.8f, 0.3f, 0.9f), R.Min.X, R.Max.Y - 3.0f * UI, (R.Max.X - R.Min.X) * Pct, 3.0f * UI);
		}
		// items further down the queue stay hidden until searched
	}

	const float BY = GY + Rows * Cell + 10.0f * UI;
	const FBox2f Btn = Box(X, BY, 180.0f * UI, 40.0f * UI);
	DrawRect(Hovered(Btn) ? FLinearColor(1.0f, 0.8f, 0.3f) : FLinearColor(0.9f, 0.68f, 0.15f), Btn.Min.X, Btn.Min.Y, 180.0f * UI, 40.0f * UI);
	Text(TEXT("TAKE ALL  [F]"), (Btn.Min.X + Btn.Max.X) * 0.5f, Btn.Min.Y + 10.0f * UI, FLinearColor(0.05f, 0.05f, 0.05f), Small, UI * 1.1f, true);
	AddHit(Btn, EHit::TakeAll, 0);
}

void AKestrelHUD::DrawLootScreen(UKestrelInventoryComponent* Inv)
{
	UFont* Small = GEngine->GetSmallFont();
	DrawRect(FLinearColor(0.01f, 0.015f, 0.02f, 0.88f), 0, 0, Canvas->ClipX, Canvas->ClipY);

	Cell = 62.0f * UI;
	const float Top = 70.0f * UI;

	// header: weight
	const float Wt = Inv->TotalWeight();
	const FLinearColor WCol = Wt > Inv->MaxWeight ? FLinearColor(1.0f, 0.35f, 0.3f) : FLinearColor(0.9f, 0.9f, 0.9f);
	Text(TEXT("INVENTORY"), 40.0f * UI, 24.0f * UI, FLinearColor::White, GEngine->GetMediumFont(), UI);
	Text(FString::Printf(TEXT("%.1f / %.0f kg      %s carried"), Wt, Inv->MaxWeight, *KestrelLoot::FormatValue(Inv->TotalValue())), 220.0f * UI, 28.0f * UI, WCol, Small, UI * 1.1f);

	DrawPlayerSide(Inv, 40.0f * UI, Top);

	if (AKestrelLootContainer* C = Inv->GetOpenContainer())
	{
		DrawContainerGrid(C, Canvas->ClipX - 6 * Cell - 60.0f * UI, Top);
	}

	// close button
	const FBox2f Close = Box(Canvas->ClipX - 60.0f * UI, 18.0f * UI, 36.0f * UI, 36.0f * UI);
	DrawRect(Hovered(Close) ? FLinearColor(0.8f, 0.25f, 0.2f, 0.95f) : FLinearColor(0.2f, 0.2f, 0.22f, 0.9f), Close.Min.X, Close.Min.Y, 36.0f * UI, 36.0f * UI);
	Text(TEXT("X"), (Close.Min.X + Close.Max.X) * 0.5f, Close.Min.Y + 8.0f * UI, FLinearColor::White, Small, UI * 1.2f, true);
	AddHit(Close, EHit::Close, 0);

	Text(TEXT("Drag items between sections  -  drag outside to drop  -  right-click to quick move  -  [Tab] close"), 40.0f * UI, Canvas->ClipY - 34.0f * UI, FLinearColor(0.6f, 0.62f, 0.65f), Small, UI);

	// dragged item follows the cursor
	if (bDragging)
	{
		if (const FKestrelItem* It = ItemAt(Inv, DragFrom, DragIndex))
		{
			const FIntPoint F = KestrelLoot::Footprint(*It);
			const FBox2f R = Box(MouseX - F.X * Cell * 0.5f, MouseY - F.Y * Cell * 0.5f, F.X * Cell, F.Y * Cell);
			DrawItemBox(R, *It, true);
		}
	}
	else
	{
		// tooltip
		for (const FHitBox& H : Hits)
		{
			if (H.Type != EHit::Item || !Hovered(H.Rect)) { continue; }
			const FKestrelItem* It = ItemAt(Inv, H.Section, H.Index);
			if (!It || !It->IsValid()) { break; }
			const float TX = FMath::Min(MouseX + 18.0f * UI, Canvas->ClipX - 300.0f * UI), TY = MouseY + 18.0f * UI;
			Panel(TX, TY, 280.0f * UI, 92.0f * UI, 0.97f);
			DrawRect(Shown(It->Rarity), TX, TY, 4.0f * UI, 92.0f * UI);
			Text(It->Name, TX + 12.0f * UI, TY + 8.0f * UI, Shown(It->Rarity), Small, UI * 1.15f);
			Text(FString::Printf(TEXT("%s %s   %.1f kg"), *KestrelLoot::RarityName(It->Rarity), *KestrelLoot::KindName(It->Kind), KestrelLoot::Weight(*It)), TX + 12.0f * UI, TY + 34.0f * UI, FLinearColor(0.8f, 0.8f, 0.82f), Small, UI);
			Text(KestrelLoot::FormatValue(It->Value), TX + 12.0f * UI, TY + 58.0f * UI, FLinearColor(1.0f, 0.85f, 0.4f), Small, UI);
			break;
		}
	}
}

void AKestrelHUD::HandleClick(UKestrelInventoryComponent* Inv)
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC) { return; }
	const FVector2f M(MouseX, MouseY);

	auto ItemUnder = [&](EKestrelSection& OutSec, int32& OutIdx) -> bool
	{
		for (int32 i = Hits.Num() - 1; i >= 0; --i)
		{
			if (Hits[i].Type == EHit::Item && Hovered(Hits[i].Rect)) { OutSec = Hits[i].Section; OutIdx = Hits[i].Index; return true; }
		}
		return false;
	};

	if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
	{
		for (int32 i = Hits.Num() - 1; i >= 0; --i)
		{
			const FHitBox& H = Hits[i];
			if (!Hovered(H.Rect)) { continue; }
			if (H.Type == EHit::TakeAll) { Inv->TakeAllFromContainer(); return; }
			if (H.Type == EHit::Close) { Inv->CloseUI(); return; }
			if (H.Type == EHit::Item) { bPressed = true; bDragging = false; DragFrom = H.Section; DragIndex = H.Index; PressPos = M; return; }
		}
	}

	if (bPressed && !bDragging && PC->IsInputKeyDown(EKeys::LeftMouseButton) && FVector2f::Distance(M, PressPos) > 6.0f * UI)
	{
		bDragging = true;
	}

	if (bPressed && PC->WasInputKeyJustReleased(EKeys::LeftMouseButton))
	{
		if (bDragging)
		{
			EKestrelSection Target = EKestrelSection::None;
			for (const FDropZone& Z : Zones) { if (Hovered(Z.Rect)) { Target = Z.Section; } }
			if (Target != EKestrelSection::None) { Inv->MoveItem(DragFrom, DragIndex, Target); }
			else { Inv->DropItem(DragFrom, DragIndex); }
		}
		else if (DragFrom == EKestrelSection::Container)
		{
			// simple click on loot = take it
			Inv->TakeContainerItem(DragIndex, EKestrelStore::Auto);
		}
		bPressed = false;
		bDragging = false;
	}

	if (PC->WasInputKeyJustPressed(EKeys::RightMouseButton))
	{
		EKestrelSection Sec;
		int32 Idx;
		if (ItemUnder(Sec, Idx))
		{
			switch (Sec)
			{
			case EKestrelSection::Container: Inv->TakeContainerItem(Idx, EKestrelStore::Rig); break;
			case EKestrelSection::Backpack:  if (!Inv->MoveItem(Sec, Idx, EKestrelSection::Rig)) { Inv->MoveItem(Sec, Idx, EKestrelSection::Pockets); } break;
			case EKestrelSection::Gear:      Inv->MoveItem(Sec, Idx, EKestrelSection::Backpack); break;
			default:                         Inv->MoveItem(Sec, Idx, Inv->GetOpenContainer() ? EKestrelSection::Container : EKestrelSection::Backpack); break;
			}
		}
	}
}

// ---------------------------------------------------------------- HUD bits

void AKestrelHUD::DrawToasts(UKestrelInventoryComponent* Inv)
{
	UFont* Font = GEngine->GetMediumFont();
	const TArray<FKestrelToast>& T = Inv->GetToasts();
	for (int32 i = 0; i < T.Num(); ++i)
	{
		const float A = FMath::Clamp(T[i].TimeLeft / 0.6f, 0.0f, 1.0f);
		const float X = 50.0f * UI;
		const float Y = Canvas->ClipY * 0.38f + i * 34.0f * UI;
		Panel(X - 8.0f * UI, Y - 4.0f * UI, 460.0f * UI, 30.0f * UI, 0.5f * A);
		Text(T[i].Text, X, Y, FLinearColor(T[i].Color.R, T[i].Color.G, T[i].Color.B, A), Font, UI * 0.9f);
	}
}

void AKestrelHUD::DrawFooter(UKestrelInventoryComponent* Inv)
{
	UFont* Small = GEngine->GetSmallFont();
	const float X = 50.0f * UI;
	const float Y = Canvas->ClipY - 150.0f * UI;
	const float W = 470.0f * UI;

	Panel(X - 10.0f * UI, Y - 8.0f * UI, W, 84.0f * UI, 0.5f);

	const FLinearColor HelmC = Inv->Helmet.IsValid() ? Shown(Inv->Helmet.Rarity) : FLinearColor(0.5f, 0.5f, 0.5f);
	const FLinearColor ArmC = Inv->Armor.IsValid() ? Shown(Inv->Armor.Rarity) : FLinearColor(0.5f, 0.5f, 0.5f);
	Text(FString::Printf(TEXT("HELMET  %s"), *ShortGear(Inv->Helmet)), X, Y, HelmC, Small, UI * 1.1f);
	Text(FString::Printf(TEXT("ARMOUR  %s"), *ShortGear(Inv->Armor)), X + 230.0f * UI, Y, ArmC, Small, UI * 1.1f);
	Text(FString::Printf(TEXT("RIG %d/%d   POCKETS %d/%d   BACKPACK %d/%d   %.1f kg"), Inv->UsedRigSlots(), Inv->RigCapacity, Inv->UsedCells(EKestrelSection::Pockets), Inv->PocketCapacity, Inv->UsedSlots(), Inv->Capacity, Inv->TotalWeight()), X, Y + 24.0f * UI, FLinearColor(0.92f, 0.92f, 0.92f), Small, UI * 1.1f);
	if (const AShooterCharacter* SC = Cast<AShooterCharacter>(GetOwningPawn()))
	{
		if (const AShooterWeapon* Gun_ = SC->GetCurrentWeapon())
		{
			if (!Gun_->GunName.IsEmpty())
			{
				const FString Gun = FString::Printf(TEXT("%s   %s   %s"), *Gun_->GunName.ToUpper(), *Gun_->GunCaliber, Gun_->IsFullAuto() ? TEXT("AUTO") : TEXT("SEMI"));
				Text(Gun, Canvas->ClipX - 60.0f * UI, Canvas->ClipY - 70.0f * UI, FLinearColor(0.95f, 0.95f, 0.95f), GEngine->GetMediumFont(), UI, false);
			}
		}
	}
	Text(FString::Printf(TEXT("Kills %d    Raid %s    [Tab] Inventory   [M] Map   [Z] Mark"), Inv->Kills, *TimeString(GetWorld()->GetTimeSeconds() - Inv->RaidStartTime)), X, Y + 48.0f * UI, FLinearColor(0.7f, 0.72f, 0.75f), Small, UI * 1.05f);
}

void AKestrelHUD::DrawExtraction(UKestrelInventoryComponent* Inv)
{
	if (Inv->ExtractCountdown < 0.0f) { return; }

	UFont* Font = GEngine->GetLargeFont();
	const float CX = Canvas->ClipX * 0.5f;
	const float Y = 110.0f * UI;
	Panel(CX - 260.0f * UI, Y - 12.0f * UI, 520.0f * UI, 92.0f * UI, 0.6f);
	Text(FString::Printf(TEXT("EXTRACTING  -  %s"), *Inv->ExtractName), CX, Y, FLinearColor(0.35f, 1.0f, 0.5f), GEngine->GetMediumFont(), UI, true);
	Text(FString::Printf(TEXT("%.1f"), Inv->ExtractCountdown), CX, Y + 30.0f * UI, FLinearColor::White, Font, UI, true);
}

void AKestrelHUD::DrawRaidSummary(UKestrelInventoryComponent* Inv)
{
	UFont* Big = GEngine->GetLargeFont();
	UFont* Font = GEngine->GetMediumFont();
	UFont* Small = GEngine->GetSmallFont();

	DrawRect(FLinearColor(0.01f, 0.015f, 0.02f, 0.88f), 0, 0, Canvas->ClipX, Canvas->ClipY);

	const bool bOut = Inv->RaidResult == 1;
	const float CX = Canvas->ClipX * 0.5f;
	float Y = 90.0f * UI;
	const FLinearColor Accent = bOut ? FLinearColor(0.35f, 1.0f, 0.5f) : FLinearColor(1.0f, 0.3f, 0.25f);

	Text(bOut ? TEXT("EXTRACTED") : TEXT("KILLED IN ACTION"), CX, Y, Accent, Big, UI * 2.2f, true);
	Y += 90.0f * UI;
	Text(bOut ? FString::Printf(TEXT("via %s  -  everything you carried was added to your stash"), *Inv->ExtractName) : FString(TEXT("Everything you carried was lost")), CX, Y, FLinearColor(0.8f, 0.8f, 0.82f), Font, UI, true);
	Y += 60.0f * UI;

	// stats row
	const float SW = 210.0f * UI;
	const float SX = CX - SW * 2.0f;
	const FString Labels[4] = { TEXT("RAID TIME"), TEXT("KILLS"), TEXT("CONTAINERS"), bOut ? TEXT("VALUE EXTRACTED") : TEXT("VALUE LOST") };
	const FString Values[4] = { TimeString(Inv->RaidEndTime - Inv->RaidStartTime), FString::FromInt(Inv->Kills), FString::FromInt(Inv->ContainersSearched), KestrelLoot::FormatValue(Inv->FinalValue) };
	for (int32 i = 0; i < 4; ++i)
	{
		Panel(SX + i * SW + 6.0f * UI, Y, SW - 12.0f * UI, 86.0f * UI, 0.7f);
		Text(Labels[i], SX + i * SW + SW * 0.5f, Y + 12.0f * UI, FLinearColor(0.6f, 0.62f, 0.65f), Small, UI * 1.1f, true);
		Text(Values[i], SX + i * SW + SW * 0.5f, Y + 38.0f * UI, i == 3 ? Accent : FLinearColor::White, Font, UI * 1.2f, true);
	}
	Y += 116.0f * UI;

	// best items
	TArray<FKestrelItem> Sorted = Inv->FinalItems;
	Sorted.Sort([](const FKestrelItem& A, const FKestrelItem& B) { return A.Value > B.Value; });
	Text(FString::Printf(TEXT("%s  (%d items)"), bOut ? TEXT("BROUGHT HOME") : TEXT("LOST"), Sorted.Num()), CX, Y, FLinearColor::White, Font, UI, true);
	Y += 40.0f * UI;

	const int32 Show = FMath::Min(Sorted.Num(), 10);
	const float IW = 140.0f * UI;
	const float Row1 = CX - IW * FMath::Min(Show, 5) * 0.5f;
	for (int32 i = 0; i < Show; ++i)
	{
		const int32 Col = i % 5, Row = i / 5;
		const FBox2f R = Box(Row1 + Col * IW, Y + Row * (Cell + 10.0f * UI), IW - 8.0f * UI, Cell);
		DrawItemBox(R, Sorted[i], false);
	}
	Y += (Show > 5 ? 2 : 1) * (Cell + 10.0f * UI) + 30.0f * UI;

	Text(TEXT("Returning to base shortly..."), CX, Y, FLinearColor(0.6f, 0.62f, 0.65f), Small, UI * 1.2f, true);
}

// ---------------------------------------------------------------- map

void AKestrelHUD::LoadMapData()
{
	bMapLoaded = true;
	MapLines.Reset();

	auto AddLine = [this](float X0, float Y0, float X1, float Y1, int32 Level, uint8 Kind)
	{
		FMapLine L;
		L.A = FVector2f(X0, Y0);
		L.B = FVector2f(X1, Y1);
		L.Level = Level;
		L.Kind = Kind;
		MapLines.Add(L);
	};

	// shared structure on both floors: outer shell, ring corridor, atrium, spoke corridors
	for (int32 Lv = 1; Lv <= 2; ++Lv)
	{
		const float Rects[3][2] = { { 7000.0f, 5500.0f }, { 1845.0f, 1845.0f }, { 1400.0f, 1400.0f } };
		for (int32 r = 0; r < 3; ++r)
		{
			const float X = Rects[r][0], Y = Rects[r][1];
			const uint8 K = r == 2 ? 0 : 2;
			AddLine(-X, -Y, X, -Y, Lv, K); AddLine(X, -Y, X, Y, Lv, K);
			AddLine(X, Y, -X, Y, Lv, K); AddLine(-X, Y, -X, -Y, Lv, K);
		}
		for (float S : { -315.0f, 315.0f })
		{
			AddLine(S, -5500.0f, S, -1845.0f, Lv, 1); AddLine(S, 1845.0f, S, 5500.0f, Lv, 1);
			AddLine(-7000.0f, S, -1845.0f, S, Lv, 1); AddLine(1845.0f, S, 7000.0f, S, Lv, 1);
		}
	}

	// generated wings
	const FString Dir = FPaths::ProjectContentDir() / TEXT("Kestrel/Data");
	const TCHAR* Files[4] = { TEXT("layout_L1_0.json"), TEXT("layout_L1_1.json"), TEXT("layout_L2_0.json"), TEXT("layout_L2_1.json") };
	for (const TCHAR* F : Files)
	{
		FString Json;
		if (!FFileHelper::LoadFileToString(Json, *(Dir / F))) { continue; }

		TSharedPtr<FJsonObject> Root;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
		if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid()) { continue; }

		const int32 Lv = Root->GetStringField(TEXT("level")) == TEXT("L2") ? 2 : 1;

		for (const TSharedPtr<FJsonValue>& V : Root->GetArrayField(TEXT("rooms")))
		{
			const TSharedPtr<FJsonObject> R = V->AsObject();
			if (!R.IsValid()) { continue; }
			const float X0 = R->GetNumberField(TEXT("x0")), X1 = R->GetNumberField(TEXT("x1"));
			const float Y0 = R->GetNumberField(TEXT("y0")), Y1 = R->GetNumberField(TEXT("y1"));
			AddLine(X0, Y0, X1, Y0, Lv, 0); AddLine(X1, Y0, X1, Y1, Lv, 0);
			AddLine(X1, Y1, X0, Y1, Lv, 0); AddLine(X0, Y1, X0, Y0, Lv, 0);
		}

		// walls with door gaps
		for (const TSharedPtr<FJsonValue>& V : Root->GetArrayField(TEXT("walls")))
		{
			const TArray<TSharedPtr<FJsonValue>>& W = V->AsArray();
			if (W.Num() < 6 || W[5]->AsString() == TEXT("open")) { continue; }
			const bool bH = W[0]->AsString() == TEXT("h");
			const float C = W[1]->AsNumber();
			float A = W[2]->AsNumber(), B = W[3]->AsNumber();
			if (A > B) { Swap(A, B); }

			TArray<float> Doors;
			for (const TSharedPtr<FJsonValue>& D : W[4]->AsArray()) { Doors.Add(D->AsNumber()); }
			Doors.Sort();

			float Cur = A;
			for (float D : Doors)
			{
				if (D - 90.0f > Cur) { bH ? AddLine(Cur, C, D - 90.0f, C, Lv, 1) : AddLine(C, Cur, C, D - 90.0f, Lv, 1); }
				Cur = FMath::Max(Cur, D + 90.0f);
			}
			if (Cur < B) { bH ? AddLine(Cur, C, B, C, Lv, 1) : AddLine(C, Cur, C, B, Lv, 1); }
		}
	}
}

int32 AKestrelHUD::PlayerLevel() const
{
	const APawn* P = GetOwningPawn();
	return (P && P->GetActorLocation().Z < -1000.0f) ? 2 : 1;
}

bool AKestrelHUD::ClipLine(FVector2f& A, FVector2f& B, const FBox2f& Clip)
{
	float T0 = 0.0f, T1 = 1.0f;
	const FVector2f D = B - A;
	const float P[4] = { -D.X, D.X, -D.Y, D.Y };
	const float Q[4] = { A.X - Clip.Min.X, Clip.Max.X - A.X, A.Y - Clip.Min.Y, Clip.Max.Y - A.Y };
	for (int32 i = 0; i < 4; ++i)
	{
		if (FMath::IsNearlyZero(P[i]))
		{
			if (Q[i] < 0.0f) { return false; }
			continue;
		}
		const float T = Q[i] / P[i];
		if (P[i] < 0.0f) { if (T > T1) { return false; } T0 = FMath::Max(T0, T); }
		else { if (T < T0) { return false; } T1 = FMath::Min(T1, T); }
	}
	const FVector2f A0 = A;
	A = A0 + D * T0;
	B = A0 + D * T1;
	return true;
}

void AKestrelHUD::DrawMinimap(UKestrelInventoryComponent* Inv)
{
	if (!bMapLoaded) { LoadMapData(); }
	const APawn* Pawn = GetOwningPawn();
	if (!Pawn) { return; }

	const float Size = 250.0f * UI;
	const float X0 = Canvas->ClipX - Size - 30.0f * UI;
	const float Y0 = 30.0f * UI;
	const FVector2f Center(X0 + Size * 0.5f, Y0 + Size * 0.5f);
	const FBox2f Clip(FVector2f(X0, Y0), FVector2f(X0 + Size, Y0 + Size));
	const float Scale = Size / 4200.0f; // about 42 m across

	Panel(X0, Y0, Size, Size, 0.6f);

	const FVector Loc = Pawn->GetActorLocation();
	const float Yaw = FMath::DegreesToRadians(Pawn->GetControlRotation().Yaw);
	const FVector2f Fwd(FMath::Cos(Yaw), FMath::Sin(Yaw));
	const FVector2f Right(-FMath::Sin(Yaw), FMath::Cos(Yaw));
	const int32 Lv = PlayerLevel();

	auto ToScreen = [&](const FVector2f& W) -> FVector2f
	{
		const FVector2f D(W.X - Loc.X, W.Y - Loc.Y);
		return Center + FVector2f(FVector2f::DotProduct(D, Right), -FVector2f::DotProduct(D, Fwd)) * Scale;
	};

	for (const FMapLine& L : MapLines)
	{
		if (L.Level != Lv) { continue; }
		FVector2f A = ToScreen(L.A), B = ToScreen(L.B);
		if (!ClipLine(A, B, Clip)) { continue; }
		const FLinearColor C = L.Kind == 0 ? FLinearColor(0.45f, 0.5f, 0.52f, 0.55f) : (L.Kind == 1 ? FLinearColor(0.85f, 0.88f, 0.9f, 0.9f) : FLinearColor(0.95f, 0.8f, 0.4f, 0.9f));
		DrawLine(A.X, A.Y, B.X, B.Y, C, L.Kind == 0 ? 1.0f : 2.0f);
	}

	// extraction points (clamped to the edge when off the map, like a compass marker)
	for (TActorIterator<AKestrelExtractionZone> It(GetWorld()); It; ++It)
	{
		const FVector E = It->GetActorLocation();
		FVector2f P = ToScreen(FVector2f(E.X, E.Y));
		const FVector2f Off = P - Center;
		const float Lim = Size * 0.5f - 8.0f * UI;
		const float M = FMath::Max(FMath::Abs(Off.X), FMath::Abs(Off.Y));
		if (M > Lim) { P = Center + Off * (Lim / M); }
		DrawRect(FLinearColor(0.3f, 1.0f, 0.45f, 0.95f), P.X - 5.0f * UI, P.Y - 5.0f * UI, 10.0f * UI, 10.0f * UI);
	}

	// your waypoints (clamped to the edge like extractions)
	for (const FVector& Mk : Inv->Markers)
	{
		FVector2f P = ToScreen(FVector2f(Mk.X, Mk.Y));
		const FVector2f Off = P - Center;
		const float Lim = Size * 0.5f - 8.0f * UI;
		const float M = FMath::Max(FMath::Abs(Off.X), FMath::Abs(Off.Y));
		if (M > Lim) { P = Center + Off * (Lim / M); }
		Diamond(P.X, P.Y, 7.0f * UI, FLinearColor(1.0f, 0.82f, 0.2f));
	}

	// teammates (squad Alpha) as blue dots
	for (TActorIterator<AShooterNPC> It(GetWorld()); It; ++It)
	{
		if (!It->IsFriendlyToPlayer() || It->IsDead()) { continue; }
		const FVector T = It->GetActorLocation();
		FVector2f P = ToScreen(FVector2f(T.X, T.Y));
		if (!Clip.IsInside(P)) { continue; }
		DrawRect(FLinearColor(0.3f, 0.65f, 1.0f, 0.95f), P.X - 4.0f * UI, P.Y - 4.0f * UI, 8.0f * UI, 8.0f * UI);
	}

	// player arrow (always points up)
	const float AS = 9.0f * UI;
	const FVector2f Tip = Center + FVector2f(0.0f, -AS * 1.4f);
	const FVector2f L1 = Center + FVector2f(-AS, AS);
	const FVector2f R1 = Center + FVector2f(AS, AS);
	const FLinearColor PC(1.0f, 0.85f, 0.3f);
	DrawLine(Tip.X, Tip.Y, L1.X, L1.Y, PC, 2.5f);
	DrawLine(Tip.X, Tip.Y, R1.X, R1.Y, PC, 2.5f);
	DrawLine(L1.X, L1.Y, Center.X, Center.Y + AS * 0.3f, PC, 2.5f);
	DrawLine(R1.X, R1.Y, Center.X, Center.Y + AS * 0.3f, PC, 2.5f);

	// north marker (map north = -Y)
	const FVector2f NDir(FVector2f::DotProduct(FVector2f(0, -1), Right), -FVector2f::DotProduct(FVector2f(0, -1), Fwd));
	const FVector2f NPos = Center + NDir * (Size * 0.5f - 14.0f * UI);
	Text(TEXT("N"), NPos.X, NPos.Y - 9.0f * UI, FLinearColor(1.0f, 0.4f, 0.35f), GEngine->GetSmallFont(), UI * 1.2f, true);

	Text(FString::Printf(TEXT("LEVEL %d     [M] Map"), Lv), X0 + 8.0f * UI, Y0 + Size + 6.0f * UI, FLinearColor(0.8f, 0.82f, 0.85f), GEngine->GetSmallFont(), UI * 1.05f);
}

void AKestrelHUD::DrawFullMap(UKestrelInventoryComponent* Inv)
{
	if (!bMapLoaded) { LoadMapData(); }
	const APawn* Pawn = GetOwningPawn();
	if (!Pawn) { return; }

	DrawRect(FLinearColor(0.01f, 0.02f, 0.03f, 0.9f), 0, 0, Canvas->ClipX, Canvas->ClipY);

	const int32 Lv = PlayerLevel();
	const float Margin = 80.0f * UI;
	const float Scale = FMath::Min((Canvas->ClipX - Margin * 2) / 14400.0f, (Canvas->ClipY - Margin * 2) / 11400.0f);
	const FVector2f Center(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.5f + 20.0f * UI);
	auto ToScreen = [&](const FVector2f& W) { return Center + W * Scale; }; // north (-Y) is up

	for (const FMapLine& L : MapLines)
	{
		if (L.Level != Lv) { continue; }
		const FVector2f A = ToScreen(L.A), B = ToScreen(L.B);
		const FLinearColor C = L.Kind == 0 ? FLinearColor(0.4f, 0.45f, 0.48f, 0.6f) : (L.Kind == 1 ? FLinearColor(0.85f, 0.88f, 0.9f, 0.95f) : FLinearColor(0.95f, 0.8f, 0.4f, 0.95f));
		DrawLine(A.X, A.Y, B.X, B.Y, C, L.Kind == 0 ? 1.0f : 2.0f);
	}

	UFont* Small = GEngine->GetSmallFont();
	for (TActorIterator<AKestrelExtractionZone> It(GetWorld()); It; ++It)
	{
		const FVector E = It->GetActorLocation();
		const FVector2f P = ToScreen(FVector2f(E.X, E.Y));
		DrawRect(FLinearColor(0.3f, 1.0f, 0.45f, 0.95f), P.X - 7.0f * UI, P.Y - 7.0f * UI, 14.0f * UI, 14.0f * UI);
		Text(It->ExitName, P.X, P.Y + 10.0f * UI, FLinearColor(0.3f, 1.0f, 0.45f), Small, UI * 1.1f, true);
	}

	// player
	const FVector Loc = Pawn->GetActorLocation();
	const FVector2f P = ToScreen(FVector2f(Loc.X, Loc.Y));
	const float Yaw = FMath::DegreesToRadians(Pawn->GetControlRotation().Yaw);
	const FVector2f F(FMath::Cos(Yaw), FMath::Sin(Yaw));
	const FVector2f R(-F.Y, F.X);
	const float AS = 11.0f * UI;
	const FVector2f Tip = P + F * AS * 1.5f, L1 = P - F * AS + R * AS * 0.8f, R1 = P - F * AS - R * AS * 0.8f;
	const FLinearColor PC(1.0f, 0.85f, 0.3f);
	DrawLine(Tip.X, Tip.Y, L1.X, L1.Y, PC, 3.0f);
	DrawLine(Tip.X, Tip.Y, R1.X, R1.Y, PC, 3.0f);
	DrawLine(L1.X, L1.Y, R1.X, R1.Y, PC, 3.0f);

	// waypoints
	for (int32 i = 0; i < Inv->Markers.Num(); ++i)
	{
		const FVector2f MP = ToScreen(FVector2f(Inv->Markers[i].X, Inv->Markers[i].Y));
		Diamond(MP.X, MP.Y, 10.0f * UI, FLinearColor(1.0f, 0.82f, 0.2f));
		Text(FString::FromInt(i + 1), MP.X, MP.Y - 30.0f * UI, FLinearColor(1.0f, 0.82f, 0.2f), Small, UI * 1.1f, true);
	}

	// click to mark, right-click to remove
	if (APlayerController* MapPC = GetOwningPlayerController())
	{
		float MX = 0, MY = 0;
		MapPC->GetMousePosition(MX, MY);
		const FVector2f WP = (FVector2f(MX, MY) - Center) / Scale;
		if (MapPC->WasInputKeyJustPressed(EKeys::LeftMouseButton)) { Inv->AddMarker(FVector(WP.X, WP.Y, Loc.Z)); }
		if (MapPC->WasInputKeyJustPressed(EKeys::RightMouseButton)) { Inv->RemoveMarkerNear(FVector(WP.X, WP.Y, Loc.Z), 800.0f); }
	}

	Text(FString::Printf(TEXT("KESTREL RESEARCH CENTRE  -  LEVEL %d"), Lv), Canvas->ClipX * 0.5f, 26.0f * UI, FLinearColor::White, GEngine->GetMediumFont(), UI * 1.2f, true);
	Text(TEXT("Click: place marker   Right-click: remove   Green = extraction   Yellow arrow = you   [M] Close"), Canvas->ClipX * 0.5f, Canvas->ClipY - 46.0f * UI, FLinearColor(0.7f, 0.72f, 0.75f), Small, UI * 1.1f, true);
}

void AKestrelHUD::DrawHitMarker(UKestrelInventoryComponent* Inv)
{
	const float Age = GetWorld()->GetTimeSeconds() - Inv->LastHitTime;
	if (Age > 0.22f) { return; }

	const float A = 1.0f - Age / 0.22f;
	const FLinearColor C = Inv->bLastHitKill ? FLinearColor(1.0f, 0.2f, 0.15f, A) : (Inv->bLastHitHead ? FLinearColor(1.0f, 0.85f, 0.3f, A) : FLinearColor(1, 1, 1, A));
	const float CX = Canvas->ClipX * 0.5f, CY = Canvas->ClipY * 0.5f;
	const float In = 7.0f * UI, Out = (Inv->bLastHitKill ? 18.0f : 14.0f) * UI, T = 2.0f * UI;
	DrawLine(CX - In, CY - In, CX - Out, CY - Out, C, T);
	DrawLine(CX + In, CY - In, CX + Out, CY - Out, C, T);
	DrawLine(CX - In, CY + In, CX - Out, CY + Out, C, T);
	DrawLine(CX + In, CY + In, CX + Out, CY + Out, C, T);
}

void AKestrelHUD::DrawScope()
{
	const AShooterCharacter* SC = Cast<AShooterCharacter>(GetOwningPawn());
	const AShooterWeapon* W = SC ? SC->GetCurrentWeapon() : nullptr;
	if (!W || !W->bHasScope || SC->GetAimAlpha() < 0.85f) { return; }

	// black mask with a round lens, scanline by scanline
	const float CX = Canvas->ClipX * 0.5f, CY = Canvas->ClipY * 0.5f;
	const float R = Canvas->ClipY * 0.44f;
	const FLinearColor Black(0, 0, 0, 1);
	DrawRect(Black, 0, 0, CX - R, Canvas->ClipY);
	DrawRect(Black, CX + R, 0, Canvas->ClipX - (CX + R), Canvas->ClipY);
	DrawRect(Black, CX - R, 0, R * 2.0f, CY - R);
	DrawRect(Black, CX - R, CY + R, R * 2.0f, Canvas->ClipY - (CY + R));
	const float Step = 2.0f;
	for (float Y = CY - R; Y < CY + R; Y += Step)
	{
		const float Dy = (Y + Step * 0.5f) - CY;
		const float Half = FMath::Sqrt(FMath::Max(0.0f, R * R - Dy * Dy));
		DrawRect(Black, CX - R, Y, R - Half, Step);
		DrawRect(Black, CX + Half, Y, R - Half, Step);
	}

	// reticle: thin cross with thick outer posts and mil-dots
	const FLinearColor Ink(0.02f, 0.02f, 0.02f, 0.95f);
	DrawLine(CX - R, CY, CX + R, CY, Ink, 1.0f);
	DrawLine(CX, CY - R, CX, CY + R, Ink, 1.0f);
	DrawRect(Ink, CX - R, CY - 2.0f, R * 0.55f, 4.0f);
	DrawRect(Ink, CX + R * 0.45f, CY - 2.0f, R * 0.55f, 4.0f);
	DrawRect(Ink, CX - 2.0f, CY + R * 0.45f, 4.0f, R * 0.55f);
	const float Mil = R * 0.07f;
	for (int32 i = 1; i <= 5; ++i)
	{
		DrawRect(Ink, CX + i * Mil - 2.0f, CY - 2.0f, 4.0f, 4.0f);
		DrawRect(Ink, CX - i * Mil - 2.0f, CY - 2.0f, 4.0f, 4.0f);
		DrawRect(Ink, CX - 2.0f, CY + i * Mil - 2.0f, 4.0f, 4.0f);
		DrawRect(Ink, CX - 2.0f, CY - i * Mil - 2.0f, 4.0f, 4.0f);
	}
	DrawRect(FLinearColor(1.0f, 0.15f, 0.1f, 0.9f), CX - 1.5f, CY - 1.5f, 3.0f, 3.0f);
}

void AKestrelHUD::Diamond(float X, float Y, float R, const FLinearColor& C)
{
	const FLinearColor Edge(0, 0, 0, 0.8f);
	DrawLine(X, Y - R - 1, X + R + 1, Y, Edge, 4.0f);
	DrawLine(X + R + 1, Y, X, Y + R + 1, Edge, 4.0f);
	DrawLine(X, Y + R + 1, X - R - 1, Y, Edge, 4.0f);
	DrawLine(X - R - 1, Y, X, Y - R - 1, Edge, 4.0f);
	for (float k = 0.0f; k <= R; k += 1.0f)
	{
		DrawLine(X - (R - k), Y - k, X + (R - k), Y - k, C, 1.0f);
		DrawLine(X - (R - k), Y + k, X + (R - k), Y + k, C, 1.0f);
	}
}

void AKestrelHUD::DrawWorldMarkers(UKestrelInventoryComponent* Inv)
{
	APlayerController* PC = GetOwningPlayerController();
	const APawn* Pawn = GetOwningPawn();
	if (!PC || !Pawn) { return; }
	UFont* Small = GEngine->GetSmallFont();
	const FVector Me = Pawn->GetActorLocation();

	auto Mark = [&](const FVector& W, const FString& Label, const FLinearColor& C, bool bAlways)
	{
		FVector2D S;
		if (!PC->ProjectWorldLocationToScreen(W + FVector(0, 0, 60), S, true)) { return; }
		if (S.X < 0 || S.Y < 0 || S.X > Canvas->ClipX || S.Y > Canvas->ClipY) { return; }
		const float Dist = FVector::Dist(Me, W) / 100.0f;
		if (!bAlways && Dist > 120.0f) { return; }
		Diamond(S.X, S.Y, 7.0f * UI, C);
		Text(FString::Printf(TEXT("%s %dm"), *Label, (int32)Dist), S.X, S.Y + 12.0f * UI, FLinearColor(C.R, C.G, C.B, 0.95f), Small, UI, true);
	};

	for (int32 i = 0; i < Inv->Markers.Num(); ++i)
	{
		Mark(Inv->Markers[i], FString::Printf(TEXT("MARK %d"), i + 1), FLinearColor(1.0f, 0.82f, 0.2f), true);
	}
	for (TActorIterator<AKestrelExtractionZone> It(GetWorld()); It; ++It)
	{
		Mark(It->GetActorLocation(), It->ExitName, FLinearColor(0.35f, 1.0f, 0.5f), false);
	}
}

void AKestrelHUD::DrawExtractList(UKestrelInventoryComponent* Inv)
{
	const APawn* Pawn = GetOwningPawn();
	if (!Pawn) { return; }
	UFont* Small = GEngine->GetSmallFont();
	const FVector Me = Pawn->GetActorLocation();

	struct FRow { FString Name; float Dist; };
	TArray<FRow> Rows;
	for (TActorIterator<AKestrelExtractionZone> It(GetWorld()); It; ++It)
	{
		Rows.Add({ It->ExitName, FVector::Dist(Me, It->GetActorLocation()) / 100.0f });
	}
	Rows.Sort([](const FRow& A, const FRow& B) { return A.Dist < B.Dist; });

	const float W = 250.0f * UI;
	const float X = Canvas->ClipX - W - 30.0f * UI;
	float Y = 30.0f * UI + 250.0f * UI + 34.0f * UI;
	Panel(X, Y, W, (30.0f + Rows.Num() * 22.0f) * UI, 0.55f);
	Text(TEXT("EXTRACTIONS"), X + 10.0f * UI, Y + 6.0f * UI, FLinearColor(0.35f, 1.0f, 0.5f), Small, UI * 1.05f);
	Y += 28.0f * UI;
	for (const FRow& R : Rows)
	{
		Text(R.Name, X + 10.0f * UI, Y, FLinearColor(0.85f, 0.88f, 0.9f), Small, UI);
		Text(FString::Printf(TEXT("%dm"), (int32)R.Dist), X + W - 60.0f * UI, Y, FLinearColor(0.85f, 0.88f, 0.9f), Small, UI);
		Y += 22.0f * UI;
	}
}
