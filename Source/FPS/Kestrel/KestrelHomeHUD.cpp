// Home screen HUD.

#include "KestrelHomeHUD.h"
#include "KestrelSaveGame.h"
#include "KestrelGuns.h"
#include "KestrelIcons.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "InputCoreTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	FBox2f Box(float X, float Y, float W, float H) { return FBox2f(FVector2f(X, Y), FVector2f(X + W, Y + H)); }
	const FLinearColor Gold(1.0f, 0.70f, 0.18f);
	const FLinearColor Ink(0.04f, 0.045f, 0.05f);
	const FLinearColor Dim(0.62f, 0.65f, 0.68f);
	FLinearColor Shown(EKestrelRarity R) { return R == EKestrelRarity::Anomalous ? FLinearColor(0.92f, 0.92f, 0.95f) : KestrelLoot::RarityColor(R); }
}

void AKestrelHomeHUD::BeginPlay()
{
	Super::BeginPlay();
	Save = UKestrelSaveGame::LoadOrCreate();
	BuildShop();
	LoadMapPreview();
	IconCache = NewObject<UKestrelIconCache>(this);
}

void AKestrelHomeHUD::LoadMapPreview()
{
	MapPreview.Reset();
	const FString Dir = FPaths::ProjectContentDir() / TEXT("Kestrel/Data");
	for (const TCHAR* F : { TEXT("layout_L1_0.json"), TEXT("layout_L1_1.json") })
	{
		FString Json;
		if (!FFileHelper::LoadFileToString(Json, *(Dir / F))) { continue; }
		TSharedPtr<FJsonObject> Root;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
		if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid()) { continue; }
		for (const TSharedPtr<FJsonValue>& V : Root->GetArrayField(TEXT("rooms")))
		{
			const TSharedPtr<FJsonObject> R = V->AsObject();
			if (!R.IsValid()) { continue; }
			const float X0 = R->GetNumberField(TEXT("x0")), X1 = R->GetNumberField(TEXT("x1"));
			const float Y0 = R->GetNumberField(TEXT("y0")), Y1 = R->GetNumberField(TEXT("y1"));
			MapPreview.Add({ FVector2f(X0, Y0), FVector2f(X1, Y0) });
			MapPreview.Add({ FVector2f(X1, Y0), FVector2f(X1, Y1) });
			MapPreview.Add({ FVector2f(X1, Y1), FVector2f(X0, Y1) });
			MapPreview.Add({ FVector2f(X0, Y1), FVector2f(X0, Y0) });
		}
	}
}

void AKestrelHomeHUD::BuildShop()
{
	Shop.Reset();
	auto Add = [this](const FString& Name, float Markup)
	{
		FKestrelItem It = KestrelLoot::MakeByName(Name);
		if (!It.IsValid()) { return; }
		FShopEntry E;
		E.Item = It;
		const FKestrelGunDef* G = KestrelGuns::Find(Name);
		E.Price = G && G->Price > 0 ? G->Price : FMath::RoundToInt(It.Value * Markup);
		Shop.Add(E);
	};

	for (const FKestrelGunDef& G : KestrelGuns::All())
	{
		if (G.Price > 0 && G.Name != TEXT("Prototype Rifle")) { Add(G.Name, 1.0f); }
	}
	for (const TCHAR* N : { TEXT("Lv2 Riot Helmet"), TEXT("Lv3 Combat Helmet"), TEXT("Lv4 Ballistic Helmet"), TEXT("Lv5 Assault Helmet"),
		TEXT("Lv2 Police Vest"), TEXT("Lv3 Plate Carrier"), TEXT("Lv4 Ceramic Armour"), TEXT("Lv5 Assault Armour"),
		TEXT("Field Medkit"), TEXT("Surgical Kit"), TEXT("Military Trauma Kit") })
	{
		Add(N, 1.3f);
	}
}

// ---------------------------------------------------------------- primitives

void AKestrelHomeHUD::Panel(float X, float Y, float W, float H, float A)
{
	DrawRect(FLinearColor(0.02f, 0.03f, 0.04f, A), X, Y, W, H);
}

void AKestrelHomeHUD::Text(const FString& S, float X, float Y, const FLinearColor& C, UFont* Font, float Scale, bool bCenter)
{
	if (bCenter)
	{
		float TW = 0, TH = 0;
		GetTextSize(S, TW, TH, Font, Scale);
		X -= TW * 0.5f;
	}
	DrawText(S, C, X, Y, Font, Scale, false);
}

FString AKestrelHomeHUD::Fit(const FString& S, float MaxW, UFont* Font, float Scale)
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

bool AKestrelHomeHUD::Button(const FBox2f& R, const FString& Label, EAct Act, int32 Index, bool bSelected, const FLinearColor* Accent)
{
	const bool bHover = Hover(R);
	const float W = R.Max.X - R.Min.X, H = R.Max.Y - R.Min.Y;
	FLinearColor Bg = bSelected ? FLinearColor(0.85f, 0.62f, 0.12f, 0.95f) : (bHover ? FLinearColor(0.2f, 0.22f, 0.25f, 0.95f) : FLinearColor(0.08f, 0.09f, 0.1f, 0.9f));
	DrawRect(Bg, R.Min.X, R.Min.Y, W, H);
	if (Accent) { DrawRect(*Accent, R.Min.X, R.Min.Y, 4.0f * UI, H); }
	UFont* Small = GEngine->GetSmallFont();
	Text(Fit(Label, W - 20.0f * UI, Small, UI * 1.15f), R.Min.X + 12.0f * UI, R.Min.Y + (H - 18.0f * UI) * 0.5f, bSelected ? FLinearColor(0.05f, 0.05f, 0.05f) : FLinearColor::White, Small, UI * 1.15f);
	FButton B;
	B.Rect = R;
	B.Act = Act;
	B.Index = Index;
	Buttons.Add(B);
	return bHover;
}

void AKestrelHomeHUD::Bar(float X, float Y, float W, const FString& Label, float Pct, const FString& ValueText)
{
	UFont* Small = GEngine->GetSmallFont();
	Text(Label, X, Y, Dim, Small, UI * 1.05f);
	Text(ValueText, X + W, Y, FLinearColor::White, Small, UI * 1.05f);
	const float BY = Y + 22.0f * UI;
	DrawRect(FLinearColor(1, 1, 1, 0.08f), X, BY, W, 6.0f * UI);
	DrawRect(Gold, X, BY, W * FMath::Clamp(Pct, 0.02f, 1.0f), 6.0f * UI);
}

void AKestrelHomeHUD::ItemBox(const FBox2f& R, const FKestrelItem& It, bool bSelected)
{
	UFont* Small = GEngine->GetSmallFont();
	const float W = R.Max.X - R.Min.X, H = R.Max.Y - R.Min.Y;
	const FLinearColor RC = KestrelLoot::RarityColor(It.Rarity);
	DrawRect(FLinearColor(0.05f, 0.06f, 0.07f, 0.95f), R.Min.X, R.Min.Y, W, H);
	DrawRect(FLinearColor(RC.R, RC.G, RC.B, It.Rarity == EKestrelRarity::Anomalous ? 0.9f : 0.3f), R.Min.X, R.Min.Y, W, H);
	if (IconCache)
	{
		if (UTextureRenderTarget2D* Tex = IconCache->Get(GetWorld(), KestrelLoot::IconMesh(It)))
		{
			const float S = FMath::Min(W, H) * 0.85f;
			DrawTexture(Tex, R.Min.X + (W - S) * 0.5f, R.Min.Y + (H - S) * 0.5f + 6.0f * UI, S, S, 0, 0, 1, 1, FLinearColor::White, BLEND_Additive);
		}
	}
	DrawRect(Shown(It.Rarity), R.Min.X, R.Max.Y - 4.0f * UI, W, 4.0f * UI);
	Text(Fit(It.Name, W - 10.0f * UI, Small, UI * 0.95f), R.Min.X + 5.0f * UI, R.Min.Y + 5.0f * UI, FLinearColor::White, Small, UI * 0.95f);
	Text(KestrelLoot::FormatValue(It.Value), R.Min.X + 5.0f * UI, R.Max.Y - 24.0f * UI, Shown(It.Rarity), Small, UI * 0.9f);
	if (bSelected || Hover(R))
	{
		const FLinearColor O = bSelected ? Gold : FLinearColor(1, 1, 1, 0.8f);
		const float T = 2.0f * UI;
		DrawRect(O, R.Min.X, R.Min.Y, W, T); DrawRect(O, R.Min.X, R.Max.Y - T, W, T);
		DrawRect(O, R.Min.X, R.Min.Y, T, H); DrawRect(O, R.Max.X - T, R.Min.Y, T, H);
	}
}

// ---------------------------------------------------------------- main

void AKestrelHomeHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) { return; }
	if (!Save) { Save = UKestrelSaveGame::LoadOrCreate(); BuildShop(); LoadMapPreview(); }

	UI = FMath::Clamp(Canvas->ClipY / 1080.0f, 0.6f, 2.0f);
	Buttons.Reset();
	if (IconCache) { IconCache->NewFrame(); }
	MouseX = MouseY = -1.0f;
	if (APlayerController* PC = GetOwningPlayerController())
	{
		PC->GetMousePosition(MouseX, MouseY);
	}

	if (!Save->Stash.IsValidIndex(SelPrimary)) { SelPrimary = -1; }
	if (!Save->Stash.IsValidIndex(SelHelmet)) { SelHelmet = -1; }
	if (!Save->Stash.IsValidIndex(SelArmor)) { SelArmor = -1; }
	if (!Save->Stash.IsValidIndex(SelStash)) { SelStash = -1; }

	// matchmaking countdown
	if (bQueueing)
	{
		QueueTime += GetWorld()->GetDeltaSeconds();
		if (QueueTime >= 4.5f)
		{
			bQueueing = false;
			DoDeploy();
			return;
		}
	}

	// soft vignette so the panels read over the 3D scene
	DrawRect(FLinearColor(0, 0, 0, 0.35f), 0, 0, Canvas->ClipX * 0.22f, Canvas->ClipY);
	DrawRect(FLinearColor(0, 0, 0, 0.35f), Canvas->ClipX * 0.74f, 0, Canvas->ClipX * 0.26f, Canvas->ClipY);

	DrawTopBar();
	switch (TabIndex)
	{
	case 0: DrawOperation(); break;
	case 1: DrawStash(); break;
	case 2: DrawShop(); break;
	case 3: DrawGunsmith(); break;
	default: DrawProfile(); break;
	}
	DrawQueuePill();

	if (MessageTime > 0.0f)
	{
		MessageTime -= GetWorld()->GetDeltaSeconds();
		Panel(Canvas->ClipX * 0.5f - 300.0f * UI, Canvas->ClipY - 70.0f * UI, 600.0f * UI, 40.0f * UI, 0.8f);
		Text(Message, Canvas->ClipX * 0.5f, Canvas->ClipY - 60.0f * UI, Gold, GEngine->GetMediumFont(), UI, true);
	}

	HandleClick();
}

void AKestrelHomeHUD::DrawTopBar()
{
	UFont* Small = GEngine->GetSmallFont();
	const float H = 58.0f * UI;
	DrawRect(FLinearColor(0.015f, 0.02f, 0.025f, 0.92f), 0, 0, Canvas->ClipX, H);
	DrawRect(FLinearColor(1, 1, 1, 0.08f), 0, H, Canvas->ClipX, 1.0f * UI);

	// logo block
	DrawRect(Gold, 24.0f * UI, 16.0f * UI, 26.0f * UI, 26.0f * UI);
	Text(TEXT("K"), 37.0f * UI, 18.0f * UI, Ink, GEngine->GetMediumFont(), UI, true);
	Text(TEXT("PROJECT KESTREL"), 62.0f * UI, 19.0f * UI, FLinearColor::White, GEngine->GetMediumFont(), UI * 0.95f);

	const TCHAR* Tabs[5] = { TEXT("OPERATION"), TEXT("STASH"), TEXT("MARKET"), TEXT("GUNSMITH"), TEXT("PROFILE") };
	float X = 300.0f * UI;
	for (int32 i = 0; i < 5; ++i)
	{
		float TW = 0, TH = 0;
		GetTextSize(Tabs[i], TW, TH, Small, UI * 1.15f);
		const FBox2f R = Box(X - 14.0f * UI, 0, TW + 28.0f * UI, H);
		const bool bSel = TabIndex == i;
		if (Hover(R) && !bSel) { DrawRect(FLinearColor(1, 1, 1, 0.05f), R.Min.X, 0, R.Max.X - R.Min.X, H); }
		Text(Tabs[i], X, 20.0f * UI, bSel ? FLinearColor::White : Dim, Small, UI * 1.15f);
		if (bSel) { DrawRect(Gold, R.Min.X, H - 3.0f * UI, R.Max.X - R.Min.X, 3.0f * UI); }
		AddHit(R, EAct::Tab, i);
		X += TW + 46.0f * UI;
	}

	// currency
	const FString Money = KestrelLoot::FormatValue(Save->Money);
	float MW = 0, MH = 0;
	GetTextSize(Money, MW, MH, GEngine->GetMediumFont(), UI);
	const float MX = Canvas->ClipX - 40.0f * UI - MW;
	DrawRect(Gold, MX - 22.0f * UI, 22.0f * UI, 12.0f * UI, 12.0f * UI);
	Text(Money, MX, 17.0f * UI, FLinearColor::White, GEngine->GetMediumFont(), UI);
}

void AKestrelHomeHUD::DrawQueuePill()
{
	if (!bQueueing) { return; }
	UFont* Small = GEngine->GetSmallFont();
	const float W = 560.0f * UI, H = 40.0f * UI;
	const float X = Canvas->ClipX * 0.5f - W * 0.5f, Y = 66.0f * UI;
	Panel(X, Y, W, H, 0.9f);
	DrawRect(Gold, X, Y + H - 2.0f * UI, W * FMath::Clamp(QueueTime / 4.5f, 0.0f, 1.0f), 2.0f * UI);
	const int32 Secs = (int32)QueueTime;
	Text(FString::Printf(TEXT("FINDING SQUAD   00:%02d     Kestrel Research Centre - %s"), Secs, KestrelLoot::GlobalDifficulty() > 1.2f ? TEXT("Hard") : TEXT("Normal")),
		X + 16.0f * UI, Y + 10.0f * UI, FLinearColor::White, Small, UI * 1.1f);
	const FBox2f C = Box(X + W - 96.0f * UI, Y + 6.0f * UI, 86.0f * UI, H - 12.0f * UI);
	DrawRect(Hover(C) ? FLinearColor(0.75f, 0.2f, 0.15f) : FLinearColor(0.35f, 0.12f, 0.1f), C.Min.X, C.Min.Y, 86.0f * UI, H - 12.0f * UI);
	Text(TEXT("CANCEL"), (C.Min.X + C.Max.X) * 0.5f, C.Min.Y + 6.0f * UI, FLinearColor::White, Small, UI, true);
	AddHit(C, EAct::CancelQueue);
}

const FKestrelGunDef* AKestrelHomeHUD::SelectedGun() const
{
	if (Save && Save->Stash.IsValidIndex(SelPrimary))
	{
		if (const FKestrelGunDef* G = KestrelGuns::Find(Save->Stash[SelPrimary].Name)) { return G; }
	}
	return &KestrelGuns::Starter();
}

void AKestrelHomeHUD::DrawOperation()
{
	UFont* Font = GEngine->GetMediumFont();
	UFont* Small = GEngine->GetSmallFont();
	const bool bHard = KestrelLoot::GlobalDifficulty() > 1.2f;

	// --- left: squad or loadout ---
	const float LX = 36.0f * UI, LY = 100.0f * UI;
	if (bLoadoutOpen)
	{
		DrawLoadoutPanel(LX, LY, 420.0f * UI, Canvas->ClipY - LY - 120.0f * UI);
	}
	else
	{
		Text(TEXT("SQUAD  -  ALPHA"), LX, LY, Dim, Small, UI * 1.1f);
		const TCHAR* Names[3] = { TEXT("You"), TEXT("Alpha-2"), TEXT("Alpha-3") };
		for (int32 i = 0; i < 3; ++i)
		{
			const float Y = LY + (30.0f + i * 54.0f) * UI;
			const bool bFilled = i == 0 || KestrelLoot::SquadFill();
			Panel(LX, Y, 300.0f * UI, 48.0f * UI, 0.7f);
			DrawRect(bFilled ? Gold : FLinearColor(0.3f, 0.3f, 0.32f), LX, Y, 4.0f * UI, 48.0f * UI);
			Text(bFilled ? Names[i] : TEXT("Empty slot"), LX + 16.0f * UI, Y + 6.0f * UI, bFilled ? FLinearColor::White : Dim, Small, UI * 1.15f);
			Text(i == 0 ? TEXT("Operator  -  Ready") : (bFilled ? TEXT("AI teammate  -  Ready") : TEXT("Squad fill off")), LX + 16.0f * UI, Y + 26.0f * UI, Dim, Small, UI * 0.95f);
			if (bFilled) { DrawRect(FLinearColor(0.3f, 0.9f, 0.45f), LX + 280.0f * UI, Y + 20.0f * UI, 8.0f * UI, 8.0f * UI); }
		}

		// current kit summary
		const float KY = LY + 210.0f * UI;
		Text(TEXT("KIT"), LX, KY, Dim, Small, UI * 1.1f);
		const FKestrelGunDef* G = SelectedGun();
		const FString Helm = Save->Stash.IsValidIndex(SelHelmet) ? Save->Stash[SelHelmet].Name : FString(TEXT("No helmet"));
		const FString Arm = Save->Stash.IsValidIndex(SelArmor) ? Save->Stash[SelArmor].Name : FString(TEXT("No armour"));
		const FString Lines[3] = { G->Name, Helm, Arm };
		for (int32 i = 0; i < 3; ++i)
		{
			Text(Lines[i], LX, KY + (28.0f + i * 26.0f) * UI, FLinearColor::White, Small, UI * 1.1f);
		}
	}

	// --- right column ---
	const float RW = 420.0f * UI;
	const float RX = Canvas->ClipX - RW - 36.0f * UI;
	float Y = Canvas->ClipY - 420.0f * UI;

	// toggles
	auto Toggle = [&](const FString& Label, bool bOn, EAct Act)
	{
		const FBox2f R = Box(RX + RW - 230.0f * UI, Y, 230.0f * UI, 30.0f * UI);
		Text(Label, R.Min.X, Y + 5.0f * UI, Hover(R) ? FLinearColor::White : Dim, Small, UI * 1.1f);
		DrawRect(FLinearColor(1, 1, 1, 0.15f), R.Max.X - 22.0f * UI, Y + 4.0f * UI, 20.0f * UI, 20.0f * UI);
		if (bOn) { DrawRect(Gold, R.Max.X - 18.0f * UI, Y + 8.0f * UI, 12.0f * UI, 12.0f * UI); }
		AddHit(R, Act);
		Y += 34.0f * UI;
	};
	Toggle(TEXT("Squad Fill"), KestrelLoot::SquadFill(), EAct::ToggleSquadFill);
	Toggle(TEXT("Bring 3 meds"), bBringMeds, EAct::ToggleMeds);
	Y += 8.0f * UI;

	// map card
	const float CH = 190.0f * UI;
	Panel(RX, Y, RW, CH, 0.85f);
	{
		// layout preview in the card
		const float PX = RX + RW - 150.0f * UI, PY = Y + CH * 0.5f;
		const float S = 120.0f * UI / 14000.0f;
		for (const FMapLine& L : MapPreview)
		{
			DrawLine(PX + L.A.X * S, PY + L.A.Y * S, PX + L.B.X * S, PY + L.B.Y * S, FLinearColor(0.5f, 0.85f, 0.9f, 0.35f), 1.0f);
		}
	}
	Text(TEXT("KESTREL RESEARCH CENTRE"), RX + 16.0f * UI, Y + 16.0f * UI, FLinearColor::White, Font, UI * 0.95f);
	Text(TEXT("Underground lab complex - 3 squads"), RX + 16.0f * UI, Y + 46.0f * UI, Dim, Small, UI);
	Text(TEXT("Extract with what you find"), RX + 16.0f * UI, Y + 66.0f * UI, Dim, Small, UI);
	const FBox2f DiffR = Box(RX + 16.0f * UI, Y + CH - 50.0f * UI, 150.0f * UI, 34.0f * UI);
	DrawRect(bHard ? FLinearColor(0.75f, 0.2f, 0.15f, 0.95f) : FLinearColor(0.15f, 0.45f, 0.3f, 0.95f), DiffR.Min.X, DiffR.Min.Y, 150.0f * UI, 34.0f * UI);
	if (Hover(DiffR)) { DrawRect(FLinearColor(1, 1, 1, 0.1f), DiffR.Min.X, DiffR.Min.Y, 150.0f * UI, 34.0f * UI); }
	Text(bHard ? TEXT("HARD  (better loot)") : TEXT("NORMAL"), (DiffR.Min.X + DiffR.Max.X) * 0.5f, DiffR.Min.Y + 8.0f * UI, FLinearColor::White, Small, UI * 1.05f, true);
	AddHit(DiffR, EAct::ToggleDifficulty);
	Y += CH + 14.0f * UI;

	// loadout + deploy buttons
	const float BH = 86.0f * UI;
	const FBox2f LoadR = Box(RX, Y, 96.0f * UI, BH);
	DrawRect(Hover(LoadR) || bLoadoutOpen ? FLinearColor(0.25f, 0.27f, 0.3f, 0.95f) : FLinearColor(0.1f, 0.11f, 0.12f, 0.92f), LoadR.Min.X, LoadR.Min.Y, 96.0f * UI, BH);
	Text(TEXT("LOADOUT"), (LoadR.Min.X + LoadR.Max.X) * 0.5f, LoadR.Min.Y + BH * 0.5f - 9.0f * UI, FLinearColor::White, Small, UI * 1.05f, true);
	AddHit(LoadR, EAct::ToggleLoadout);

	const FBox2f DepR = Box(RX + 106.0f * UI, Y, RW - 106.0f * UI, BH);
	const bool bH = Hover(DepR);
	const FLinearColor DepCol = bQueueing ? (bH ? FLinearColor(0.8f, 0.25f, 0.18f) : FLinearColor(0.6f, 0.18f, 0.14f)) : (bH ? FLinearColor(1.0f, 0.78f, 0.3f) : Gold);
	DrawRect(DepCol, DepR.Min.X, DepR.Min.Y, DepR.Max.X - DepR.Min.X, BH);
	Text(bQueueing ? TEXT("CANCEL") : TEXT("DEPLOY"), (DepR.Min.X + DepR.Max.X) * 0.5f, DepR.Min.Y + BH * 0.5f - 18.0f * UI, bQueueing ? FLinearColor::White : Ink, GEngine->GetLargeFont(), UI * 1.25f, true);
	AddHit(DepR, bQueueing ? EAct::CancelQueue : EAct::Deploy);

	Text(TEXT("Gear you deploy with is lost if you die. Extract to keep it and everything you find."), 36.0f * UI, Canvas->ClipY - 40.0f * UI, Dim, Small, UI);
}

void AKestrelHomeHUD::DrawLoadoutPanel(float X, float Y, float W, float H)
{
	UFont* Font = GEngine->GetMediumFont();
	UFont* Small = GEngine->GetSmallFont();
	const float RowH = 38.0f * UI;
	Panel(X - 12.0f * UI, Y - 12.0f * UI, W + 24.0f * UI, H, 0.88f);
	Text(TEXT("LOADOUT"), X, Y, Gold, Font, UI);
	float CY = Y + 36.0f * UI;

	Text(TEXT("PRIMARY"), X, CY, Dim, Small, UI); CY += 22.0f * UI;
	Button(Box(X, CY, W, RowH - 4.0f * UI), TEXT("M1911 Pistol  (free)"), EAct::PickPrimary, -1, SelPrimary == -1); CY += RowH;
	int32 Count = 0;
	for (int32 i = 0; i < Save->Stash.Num() && Count < 5; ++i)
	{
		const FKestrelItem& It = Save->Stash[i];
		if (It.Kind != EKestrelItemKind::Weapon || !KestrelGuns::Find(It.Name)) { continue; }
		const FLinearColor A = Shown(It.Rarity);
		Button(Box(X, CY, W, RowH - 4.0f * UI), It.Name, EAct::PickPrimary, i, SelPrimary == i, &A);
		CY += RowH; ++Count;
	}
	CY += 8.0f * UI;
	Text(TEXT("HELMET"), X, CY, Dim, Small, UI); CY += 22.0f * UI;
	Button(Box(X, CY, W, RowH - 4.0f * UI), TEXT("None"), EAct::PickHelmet, -1, SelHelmet == -1); CY += RowH;
	Count = 0;
	for (int32 i = 0; i < Save->Stash.Num() && Count < 3; ++i)
	{
		const FKestrelItem& It = Save->Stash[i];
		if (It.Kind != EKestrelItemKind::Helmet) { continue; }
		const FLinearColor A = Shown(It.Rarity);
		Button(Box(X, CY, W, RowH - 4.0f * UI), FString::Printf(TEXT("%s  %d/%d"), *It.Name, (int32)It.Durability, (int32)It.MaxDurability), EAct::PickHelmet, i, SelHelmet == i, &A);
		CY += RowH; ++Count;
	}
	CY += 8.0f * UI;
	Text(TEXT("ARMOUR"), X, CY, Dim, Small, UI); CY += 22.0f * UI;
	Button(Box(X, CY, W, RowH - 4.0f * UI), TEXT("None"), EAct::PickArmor, -1, SelArmor == -1); CY += RowH;
	Count = 0;
	for (int32 i = 0; i < Save->Stash.Num() && Count < 3; ++i)
	{
		const FKestrelItem& It = Save->Stash[i];
		if (It.Kind != EKestrelItemKind::Armor) { continue; }
		const FLinearColor A = Shown(It.Rarity);
		Button(Box(X, CY, W, RowH - 4.0f * UI), FString::Printf(TEXT("%s  %d/%d"), *It.Name, (int32)It.Durability, (int32)It.MaxDurability), EAct::PickArmor, i, SelArmor == i, &A);
		CY += RowH; ++Count;
	}
}

void AKestrelHomeHUD::DrawGunsmith()
{
	UFont* Font = GEngine->GetMediumFont();
	UFont* Small = GEngine->GetSmallFont();
	const float X = 40.0f * UI, Y = 100.0f * UI, ColW = 360.0f * UI, RowH = 42.0f * UI;

	// owned guns: free sidearm + stash weapons
	TArray<FString> Guns;
	Guns.Add(KestrelGuns::Starter().Name);
	for (const FKestrelItem& It : Save->Stash)
	{
		if (It.Kind == EKestrelItemKind::Weapon && KestrelGuns::Find(It.Name)) { Guns.AddUnique(It.Name); }
	}
	SelGunsmith = FMath::Clamp(SelGunsmith, 0, Guns.Num() - 1);

	Panel(X - 12.0f * UI, Y - 12.0f * UI, ColW + 24.0f * UI, Canvas->ClipY - Y - 60.0f * UI, 0.85f);
	Text(TEXT("YOUR WEAPONS"), X, Y, Dim, Small, UI * 1.1f);
	for (int32 i = 0; i < Guns.Num(); ++i)
	{
		Button(Box(X, Y + 30.0f * UI + i * RowH, ColW, RowH - 4.0f * UI), Guns[i], EAct::PickGunsmith, i, SelGunsmith == i);
	}

	const FKestrelGunDef* G = KestrelGuns::Find(Guns[SelGunsmith]);
	if (!G) { return; }
	const float RX = Canvas->ClipX - 520.0f * UI, RW = 460.0f * UI;
	Panel(RX - 14.0f * UI, Y - 12.0f * UI, RW + 28.0f * UI, 600.0f * UI, 0.85f);
	Text(G->Name.ToUpper(), RX, Y, Gold, GEngine->GetLargeFont(), UI);
	Text(FString::Printf(TEXT("%s  -  %s  -  %s"), *G->Category, *G->Caliber, G->bFullAuto ? TEXT("Full auto") : TEXT("Semi / bolt")), RX, Y + 44.0f * UI, Dim, Small, UI * 1.1f);
	float CY = Y + 84.0f * UI;
	Bar(RX, CY, RW - 70.0f * UI, TEXT("Damage"), G->Damage / 160.0f, FString::FromInt((int32)G->Damage)); CY += 50.0f * UI;
	Bar(RX, CY, RW - 70.0f * UI, TEXT("Fire rate"), G->RPM / 1100.0f, FString::Printf(TEXT("%d rpm"), (int32)G->RPM)); CY += 50.0f * UI;
	Bar(RX, CY, RW - 70.0f * UI, TEXT("Recoil control"), 1.0f - G->RecoilVertical / 4.2f, FString::Printf(TEXT("%.1f"), G->RecoilVertical)); CY += 50.0f * UI;
	Bar(RX, CY, RW - 70.0f * UI, TEXT("Hip accuracy"), 1.0f - G->HipSpread / 9.0f, FString::Printf(TEXT("%.1f deg"), G->HipSpread)); CY += 50.0f * UI;
	Bar(RX, CY, RW - 70.0f * UI, TEXT("Muzzle velocity"), G->MuzzleVelocity / 120000.0f, FString::Printf(TEXT("%d m/s"), (int32)(G->MuzzleVelocity / 100.0f))); CY += 50.0f * UI;
	Bar(RX, CY, RW - 70.0f * UI, TEXT("Magazine"), G->Magazine / 40.0f, FString::FromInt(G->Magazine)); CY += 60.0f * UI;

	Text(TEXT("ATTACHMENT SLOTS"), RX, CY, Dim, Small, UI * 1.1f);
	CY += 28.0f * UI;
	const TCHAR* Slots[5] = { TEXT("Optic"), TEXT("Muzzle"), TEXT("Grip"), TEXT("Magazine"), TEXT("Stock") };
	const float SW = RW / 5.0f;
	for (int32 i = 0; i < 5; ++i)
	{
		DrawRect(FLinearColor(1, 1, 1, 0.06f), RX + i * SW, CY, SW - 6.0f * UI, 64.0f * UI);
		Text(Slots[i], RX + i * SW + (SW - 6.0f * UI) * 0.5f, CY + 22.0f * UI, Dim, Small, UI, true);
	}
	Text(TEXT("Attachment parts arrive with the weapon parts pack."), RX, CY + 76.0f * UI, Dim, Small, UI * 0.95f);
}


void AKestrelHomeHUD::DrawStash()
{
	UFont* Font = GEngine->GetMediumFont();
	UFont* Small = GEngine->GetSmallFont();
	const float Cell = 104.0f * UI;
	const int32 Cols = 10;
	const float X = 40.0f * UI, Y = 110.0f * UI;

	int32 Total = 0;
	for (const FKestrelItem& I : Save->Stash) { Total += I.Value; }
	Panel(X - 14.0f * UI, Y - 14.0f * UI, Cols * Cell + 28.0f * UI, Canvas->ClipY - Y - 60.0f * UI);
	Text(FString::Printf(TEXT("STASH   %d items   worth %s"), Save->Stash.Num(), *KestrelLoot::FormatValue(Total)), X, Y, FLinearColor::White, Font, UI);
	Text(TEXT("Left-click: inspect     Right-click: sell"), X + 560.0f * UI, Y + 4.0f * UI, Dim, Small, UI * 1.05f);

	const float GY = Y + 44.0f * UI;
	for (int32 i = 0; i < Save->Stash.Num(); ++i)
	{
		const int32 C = i % Cols, R = i / Cols;
		const float BY = GY + R * Cell;
		if (BY + Cell > Canvas->ClipY - 80.0f * UI) { break; }
		const FBox2f Rct = Box(X + C * Cell, BY, Cell - 6.0f * UI, Cell - 6.0f * UI);
		ItemBox(Rct, Save->Stash[i], SelStash == i);
		FButton B; B.Rect = Rct; B.Act = EAct::StashItem; B.Index = i; Buttons.Add(B);
	}
	if (Save->Stash.Num() == 0)
	{
		Text(TEXT("Empty. Extract from a raid to bring loot home."), X, GY + 20.0f * UI, Dim, Font, UI);
	}

	// side panel
	const float SX = X + Cols * Cell + 50.0f * UI;
	const float SW = Canvas->ClipX - SX - 40.0f * UI;
	if (SW > 200.0f * UI)
	{
		Panel(SX - 14.0f * UI, Y - 14.0f * UI, SW + 28.0f * UI, 330.0f * UI);
		if (Save->Stash.IsValidIndex(SelStash))
		{
			const FKestrelItem& It = Save->Stash[SelStash];
			Text(Fit(It.Name, SW, Font, UI), SX, Y, Shown(It.Rarity), Font, UI);
			Text(FString::Printf(TEXT("%s %s"), *KestrelLoot::RarityName(It.Rarity), *KestrelLoot::KindName(It.Kind)), SX, Y + 34.0f * UI, Dim, Small, UI * 1.1f);
			Text(FString::Printf(TEXT("Value %s"), *KestrelLoot::FormatValue(It.Value)), SX, Y + 62.0f * UI, Gold, Small, UI * 1.1f);
			if (It.MaxDurability > 0.0f) { Text(FString::Printf(TEXT("Protection Lv%d   Durability %d/%d"), It.Tier, (int32)It.Durability, (int32)It.MaxDurability), SX, Y + 90.0f * UI, FLinearColor::White, Small, UI * 1.1f); }
			if (const FKestrelGunDef* G = KestrelGuns::Find(It.Name)) { Text(FString::Printf(TEXT("%s  %s  %d dmg  %d rpm"), *G->Category, *G->Caliber, (int32)G->Damage, (int32)G->RPM), SX, Y + 90.0f * UI, FLinearColor::White, Small, UI * 1.1f); }
		}
		else
		{
			Text(TEXT("Select an item"), SX, Y, Dim, Font, UI);
		}
		Button(Box(SX, Y + 240.0f * UI, SW, 46.0f * UI), TEXT("SELL ALL COMMON (grey) ITEMS"), EAct::SellCommon, 0, false);
	}
}

void AKestrelHomeHUD::DrawShop()
{
	UFont* Font = GEngine->GetMediumFont();
	UFont* Small = GEngine->GetSmallFont();
	const float X = 40.0f * UI, Y = 110.0f * UI;
	const float ColW = (Canvas->ClipX - X * 2 - 40.0f * UI) / 2.0f;
	const float RowH = 46.0f * UI;

	Panel(X - 14.0f * UI, Y - 14.0f * UI, Canvas->ClipX - X * 2 + 28.0f * UI, Canvas->ClipY - Y - 60.0f * UI);
	Text(TEXT("MARKET   -   bought items go to your stash"), X, Y, FLinearColor::White, Font, UI);

	const int32 PerCol = FMath::Max(1, (int32)((Canvas->ClipY - Y - 140.0f * UI) / RowH));
	for (int32 i = 0; i < Shop.Num(); ++i)
	{
		const int32 Col = i / PerCol, Row = i % PerCol;
		if (Col > 1) { break; }
		const float RX = X + Col * (ColW + 40.0f * UI);
		const float RY = Y + 48.0f * UI + Row * RowH;
		const FShopEntry& E = Shop[i];
		const bool bAfford = Save->Money >= E.Price;
		const FLinearColor A = Shown(E.Item.Rarity);
		Button(Box(RX, RY, ColW - 180.0f * UI, RowH - 6.0f * UI), FString::Printf(TEXT("%s   (%s)"), *E.Item.Name, *KestrelLoot::KindName(E.Item.Kind)), EAct::None, i, false, &A);
		const FBox2f BuyR = Box(RX + ColW - 170.0f * UI, RY, 170.0f * UI, RowH - 6.0f * UI);
		const bool bH = Hover(BuyR);
		DrawRect(bAfford ? (bH ? FLinearColor(0.35f, 0.85f, 0.4f) : FLinearColor(0.2f, 0.6f, 0.28f)) : FLinearColor(0.3f, 0.12f, 0.1f), BuyR.Min.X, BuyR.Min.Y, 170.0f * UI, RowH - 6.0f * UI);
		Text(FString::Printf(TEXT("BUY  %s"), *KestrelLoot::FormatValue(E.Price)), (BuyR.Min.X + BuyR.Max.X) * 0.5f, BuyR.Min.Y + 10.0f * UI, FLinearColor::White, Small, UI * 1.1f, true);
		FButton B; B.Rect = BuyR; B.Act = EAct::Buy; B.Index = i; Buttons.Add(B);
	}
}

void AKestrelHomeHUD::DrawProfile()
{
	UFont* Font = GEngine->GetMediumFont();
	const float X = Canvas->ClipX * 0.5f - 300.0f * UI, Y = 140.0f * UI;
	Panel(X - 20.0f * UI, Y - 20.0f * UI, 640.0f * UI, 360.0f * UI);
	const int32 Raids = Save->RaidsExtracted + Save->RaidsKIA;
	const float Rate = Raids > 0 ? 100.0f * Save->RaidsExtracted / Raids : 0.0f;
	const FString Lines[6] = {
		FString::Printf(TEXT("Raids played        %d"), Raids),
		FString::Printf(TEXT("Extracted           %d"), Save->RaidsExtracted),
		FString::Printf(TEXT("Killed in action    %d"), Save->RaidsKIA),
		FString::Printf(TEXT("Survival rate       %.0f%%"), Rate),
		FString::Printf(TEXT("Total kills         %d"), Save->TotalKills),
		FString::Printf(TEXT("Value extracted     %s"), *KestrelLoot::FormatValue((int32)FMath::Min<int64>(Save->TotalExtractedValue, MAX_int32))) };
	Text(TEXT("OPERATOR PROFILE"), X, Y, Gold, GEngine->GetLargeFont(), UI);
	for (int32 i = 0; i < 6; ++i)
	{
		Text(Lines[i], X, Y + (60.0f + i * 42.0f) * UI, FLinearColor::White, Font, UI * 1.1f);
	}
}

// ---------------------------------------------------------------- input

void AKestrelHomeHUD::HandleClick()
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC) { return; }
	const bool bLeft = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
	const bool bRight = PC->WasInputKeyJustPressed(EKeys::RightMouseButton);
	if (!bLeft && !bRight) { return; }

	for (int32 i = Buttons.Num() - 1; i >= 0; --i)
	{
		const FButton& B = Buttons[i];
		if (!Hover(B.Rect)) { continue; }

		switch (B.Act)
		{
		case EAct::Tab:              TabIndex = B.Index; bLoadoutOpen = false; break;
		case EAct::PickPrimary:      SelPrimary = B.Index; break;
		case EAct::PickHelmet:       SelHelmet = B.Index; break;
		case EAct::PickArmor:        SelArmor = B.Index; break;
		case EAct::PickGunsmith:     SelGunsmith = B.Index; break;
		case EAct::ToggleMeds:       bBringMeds = !bBringMeds; break;
		case EAct::ToggleLoadout:    bLoadoutOpen = !bLoadoutOpen; break;
		case EAct::ToggleSquadFill:  KestrelLoot::SquadFill() = !KestrelLoot::SquadFill(); break;
		case EAct::ToggleDifficulty: KestrelLoot::GlobalDifficulty() = KestrelLoot::GlobalDifficulty() > 1.2f ? 1.0f : 1.6f; break;
		case EAct::Deploy:           bQueueing = true; QueueTime = 0.0f; break;
		case EAct::CancelQueue:      bQueueing = false; QueueTime = 0.0f; break;
		case EAct::StashItem:
			if (bRight && Save->Stash.IsValidIndex(B.Index))
			{
				const FKestrelItem Sold = Save->Stash[B.Index];
				Save->Money += Sold.Value;
				Save->Stash.RemoveAt(B.Index);
				Save->Save();
				SelStash = SelPrimary = SelHelmet = SelArmor = -1;
				SetMessage(FString::Printf(TEXT("Sold %s for %s"), *Sold.Name, *KestrelLoot::FormatValue(Sold.Value)));
			}
			else
			{
				SelStash = B.Index;
			}
			break;
		case EAct::SellCommon:
		{
			int32 Gained = 0, Count = 0;
			for (int32 k = Save->Stash.Num() - 1; k >= 0; --k)
			{
				if (Save->Stash[k].Rarity == EKestrelRarity::Common && Save->Stash[k].Kind == EKestrelItemKind::Valuable)
				{
					Gained += Save->Stash[k].Value;
					Save->Stash.RemoveAt(k);
					++Count;
				}
			}
			Save->Money += Gained;
			Save->Save();
			SelStash = SelPrimary = SelHelmet = SelArmor = -1;
			SetMessage(FString::Printf(TEXT("Sold %d items for %s"), Count, *KestrelLoot::FormatValue(Gained)));
			break;
		}
		case EAct::Buy:
			if (Shop.IsValidIndex(B.Index))
			{
				const FShopEntry& E = Shop[B.Index];
				if (Save->Money < E.Price)
				{
					SetMessage(TEXT("Not enough money"));
				}
				else
				{
					Save->Money -= E.Price;
					Save->Stash.Add(E.Item);
					Save->Save();
					SetMessage(FString::Printf(TEXT("Bought %s"), *E.Item.Name));
				}
			}
			break;
		default: break;
		}
		return;
	}
}

void AKestrelHomeHUD::DoDeploy()
{
	TArray<int32> Take;
	if (Save->Stash.IsValidIndex(SelPrimary)) { Take.Add(SelPrimary); }
	if (Save->Stash.IsValidIndex(SelHelmet)) { Take.Add(SelHelmet); }
	if (Save->Stash.IsValidIndex(SelArmor)) { Take.Add(SelArmor); }
	if (bBringMeds)
	{
		int32 Meds = 0;
		for (int32 i = 0; i < Save->Stash.Num() && Meds < 3; ++i)
		{
			if (Save->Stash[i].Kind == EKestrelItemKind::Medical && !Take.Contains(i)) { Take.Add(i); ++Meds; }
		}
	}

	Save->Loadout.Reset();
	for (int32 Idx : Take) { Save->Loadout.Add(Save->Stash[Idx]); }
	Take.Sort([](int32 A, int32 B) { return A > B; });
	for (int32 Idx : Take) { Save->Stash.RemoveAt(Idx); }
	Save->Save();

	KestrelLoot::DeployedFromHome() = true;
	UGameplayStatics::OpenLevel(this, FName(TEXT("Lvl_Kestrel")));
}

