#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "BRGameMode.generated.h"

class ABRCharacter;
class ABRMatchState;
UCLASS()
class BATTLEROYALE_API ABRGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ABRGameMode();
    virtual void StartPlay() override;
    virtual void Logout(AController* Exiting) override;
    virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;
    void RequestStart();
    void EmitNoise(const ABRCharacter* Source, bool bShot);
private:
    void UpdateRound();
    void Deploy(ABRMatchState* State);
    void ToLobby(ABRMatchState* State);
    FTimerHandle RoundTick;
    int32 BotCount=12;
    TArray<FVector> Starts;
};
