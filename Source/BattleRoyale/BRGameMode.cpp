#include "BRGameMode.h"
#include "BRMobileController.h"
#include "BRMatchState.h"
#include "EngineUtils.h"
#include "Engine/World.h"

ABRGameMode::ABRGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = true;
    DefaultPawnClass = nullptr;
    SpectatorClass = nullptr;
    bStartPlayersAsSpectators = true;
    HUDClass = ABRHUD::StaticClass();
    PlayerControllerClass = ABRMobileController::StaticClass();
    GameStateClass = ABRMatchState::StaticClass();
    Match = MakeUnique<kh::Game>();
}
void ABRGameMode::Join(ABRMobileController *Client, int32 MapIndex, int32 Suit, int32 Squad)
{
    if (Client->Slot >= 0)
        return;
    if (!Club.people.count(Client->Number) || !Club.people.at(Client->Number).online)
    {
        Client->ClientReady(-1, 0, 1);
        Client->ClientNote(TEXT("Profil bekleniyor"));
        return;
    }
    Squad = Club.people.at(Client->Number).squad;
    Suit = Club.people.at(Client->Number).style;
    if (Match->phase == kh::Phase::Final || Match->phase == kh::Phase::Lobby || Match->humans == 0)
    {
        for (TActorIterator<ABRMobileController> it(GetWorld()); it; ++it)
        {
            if (it->Slot >= 0)
            {
                if (Club.people.count(it->Number))
                    Club.people.at(it->Number).playing = false;
                it->Slot = -1;
                it->ClientReady(-1, 0, 0);
            }
        }
        Match->start(MapIndex == 1, GetTypeHash(FGuid::NewGuid()));
        Carry = 0;
        StepNumber = 0;
    }
    const int32 team = Squad >= 1 && Squad <= 25 ? Squad : -1;
    int32 members = 0;
    for (const auto &p : Match->roster)
        if (p.team == team)
            ++members;
    const int32 index = members >= 4 ? -1 : Match->connect(Suit, team);
    Client->Slot = index;
    if (index >= 0)
    {
        auto &record = Club.people.at(Client->Number);
        record.playing = true;
        record.cancel();
        Club.revoke(Client->Number);
    }
    Client->ClientReady(index, Match->map.id, members >= 4 ? 2 : index < 0 ? 1 : 0);
    SyncDirectory();
}
void ABRGameMode::UpdateLineups(ABRMobileController *omit)
{
    for (TActorIterator<ABRMobileController> pc(GetWorld()); pc; ++pc)
    {
        if (*pc == omit || pc->Slot >= 0)
            continue;
        int32 pack = 0;
        if (pc->LobbyGroup > 0)
        {
            for (TActorIterator<ABRMobileController> mate(GetWorld()); mate; ++mate)
            {
                if (*mate != omit && *mate != *pc && mate->LobbyGroup == pc->LobbyGroup && pack < 256)
                    pack = pack * 16 + 1 + mate->LobbySuit;
            }
        }
        pc->ClientLineup(pack);
    }
}
void ABRGameMode::Logout(AController *Exiting)
{
    if (auto *pc = Cast<ABRMobileController>(Exiting))
    {
        Match->disconnect(pc->Slot);
        Club.logout(pc->Number);
        pc->Number = 0;
        pc->LobbyGroup = 0;
        SyncDirectory();
    }
    Super::Logout(Exiting);
}
void ABRGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (GetWorld()->GetTimeSeconds() >= NextExpiry)
    {
        NextExpiry = GetWorld()->GetTimeSeconds() + 1.;
        if (Club.expire(GetWorld()->GetTimeSeconds()))
            SyncDirectory();
    }
    if (Match->phase == kh::Phase::Lobby || !Match->humans)
        return;
    Carry += FMath::Min(.25f, DeltaSeconds);
    bool send = false;
    while (Carry >= 1. / 30)
    {
        Carry -= 1. / 30;
        Match->step(1. / 30);
        if (++StepNumber % 3 == 0)
            send = true;
    }
    if (!send)
        return;
    if (auto *gs = GetGameState<ABRMatchState>())
        gs->SetMatchStatus(static_cast<EBRPhase>(Match->phase), Match->living);
    for (TActorIterator<ABRMobileController> it(GetWorld()); it; ++it)
        if (it->Slot >= 0 && !it->IsLocalController())
            it->BroadcastFrame(*Match);
}
