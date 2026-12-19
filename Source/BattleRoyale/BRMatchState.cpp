#include "BRMatchState.h"
#include "Net/UnrealNetwork.h"
void ABRMatchState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
 Super::GetLifetimeReplicatedProps(OutLifetimeProps);
 DOREPLIFETIME(ABRMatchState, Phase);
 DOREPLIFETIME(ABRMatchState, AlivePlayers);
}
void ABRMatchState::SetMatchStatus(EBRPhase NewPhase, int32 NewAliveCount)
{
 if (!HasAuthority()) return;
 Phase = NewPhase;
 AlivePlayers = FMath::Max(0, NewAliveCount);
 ForceNetUpdate();
}