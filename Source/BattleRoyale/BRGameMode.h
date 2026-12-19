#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "KHSim.h"
#include "BRGameMode.generated.h"

class ABRMobileController;

UCLASS()
class BATTLEROYALE_API ABRGameMode : public AGameModeBase
{
    GENERATED_BODY()
    double Carry = 0;
    int32 StepNumber = 0;

  public:
    ABRGameMode();
    TUniquePtr<kh::Game> Match;
    void UpdateLineups(ABRMobileController *Omit = nullptr);
    void Join(ABRMobileController *Client, int32 MapIndex, int32 Suit, int32 Squad);
    virtual void Tick(float DeltaSeconds) override;
    virtual void Logout(AController *Exiting) override;
};
