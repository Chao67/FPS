// Home screen game mode.

#include "KestrelHomeGameMode.h"
#include "KestrelHomeHUD.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraActor.h"
#include "Kismet/GameplayStatics.h"

AKestrelHomeGameMode::AKestrelHomeGameMode()
{
	DefaultPawnClass = nullptr;
	HUDClass = AKestrelHomeHUD::StaticClass();
}

void AKestrelHomeGameMode::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC) { return; }

	// look through the camera tagged "HomeCamera"
	TArray<AActor*> Cams;
	UGameplayStatics::GetAllActorsOfClassWithTag(this, ACameraActor::StaticClass(), FName("HomeCamera"), Cams);
	if (Cams.Num() > 0)
	{
		PC->SetViewTarget(Cams[0]);
	}

	PC->SetShowMouseCursor(true);
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	PC->SetInputMode(Mode);
}
