#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "BRMatchState.generated.h"

UENUM(BlueprintType)
enum class EBRPhase : uint8 { Lobby, Warmup, Playing, Finished };

UCLASS()
class BATTLEROYALE_API ABRMatchState : public AGameStateBase
{
 GENERATED_BODY()
public:
 UPROPERTY(Replicated, BlueprintReadOnly) EBRPhase Phase = EBRPhase::Lobby;
 UPROPERTY(Replicated, BlueprintReadOnly) int32 AlivePlayers = 0;
 UPROPERTY(Replicated, BlueprintReadOnly) float PlayTime = 0;
 UPROPERTY(Replicated, BlueprintReadOnly) float ReturnTime = 0;
 UPROPERTY(Replicated, BlueprintReadOnly) FString WinnerName;
 virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
 UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly) void SetMatchStatus(EBRPhase NewPhase, int32 NewAliveCount);
};