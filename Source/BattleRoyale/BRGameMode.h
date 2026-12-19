#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "KHSim.h"
#include "KHSocial.h"
#include "KHLobby.h"
#include "BRGameMode.generated.h"

class ABRMobileController;

UCLASS()
class BATTLEROYALE_API ABRGameMode : public AGameModeBase
{
    GENERATED_BODY()
    UPROPERTY(Transient)
    TObjectPtr<UKHBook> Book;
    void OpenBook();
    void WriteBook();
    double NextExpiry = 0;
    double Carry = 0;
    int32 StepNumber = 0;

  public:
    ABRGameMode();
    kh::Directory Club;
    void Greet(ABRMobileController *PC);
    void RegisterMember(ABRMobileController *PC, FGuid LocalKey, const FString &Alias, int32 Outfit);
    void Social(ABRMobileController *PC, kh::SocialOp Op, int32 Peer, int32 Value, const FString &Body);
    void SyncDirectory();
    TUniquePtr<kh::Game> Match;
    void UpdateLineups(ABRMobileController *Omit = nullptr);
    void Join(ABRMobileController *Client, int32 MapIndex, int32 Suit, int32 Squad);
    virtual void Tick(float DeltaSeconds) override;
    virtual void Logout(AController *Exiting) override;
};
