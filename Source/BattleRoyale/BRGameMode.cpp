#include "BRGameMode.h"
#include "BRCharacter.h"
#include "BRMobileController.h"
#include "BRFieldItem.h"
#include "BRHealthComponent.h"
#include "BRHUD.h"
#include "BRMatchState.h"
#include "BRRules.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ABRGameMode::ABRGameMode()
{
    DefaultPawnClass=ABRCharacter::StaticClass();
    PlayerControllerClass=ABRMobileController::StaticClass();
    GameStateClass=ABRMatchState::StaticClass();
    HUDClass=ABRHUD::StaticClass();
}
void ABRGameMode::StartPlay()
{
    Super::StartPlay();
    for (TActorIterator<APlayerStart> It(GetWorld());It;++It) Starts.Add(It->GetActorLocation());
    BotCount=FMath::Clamp(UGameplayStatics::GetIntOption(OptionsString,TEXT("Bots"),12),0,32);
    GetWorldTimerManager().SetTimer(RoundTick,this,&ABRGameMode::UpdateRound,1.f,true);
}
void ABRGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
    auto* S=GetGameState<ABRMatchState>();
    if (S && (S->Phase==EBRPhase::Playing || S->Phase==EBRPhase::Finished))
        return;
    Super::HandleStartingNewPlayer_Implementation(NewPlayer);
}
void ABRGameMode::Logout(AController* Exiting)
{
    if (auto* C=Cast<ABRCharacter>(Exiting->GetPawn()))
    {
        if (C->Ride) C->Ride->Leave(true);
        C->bOut=true;
    }
    Super::Logout(Exiting);
}
void ABRGameMode::RequestStart()
{
    auto* S=GetGameState<ABRMatchState>();
    if (!S || S->Phase!=EBRPhase::Lobby || Starts.IsEmpty()) return;
    S->PlayTime=S->GetServerWorldTimeSeconds()+Northshore::WarmupSeconds;
    S->WinnerName.Reset();
    S->SetMatchStatus(EBRPhase::Warmup,0);
}
void ABRGameMode::EmitNoise(const ABRCharacter* Source,bool bShot)
{
    for (TActorIterator<ABRMobileController> It(GetWorld());It;++It)
    {
        auto* Listener=Cast<ABRCharacter>(It->GetPawn());
        if (!Listener || Listener==Source || Listener->bOut) continue;
        const FVector Delta=Source->GetActorLocation()-Listener->GetActorLocation();
        if (Northshore::CanHear(bShot,Delta.Size()))
            It->ClientCue(Delta.Rotation().Yaw,bShot);
    }
}
void ABRGameMode::Deploy(ABRMatchState* S)
{
    Starts.Sort([](const FVector& A,const FVector& B){return A.SizeSquared2D()<B.SizeSquared2D();});
    const int32 Shift=FMath::RandRange(0,Starts.Num()-1);
    int32 Count=0;
    auto Drop=[&](ABRCharacter* C)
    {
        FVector Base=Starts[(Count+Shift)%Starts.Num()];
        // Separate arrivals when more players than launch sites are connected.
        Base.X+=380*(Count/Starts.Num());
        C->DropAt(Base);
        ++Count;
    };
    for (TActorIterator<ABRCharacter> It(GetWorld());It;++It)
        if (!It->bComputer && It->GetController()) Drop(*It);
    const int32 Fill=FMath::Min(BotCount,100-Count);
    for (int32 I=0; I<Fill; ++I)
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        ABRCharacter* Bot=GetWorld()->SpawnActor<ABRCharacter>(ABRCharacter::StaticClass(),
            Starts[(Count+Shift)%Starts.Num()],FRotator::ZeroRotator,Params);
        if (Bot)
        {
            Bot->bComputer=true;
            Bot->Look=I%8;
            Drop(Bot);
        }
    }
    S->PlayTime=S->GetServerWorldTimeSeconds();
    S->SetMatchStatus(EBRPhase::Playing,Count);
}
void ABRGameMode::ToLobby(ABRMatchState* S)
{
    S->SetMatchStatus(EBRPhase::Lobby,0);
    for (TActorIterator<ABRFieldItem> It(GetWorld());It;++It) It->ResetItem();
    int32 Index=0;
    for (TActorIterator<ABRCharacter> It(GetWorld());It;++It)
    {
        if (It->bComputer) It->Destroy();
        else if (It->GetController()) It->ResetRound(Starts[Index++%Starts.Num()]);
    }
    for (TActorIterator<ABRMobileController> It(GetWorld());It;++It)
    {
        if (!It->GetPawn())
        {
            RestartPlayer(*It);
        }
    }
}
void ABRGameMode::UpdateRound()
{
    auto* S=GetGameState<ABRMatchState>();
    if (!S || Starts.IsEmpty()) return;
    const float Now=S->GetServerWorldTimeSeconds();
    if (S->Phase==EBRPhase::Finished && Now>=S->ReturnTime) ToLobby(S);
    if (S->Phase==EBRPhase::Warmup && Now>=S->PlayTime) Deploy(S);
    if (S->Phase!=EBRPhase::Playing) return;
    const float Elapsed=Now-S->PlayTime;
    const float Radius=Northshore::Radius(Elapsed);
    int32 Alive=0;
    ABRCharacter* Last=nullptr;
    for (TActorIterator<ABRCharacter> It(GetWorld());It;++It)
    {
        ABRCharacter* C=*It;
        if (C->bOut || (!C->bComputer && !C->GetController())) continue;
        const FVector P=C->GetActorLocation();
        if (P.Size2D()>Radius || P.Z < -60 || Elapsed>=Northshore::RoundSeconds)
            C->HealthComponent->ApplyHealthDelta(-Northshore::ZoneDamage(Elapsed));
        else if (Now<C->BoostEnd) C->HealthComponent->ApplyHealthDelta(2);
        if (!C->bOut) { Last=C; ++Alive; }
    }
    if (Alive!=S->AlivePlayers) S->SetMatchStatus(EBRPhase::Playing,Alive);
    if (Alive<=1)
    {
        S->WinnerName=Last ? (Last->GetPlayerState() ? Last->GetPlayerState()->GetPlayerName() : TEXT("BOT")) : TEXT("BERABERE");
        S->ReturnTime=Now+9;
        S->SetMatchStatus(EBRPhase::Finished,Alive);
    }
}
