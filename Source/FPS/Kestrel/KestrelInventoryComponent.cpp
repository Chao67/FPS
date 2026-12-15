// Player / bot inventory and looting interaction.

#include "KestrelInventoryComponent.h"
#include "KestrelLootContainer.h"
#include "KestrelLootPickup.h"
#include "KestrelSaveGame.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	FLinearColor ToastColor(const FKestrelItem& I)
	{
		return KestrelLoot::RarityColor(I.Rarity == EKestrelRarity::Anomalous ? EKestrelRarity::Epic : I.Rarity);
	}

	const FLinearColor KWarnColor(1.0f, 0.35f, 0.3f);
}

UKestrelInventoryComponent::UKestrelInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UKestrelInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
	RaidStartTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
}

// ---------------------------------------------------------------- core

int32 UKestrelInventoryComponent::UsedSlots() const
{
	return UsedCells(EKestrelSection::Backpack);
}

TArray<FKestrelItem>* UKestrelInventoryComponent::SectionItems(EKestrelSection S)
{
	switch (S)
	{
	case EKestrelSection::Rig:      return &Rig;
	case EKestrelSection::Pockets:  return &Pockets;
	case EKestrelSection::Backpack: return &Items;
	case EKestrelSection::Secure:   return &Secure;
	case EKestrelSection::Container:
		if (AKestrelLootContainer* C = OpenContainer.Get()) { return &C->Items; }
		return nullptr;
	default: return nullptr;
	}
}

int32 UKestrelInventoryComponent::UsedCells(EKestrelSection S) const
{
	const TArray<FKestrelItem>* Arr = const_cast<UKestrelInventoryComponent*>(this)->SectionItems(S);
	int32 Used = 0;
	if (Arr) { for (const FKestrelItem& I : *Arr) { Used += KestrelLoot::Cells(I); } }
	return Used;
}

int32 UKestrelInventoryComponent::CapacityOf(EKestrelSection S) const
{
	switch (S)
	{
	case EKestrelSection::Rig:      return RigCapacity;
	case EKestrelSection::Pockets:  return PocketCapacity;
	case EKestrelSection::Backpack: return Capacity;
	case EKestrelSection::Secure:   return SecureCapacity;
	default:                        return 999;
	}
}

bool UKestrelInventoryComponent::Fits(EKestrelSection S, const FKestrelItem& Item) const
{
	const FIntPoint F = KestrelLoot::Footprint(Item);
	const bool bBulky = Item.Kind == EKestrelItemKind::Helmet || Item.Kind == EKestrelItemKind::Armor || F.X >= 4;
	switch (S)
	{
	case EKestrelSection::Rig:     if (bBulky || F.Y > 1 || F.X > 2) { return false; } break;
	case EKestrelSection::Pockets: if (F.X * F.Y != 1) { return false; } break;
	case EKestrelSection::Secure:  if (bBulky || F.X * F.Y > 2) { return false; } break;
	default: break;
	}
	return UsedCells(S) + KestrelLoot::Cells(Item) <= CapacityOf(S);
}

float UKestrelInventoryComponent::TotalWeight() const
{
	float W = 0.0f;
	for (const FKestrelItem& I : GetAllCarried()) { W += KestrelLoot::Weight(I); }
	for (const FKestrelItem& I : Secure) { W += KestrelLoot::Weight(I); }
	return W;
}

bool UKestrelInventoryComponent::MoveItem(EKestrelSection From, int32 Index, EKestrelSection To)
{
	if (From == To) { return false; }

	FKestrelItem It;
	if (From == EKestrelSection::Gear)
	{
		FKestrelItem* G = Index == 0 ? &Helmet : (Index == 1 ? &Armor : &PrimaryWeapon);
		if (!G->IsValid()) { return false; }
		It = *G;
		if (!Fits(To, It)) { AddToast(TEXT("Doesn't fit there"), FLinearColor(1.0f, 0.35f, 0.3f)); return false; }
		*G = FKestrelItem();
		SectionItems(To)->Add(It);
		return true;
	}

	TArray<FKestrelItem>* Src = SectionItems(From);
	if (!Src || !Src->IsValidIndex(Index)) { return false; }
	if (From == EKestrelSection::Container)
	{
		AKestrelLootContainer* C = OpenContainer.Get();
		if (!C || Index >= C->RevealedCount) { return false; }
	}
	It = (*Src)[Index];

	if (To == EKestrelSection::Gear)
	{
		if (It.Kind != EKestrelItemKind::Helmet && It.Kind != EKestrelItemKind::Armor && It.Kind != EKestrelItemKind::Weapon) { return false; }
		FKestrelItem* G = It.Kind == EKestrelItemKind::Helmet ? &Helmet : (It.Kind == EKestrelItemKind::Armor ? &Armor : &PrimaryWeapon);
		const FKestrelItem Old = *G;
		*G = It;
		Src->RemoveAt(Index);
		if (From == EKestrelSection::Container) { --OpenContainer->RevealedCount; }
		if (Old.IsValid()) { Src->Add(Old); if (From == EKestrelSection::Container) { ++OpenContainer->RevealedCount; } }
		return true;
	}

	TArray<FKestrelItem>* Dst = SectionItems(To);
	if (!Dst) { return false; }
	if (To != EKestrelSection::Container && !Fits(To, It))
	{
		AddToast(TEXT("Doesn't fit there"), FLinearColor(1.0f, 0.35f, 0.3f));
		return false;
	}

	Src->RemoveAt(Index);
	if (From == EKestrelSection::Container) { --OpenContainer->RevealedCount; ++ItemsLooted; }
	if (To == EKestrelSection::Container)
	{
		// put it with the already-revealed items
		Dst->Insert(It, OpenContainer->RevealedCount);
		++OpenContainer->RevealedCount;
	}
	else
	{
		Dst->Add(It);
	}
	return true;
}

void UKestrelInventoryComponent::DropItem(EKestrelSection From, int32 Index)
{
	if (From == EKestrelSection::Container) { return; }
	if (From == EKestrelSection::Gear)
	{
		FKestrelItem* G = Index == 0 ? &Helmet : (Index == 1 ? &Armor : &PrimaryWeapon);
		if (!G->IsValid()) { return; }
		SpawnDroppedItem(*G);
		*G = FKestrelItem();
		return;
	}
	TArray<FKestrelItem>* Src = SectionItems(From);
	if (!Src || !Src->IsValidIndex(Index)) { return; }
	SpawnDroppedItem((*Src)[Index]);
	Src->RemoveAt(Index);
}

int32 UKestrelInventoryComponent::TotalValue() const
{
	int32 Total = 0;
	for (const FKestrelItem& I : GetAllCarried()) { Total += I.Value; }
	return Total;
}

void UKestrelInventoryComponent::AddToast(const FString& Text, const FLinearColor& Color)
{
	FKestrelToast T;
	T.Text = Text;
	T.Color = Color;
	T.TimeLeft = 3.5f;
	Toasts.Insert(T, 0);
	if (Toasts.Num() > 6) { Toasts.SetNum(6); }
}

float UKestrelInventoryComponent::AbsorbDamage(float Damage, bool bHead)
{
	if (bHead)
	{
		Damage *= 2.5f;
	}

	FKestrelItem& Gear = bHead ? Helmet : Armor;
	const float Protection = KestrelLoot::GearProtection(Gear);
	if (Protection <= 0.0f) { return Damage; }

	const float Absorbed = Damage * Protection;
	const bool bWasIntact = Gear.Durability > 0.0f;
	Gear.Durability = FMath::Max(0.0f, Gear.Durability - Absorbed * 0.35f);

	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (bWasIntact && Gear.Durability <= 0.0f && Pawn && Pawn->IsPlayerControlled())
	{
		AddToast(FString::Printf(TEXT("%s broken!"), *Gear.Name), KWarnColor);
	}
	return Damage - Absorbed;
}

bool UKestrelInventoryComponent::AddItem(const FKestrelItem& Item, bool bAnnounce, EKestrelStore Store)
{
	if (!Item.IsValid()) { return false; }

	// helmets / armour / first weapon are equipped straight away if they are an upgrade
	if (Store != EKestrelStore::Rig)
	{
		FKestrelItem* Slot = nullptr;
		if (Item.Kind == EKestrelItemKind::Helmet) { Slot = &Helmet; }
		else if (Item.Kind == EKestrelItemKind::Armor) { Slot = &Armor; }
		else if (Item.Kind == EKestrelItemKind::Weapon && !PrimaryWeapon.IsValid()) { Slot = &PrimaryWeapon; }

		if (Slot && (!Slot->IsValid() || Item.Tier > Slot->Tier || (Item.Tier == Slot->Tier && Item.Durability > Slot->Durability)))
		{
			const FKestrelItem Old = *Slot;
			*Slot = Item;
			if (bAnnounce) { AddToast(FString::Printf(TEXT("Equipped %s"), *Item.Name), ToastColor(Item)); }
			if (Old.IsValid() && Fits(EKestrelSection::Backpack, Old)) { Items.Add(Old); }
			++ItemsLooted;
			return true;
		}
	}

	auto PutIn = [&](EKestrelSection S, const TCHAR* Where) -> bool
	{
		if (!Fits(S, Item)) { return false; }
		SectionItems(S)->Add(Item);
		++ItemsLooted;
		if (bAnnounce) { AddToast(FString::Printf(TEXT("+ %s  (%s)"), *Item.Name, Where), ToastColor(Item)); }
		return true;
	};
	auto PutRig = [&]() -> bool { return PutIn(EKestrelSection::Rig, TEXT("rig")) || PutIn(EKestrelSection::Pockets, TEXT("pocket")); };

	auto PutBackpack = [&]() -> bool
	{
		if (!Fits(EKestrelSection::Backpack, Item)) { return false; }
		Items.Add(Item);
		++ItemsLooted;
		if (bAnnounce) { AddToast(FString::Printf(TEXT("+ %s  %s"), *Item.Name, *KestrelLoot::FormatValue(Item.Value)), ToastColor(Item)); }
		return true;
	};

	switch (Store)
	{
	case EKestrelStore::Pockets: return PutIn(EKestrelSection::Pockets, TEXT("pocket"));
	case EKestrelStore::Secure:  return PutIn(EKestrelSection::Secure, TEXT("secure"));
	case EKestrelStore::Rig:
		if (PutRig()) { return true; }
		if (bAnnounce && Item.Size > 1) { AddToast(TEXT("Too big for the chest rig - backpack instead"), KWarnColor); }
		return PutBackpack();

	case EKestrelStore::Backpack:
		return PutBackpack() || PutRig();

	default:
	{
		// ammo, meds and keys prefer the rig for quick access
		const bool bQuick = Item.Kind == EKestrelItemKind::Ammo || Item.Kind == EKestrelItemKind::Medical || Item.Kind == EKestrelItemKind::Key;
		return bQuick ? (PutRig() || PutBackpack()) : (PutBackpack() || PutRig());
	}
	}
}

TArray<FKestrelItem> UKestrelInventoryComponent::GetAllCarried() const
{
	TArray<FKestrelItem> All;
	if (PrimaryWeapon.IsValid()) { All.Add(PrimaryWeapon); }
	if (Helmet.IsValid()) { All.Add(Helmet); }
	if (Armor.IsValid()) { All.Add(Armor); }
	All.Append(Rig);
	All.Append(Pockets);
	All.Append(Items);
	return All;
}

void UKestrelInventoryComponent::FinishRaid(bool bExtracted)
{
	if (RaidResult != 0) { return; }

	RaidResult = bExtracted ? 1 : 2;
	RaidEndTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
	FinalItems = GetAllCarried();
	FinalItems.Append(Secure);
	FinalValue = 0;
	for (const FKestrelItem& I : FinalItems) { FinalValue += I.Value; }
	OpenContainer.Reset();
	bBackpackOpen = false;
	ExtractCountdown = -1.0f;
	UpdateCursorMode();

	// write the result to the persistent profile (player only)
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (Pawn && Pawn->IsPlayerControlled())
	{
		if (UKestrelSaveGame* SaveGame = UKestrelSaveGame::LoadOrCreate())
		{
			SaveGame->TotalKills += Kills;
			if (bExtracted)
			{
				SaveGame->Stash.Append(FinalItems);
				SaveGame->TotalExtractedValue += FinalValue;
				++SaveGame->RaidsExtracted;
			}
			else
			{
				// the secure container comes home even when you die
				SaveGame->Stash.Append(Secure);
				++SaveGame->RaidsKIA;
			}
			SaveGame->Loadout.Reset();
			SaveGame->Save();
		}
	}
}

// ---------------------------------------------------------------- focus / tick

bool UKestrelInventoryComponent::GetView(FVector& OutLoc, FRotator& OutRot) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || !Pawn->GetController()) { return false; }
	Pawn->GetController()->GetPlayerViewPoint(OutLoc, OutRot);
	return true;
}

void UKestrelInventoryComponent::UpdateFocus()
{
	FocusActor.Reset();

	FVector Loc;
	FRotator Rot;
	if (!GetView(Loc, Rot)) { return; }

	FCollisionQueryParams Params(SCENE_QUERY_STAT(KestrelLootTrace), false, GetOwner());
	const FVector End = Loc + Rot.Vector() * InteractRange;

	// a thin sphere sweep makes small table items easier to target
	FHitResult Hit;
	if (GetWorld()->SweepSingleByChannel(Hit, Loc, End, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(7.0f), Params))
	{
		AActor* HitActor = Hit.GetActor();
		if (Cast<AKestrelLootContainer>(HitActor) || Cast<AKestrelLootPickup>(HitActor))
		{
			FocusActor = HitActor;
		}
	}
}

void UKestrelInventoryComponent::UpdateCursorMode()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC) { return; }

	const bool bWant = IsUIOpen() && RaidResult == 0;	// includes the full map
	if (bWant == bCursorMode) { return; }
	bCursorMode = bWant;

	PC->SetShowMouseCursor(bWant);
	if (bWant)
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(Mode);
		PC->SetIgnoreLookInput(true);

		int32 SX = 0, SY = 0;
		PC->GetViewportSize(SX, SY);
		PC->SetMouseLocation(SX / 2, SY / 2);
	}
	else
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->ResetIgnoreLookInput();
	}
}

void UKestrelInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// only the locally controlled player needs this
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || !Pawn->IsLocallyControlled() || !Pawn->IsPlayerControlled()) { return; }

	if (!IsUIOpen())
	{
		UpdateFocus();
	}

	// cracking a safe (hold F)
	if (bHoldingInteract)
	{
		AKestrelLootContainer* C = OpeningContainer.Get();
		if (!C || FocusActor.Get() != C)
		{
			bHoldingInteract = false;
			OpeningContainer.Reset();
		}
		else
		{
			C->OpenProgress += DeltaTime;
			if (C->OpenProgress >= C->GetOpenTime())
			{
				bHoldingInteract = false;
				OpeningContainer.Reset();
				OpenContainerNow(C);
			}
		}
	}

	// searching an open container: items reveal one by one while you stay close
	if (AKestrelLootContainer* Open = OpenContainer.Get())
	{
		FVector Loc;
		FRotator Rot;
		const bool bClose = GetView(Loc, Rot) && FVector::Dist(Loc, Open->GetActorLocation()) < InteractRange + 160.0f;
		if (!bClose)
		{
			OpenContainer.Reset();
		}
		else
		{
			const int32 Before = Open->RevealedCount;
			Open->TickReveal(DeltaTime);
			if (Open->RevealedCount > Before && Open->Items.IsValidIndex(Open->RevealedCount - 1))
			{
				const FKestrelItem& Found = Open->Items[Open->RevealedCount - 1];
				if (Found.Rarity >= EKestrelRarity::Legendary)
				{
					AddToast(FString::Printf(TEXT("%s FOUND: %s"), *KestrelLoot::RarityName(Found.Rarity).ToUpper(), *Found.Name), ToastColor(Found));
				}
			}
		}
	}

	UpdateCursorMode();

	for (int32 i = Toasts.Num() - 1; i >= 0; --i)
	{
		Toasts[i].TimeLeft -= DeltaTime;
		if (Toasts[i].TimeLeft <= 0.0f) { Toasts.RemoveAt(i); }
	}
}

// ---------------------------------------------------------------- input

void UKestrelInventoryComponent::OpenContainerNow(AKestrelLootContainer* C)
{
	if (!C) { return; }
	if (!C->bOpened) { ++ContainersSearched; }
	C->bOpened = true;
	C->EnsureGenerated();
	OpenContainer = C;
	bBackpackOpen = false;
	UpdateCursorMode();
}

void UKestrelInventoryComponent::InteractPressed()
{
	if (RaidResult != 0) { return; }

	// F while a container is open = take all
	if (OpenContainer.IsValid())
	{
		TakeAllFromContainer();
		return;
	}
	if (bBackpackOpen)
	{
		CloseUI();
		return;
	}

	AActor* Focus = FocusActor.Get();
	if (Cast<AKestrelLootPickup>(Focus))
	{
		PickupFocused(false);
		return;
	}

	if (AKestrelLootContainer* C = Cast<AKestrelLootContainer>(Focus))
	{
		if (C->bOpened || C->GetOpenTime() <= 0.0f)
		{
			OpenContainerNow(C);
		}
		else
		{
			OpeningContainer = C;
			bHoldingInteract = true;
		}
	}
}

void UKestrelInventoryComponent::InteractReleased()
{
	// releasing early pauses the cracking progress (it is kept on the safe)
	bHoldingInteract = false;
	OpeningContainer.Reset();
}

void UKestrelInventoryComponent::PickupFocused(bool bToRig)
{
	if (RaidResult != 0 || IsUIOpen()) { return; }

	AKestrelLootPickup* Pickup = Cast<AKestrelLootPickup>(FocusActor.Get());
	if (!Pickup || !Pickup->Item.IsValid()) { return; }

	if (!AddItem(Pickup->Item, true, bToRig ? EKestrelStore::Rig : EKestrelStore::Backpack))
	{
		AddToast(TEXT("No room - backpack and rig are full"), KWarnColor);
		return;
	}

	Pickup->Destroy();
	FocusActor.Reset();
}

void UKestrelInventoryComponent::ToggleBackpack()
{
	if (RaidResult != 0) { return; }
	if (OpenContainer.IsValid())
	{
		CloseUI();
		return;
	}
	bBackpackOpen = !bBackpackOpen;
	UpdateCursorMode();
}

void UKestrelInventoryComponent::CloseUI()
{
	OpenContainer.Reset();
	bBackpackOpen = false;
	UpdateCursorMode();
}

// ---------------------------------------------------------------- loot screen actions

void UKestrelInventoryComponent::TakeContainerItem(int32 Index, EKestrelStore Store)
{
	AKestrelLootContainer* Open = OpenContainer.Get();
	if (!Open || Index < 0 || Index >= Open->RevealedCount || !Open->Items.IsValidIndex(Index)) { return; }

	if (AddItem(Open->Items[Index], true, Store))
	{
		Open->Items.RemoveAt(Index);
		--Open->RevealedCount;
	}
	else
	{
		AddToast(TEXT("No room"), KWarnColor);
	}
}

void UKestrelInventoryComponent::TakeAllFromContainer()
{
	AKestrelLootContainer* Open = OpenContainer.Get();
	if (!Open) { return; }

	if (Open->RevealedCount == 0)
	{
		if (Open->Items.Num() > 0) { AddToast(TEXT("Still searching..."), FLinearColor(0.8f, 0.8f, 0.8f)); }
		return;
	}

	int32 Taken = 0;
	int32 i = 0;
	while (i < Open->RevealedCount && i < Open->Items.Num())
	{
		if (AddItem(Open->Items[i]))
		{
			Open->Items.RemoveAt(i);
			--Open->RevealedCount;
			++Taken;
		}
		else
		{
			++i;
		}
	}

	if (Taken == 0) { AddToast(TEXT("No room - backpack and rig are full"), KWarnColor); }
}

void UKestrelInventoryComponent::MoveBackpackToRig(int32 Index) { MoveItem(EKestrelSection::Backpack, Index, EKestrelSection::Rig); }
void UKestrelInventoryComponent::MoveRigToBackpack(int32 Index) { MoveItem(EKestrelSection::Rig, Index, EKestrelSection::Backpack); }
void UKestrelInventoryComponent::DropBackpackItem(int32 Index) { DropItem(EKestrelSection::Backpack, Index); }
void UKestrelInventoryComponent::DropRigItem(int32 Index) { DropItem(EKestrelSection::Rig, Index); }
void UKestrelInventoryComponent::UnequipSlot(int32 Slot) { MoveItem(EKestrelSection::Gear, Slot, EKestrelSection::Backpack); }

void UKestrelInventoryComponent::SpawnDroppedItem(const FKestrelItem& Item)
{
	FVector Loc;
	FRotator Rot;
	if (!GetView(Loc, Rot)) { return; }

	// drop it on the floor in front of the player
	FVector Spot = Loc + FRotator(0.0f, Rot.Yaw, 0.0f).Vector() * 70.0f;
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(KestrelDropTrace), false, GetOwner());
	if (GetWorld()->LineTraceSingleByChannel(Hit, Spot, Spot - FVector(0, 0, 400), ECC_Visibility, Params))
	{
		Spot = Hit.ImpactPoint;
	}

	const FTransform T(FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f), Spot);
	if (AKestrelLootPickup* P = GetWorld()->SpawnActorDeferred<AKestrelLootPickup>(AKestrelLootPickup::StaticClass(), T, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		P->Item = Item;
		P->FinishSpawning(T);
	}
	AddToast(FString::Printf(TEXT("Dropped %s"), *Item.Name), FLinearColor(0.7f, 0.7f, 0.7f));
}

void UKestrelInventoryComponent::AddMarker(const FVector& Where)
{
	if (Markers.Num() >= 3) { Markers.RemoveAt(0); }
	Markers.Add(Where);
}

void UKestrelInventoryComponent::RemoveMarkerNear(const FVector& Where, float Radius)
{
	for (int32 i = Markers.Num() - 1; i >= 0; --i)
	{
		if (FVector::Dist2D(Markers[i], Where) < Radius) { Markers.RemoveAt(i); }
	}
}

void UKestrelInventoryComponent::PingLook()
{
	FVector Loc;
	FRotator Rot;
	if (!GetView(Loc, Rot)) { return; }
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(KestrelPing), false, GetOwner());
	const FVector End = Loc + Rot.Vector() * 30000.0f;
	const FVector Spot = GetWorld()->LineTraceSingleByChannel(Hit, Loc, End, ECC_Visibility, Params) ? Hit.ImpactPoint : End;
	AddMarker(Spot);
	AddToast(TEXT("Location marked"), FLinearColor(1.0f, 0.85f, 0.3f));
}
