// Makes a raider bot walk to nearby containers / loose items, search them and carry the loot.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KestrelBotLooterComponent.generated.h"

class AKestrelLootContainer;

UCLASS(ClassGroup=(Kestrel), meta=(BlueprintSpawnableComponent))
class FPS_API UKestrelBotLooterComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UKestrelBotLooterComponent();

	/** Only active when true (raiders loot, guards stay on patrol). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Looting")
	bool bLootingEnabled = false;

	/** How far the bot will look for loot (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Looting")
	float SearchRadius = 3500.0f;

	/** Seconds the bot spends per item when searching. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Looting")
	float SecondsPerItem = 1.2f;

	/** What the bot is doing, for debugging / HUD. */
	FString GetStatus() const;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	enum class EState : uint8 { Idle, Moving, Looting, Cooldown };

	AActor* FindTarget() const;
	void FinishLooting();
	bool IsBusyFighting() const;

	EState State = EState::Idle;
	TWeakObjectPtr<AActor> Target;
	float StateTime = 0.0f;
	float LootDuration = 0.0f;
	float RepathTimer = 0.0f;
	TSet<TWeakObjectPtr<AActor>> Ignored;

	/** Targets currently claimed by any bot, so two bots do not go for the same crate. */
	static TSet<TWeakObjectPtr<AActor>> Claimed;
};
