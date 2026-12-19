#include "KHLobby.h"
#include "BRGameMode.h"
#include "BRMobileController.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"

namespace
{
const TCHAR *BookSlot = TEXT("KHFriends01");
FString CleanLobbyText(const FString &input, int32 limit)
{
    FString clipped = input.Left(limit);
    for (int i = 0; i < clipped.Len(); ++i)
        if (clipped[i] < 32 || clipped[i] == 127)
            clipped[i] = TEXT(' ');
    return clipped.TrimStartAndEnd();
}
} // namespace
void ABRGameMode::OpenBook()
{
    if (Book)
        return;
    Book = Cast<UKHBook>(UGameplayStatics::LoadGameFromSlot(BookSlot, 0));
    if (!Book)
    {
        Book = NewObject<UKHBook>(this);
        Book->Host = FGuid::NewGuid();
    }
    for (const auto &entry : Book->Profiles)
    {
        auto &user = Club.people[entry.Key];
        user.presence = kh::Presence(FMath::Clamp(entry.Value.Availability, 0, 2));
        for (auto id : entry.Value.Contacts)
            if (Book->Profiles.Contains(id))
                user.friends.insert(id);
        for (auto id : entry.Value.Pending)
            if (Book->Profiles.Contains(id))
                user.inbound.insert(id);
    }
}
void ABRGameMode::WriteBook()
{
    for (auto &entry : Book->Profiles)
    {
        const auto &person = Club.people.at(entry.Key);
        auto &profile = entry.Value;
        profile.Contacts.Reset();
        profile.Pending.Reset();
        profile.Availability = int32(person.presence);
        for (int id : person.friends)
            profile.Contacts.Add(id);
        for (int id : person.inbound)
            profile.Pending.Add(id);
    }
    if (!UGameplayStatics::SaveGameToSlot(Book, BookSlot, 0))
        UE_LOG(LogTemp, Warning, TEXT("Kül Hattı: local directory could not be saved"));
}
void ABRGameMode::Greet(ABRMobileController *pc)
{
    OpenBook();
    pc->ClientHost(Book->Host);
}
void ABRGameMode::RegisterMember(ABRMobileController *pc, FGuid key, const FString &alias, int32 suit)
{
    if (!key.IsValid() || pc->Number || !Book)
        return;
    int32 id = 0;
    for (const auto &entry : Book->Profiles)
        if (entry.Value.LocalKey == key)
        {
            id = entry.Key;
            break;
        }
    if (!id)
    {
        if (Book->Profiles.Num() >= 2000)
        {
            pc->ClientNote(TEXT("Oda kayıt sınırı doldu"));
            return;
        }
        do
        {
            id = FMath::RandRange(100000, 999999);
        } while (Book->Profiles.Contains(id));
        auto &profile = Book->Profiles.Add(id);
        profile.LocalKey = key;
        profile.Alias = CleanLobbyText(alias, 16);
        if (profile.Alias.IsEmpty())
            profile.Alias = FString::Printf(TEXT("İzci %04d"), id % 10000);
    }
    if (!Club.login(id, suit))
    {
        pc->ClientNote(TEXT("Bu profil odada açık"));
        return;
    }
    pc->Number = id;
    WriteBook();
    SyncDirectory();
}
void ABRGameMode::SyncDirectory()
{
    if (!Book)
        return;
    for (TActorIterator<ABRMobileController> it(GetWorld()); it; ++it)
    {
        int32 me = it->Number;
        if (!me || !Club.people.count(me))
            continue;
        const auto &viewer = Club.people.at(me);
        it->LobbyGroup = viewer.squad;
        it->LobbySuit = viewer.style;
        if (it->Slot >= 0)
            continue;
        TArray<FKHDirectoryRow> rows;
        for (const auto &pair : Club.people)
        {
            int32 id = pair.first;
            const auto &peer = pair.second;
            if (id == me)
                continue;
            const bool linked = viewer.friends.count(id) > 0, incoming = viewer.inbound.count(id) > 0;
            if (!peer.visible() && !linked && !incoming)
                continue;
            FKHDirectoryRow r;
            r.Number = id;
            r.Alias = Book->Profiles.FindChecked(id).Alias;
            if (peer.visible())
            {
                r.Outfit = peer.style;
                r.Squad = peer.squad;
                r.Availability = peer.playing ? 3 : peer.presence == kh::Presence::Busy ? 2 : 1;
            }
            r.Linked = linked;
            r.Incoming = incoming;
            r.Sent = peer.inbound.count(me) > 0;
            r.Invitation = viewer.inviter == id;
            rows.Add(r);
        }
        rows.Sort([](const FKHDirectoryRow &a, const FKHDirectoryRow &b) {
            if (a.Invitation != b.Invitation)
                return a.Invitation;
            if (a.Incoming != b.Incoming)
                return a.Incoming;
            if (bool(a.Availability) != bool(b.Availability))
                return a.Availability != 0;
            return a.Number < b.Number;
        });
        it->ClientPeople(me, Book->Profiles.FindChecked(me).Alias, viewer.squad, int32(viewer.presence), rows);
    }
    UpdateLineups();
}
void ABRGameMode::Social(ABRMobileController *pc, kh::SocialOp op, int32 peer, int32 value, const FString &body)
{
    using O = kh::SocialOp;
    using F = kh::Feedback;
    int32 me = pc->Number;
    if (!Book || !me || pc->Slot >= 0 || body.Len() > 120)
        return;
    double now = GetWorld()->GetTimeSeconds();
    if (now - pc->LastSocial < .12)
    {
        pc->ClientNote(TEXT("Biraz bekle"));
        return;
    }
    pc->LastSocial = now;
    FString clean = CleanLobbyText(body, op == O::Rename ? 16 : 120);
    if ((op == O::Rename || op == O::Message) && clean.IsEmpty())
    {
        pc->ClientNote(TEXT("Metin boş"));
        return;
    }
    auto result = Club.act(me, op, peer, now, value);
    if (result != F::Ok)
    {
        const TCHAR *errors[] = {TEXT(""),
                                 TEXT("Oyuncu bulunamadı"),
                                 TEXT("İşleme izin verilmedi"),
                                 TEXT("Bu istek zaten var"),
                                 TEXT("Oyuncu müsait değil"),
                                 TEXT("Yer kalmadı"),
                                 TEXT("Davetin süresi doldu"),
                                 TEXT("Geçersiz seçim"),
                                 TEXT("Biraz bekle")};
        pc->ClientNote(errors[int(result)]);
        return;
    }
    if (op == O::Message)
    {
        for (TActorIterator<ABRMobileController> it(GetWorld()); it; ++it)
            if (it->Number == peer)
            {
                it->ClientChat(me, Book->Profiles.FindChecked(me).Alias, true, clean);
                pc->ClientChat(peer, Book->Profiles.FindChecked(peer).Alias, false, clean);
                return;
            }
        pc->ClientNote(TEXT("Oyuncu ayrıldı"));
        return;
    }
    if (op == O::Rename)
        Book->Profiles.FindChecked(me).Alias = clean;
    if (op == O::Rename || op == O::Status || op == O::Accept || op == O::Request || op == O::Remove ||
        op == O::Decline)
        WriteBook();
    if (op == O::Invite || op == O::Request)
    {
        for (TActorIterator<ABRMobileController> it(GetWorld()); it; ++it)
            if (it->Number == peer)
                it->ClientNote(Book->Profiles.FindChecked(me).Alias + (op == O::Invite
                                                                           ? TEXT(" seni ekibe çağırdı")
                                                                           : TEXT(" arkadaşlık isteği gönderdi")));
    }
    pc->ClientNote(op == O::Invite    ? TEXT("Davet gönderildi • 45 sn")
                   : op == O::Request ? TEXT("İstek gönderildi")
                   : op == O::Join    ? TEXT("Ekibe katıldın")
                                      : TEXT(""));
    SyncDirectory();
}
void ABRMobileController::ServerGreet_Implementation()
{
    if (auto *gm = GetWorld()->GetAuthGameMode<ABRGameMode>())
        gm->Greet(this);
}
void ABRMobileController::ClientHost_Implementation(FGuid host)
{
    const FString tag = TEXT("Local_") + host.ToString(EGuidFormats::Digits);
    FString value;
    FGuid localKey;
    if (!GConfig->GetString(TEXT("Coast"), *tag, value, GGameUserSettingsIni) || !FGuid::Parse(value, localKey) ||
        !localKey.IsValid())
    {
        localKey = FGuid::NewGuid();
        GConfig->SetString(TEXT("Coast"), *tag, *localKey.ToString(), GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
    }
    ServerProfile(localKey, Nick, Style);
}
void ABRMobileController::ServerProfile_Implementation(FGuid key, const FString &alias, int32 outfit)
{
    if (auto *gm = GetWorld()->GetAuthGameMode<ABRGameMode>())
        gm->RegisterMember(this, key, alias, outfit);
}
void ABRMobileController::ClientPeople_Implementation(int32 selfId, const FString &alias, int32 squad, int32 mode,
                                                      const TArray<FKHDirectoryRow> &rows)
{
    Number = selfId;
    Group = squad;
    Presence = mode;
    People = rows;
    if (Nick != alias)
    {
        Nick = alias;
        GConfig->SetString(TEXT("Coast"), TEXT("Nick"), *Nick, GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
    }
    if (ChatPeer &&
        !People.ContainsByPredicate([this](const auto &row) { return row.Number == ChatPeer && row.Linked; }))
    {
        ChatPeer = 0;
        EditMode = 0;
    }
}
void ABRMobileController::ServerSocial_Implementation(uint8 action, int32 peer, int32 value, const FString &body)
{
    if (action <= uint8(kh::SocialOp::Refresh))
        if (auto *gm = GetWorld()->GetAuthGameMode<ABRGameMode>())
            gm->Social(this, kh::SocialOp(action), peer, value, body);
}
void ABRMobileController::ClientNote_Implementation(const FString &message)
{
    Status = message;
}
void ABRMobileController::ClientChat_Implementation(int32 peer, const FString &alias, bool incoming,
                                                    const FString &body)
{
    if (Chats.Num() >= 80)
        Chats.RemoveAt(0);
    Chats.Add(FKHChatLine{peer, incoming, body});
    if (incoming && ChatPeer != peer)
    {
        Unread.Add(peer);
        Status = alias + TEXT(" mesaj gönderdi");
    }
    if (!incoming && peer == ChatPeer)
    {
        Typed.Reset();
        Status.Reset();
    }
}

// Landscape keyboard keeps the match viewport and all controls in place.
void ABRMobileController::SocialTap(int32 key)
{
    using O = kh::SocialOp;
    const auto send = [this](O op, int32 id = 0, int32 value = 0, FString body = FString()) {
        ServerSocial(uint8(op), id, value, body);
    };
    if (key == 200)
    {
        Panel = 5;
        EditMode = ChatPeer = PeoplePage = RemovePeer = 0;
        Status.Reset();
        Filter.Reset();
        PeopleTab = People.ContainsByPredicate([](const auto &p) { return p.Incoming || p.Invitation; }) ? 2
                    : People.ContainsByPredicate([](const auto &p) { return p.Linked; })                 ? 0
                                                                                                         : 1;
        return;
    }
    if (Panel != 5)
        return;
    if (key >= 1000)
    {
        TCHAR c = TCHAR(key - 1000);
        if (LowerCase)
            c = c == TEXT('İ') ? TEXT('i') : c == TEXT('I') ? TEXT('ı') : FChar::ToLower(c);
        int limit = EditMode == 1 ? 16 : EditMode == 2 ? 20 : 60;
        if (Typed.Len() < limit)
            Typed.AppendChar(c);
        return;
    }
    if (key >= 300 && key < 340)
    {
        int row = (key - 300) / 10;
        if (!VisibleNumbers.IsValidIndex(row))
            return;
        int32 id = VisibleNumbers[row];
        const auto *r = People.FindByPredicate([id](const auto &a) { return a.Number == id; });
        if (!r)
            return;
        switch (key % 10)
        {
        case 0:
            send(O::Request, id);
            break;
        case 1:
            send(O::Accept, id);
            break;
        case 2:
            send(O::Decline, id);
            break;
        case 3:
            send(O::Invite, id);
            break;
        case 4:
            send(O::Join, id);
            break;
        case 5:
            send(O::Ignore, id);
            break;
        case 6:
            if (r->Linked)
            {
                EditMode = 3;
                ChatPeer = id;
                ChatName = r->Alias;
                Typed.Reset();
                Unread.Remove(id);
                Status.Reset();
            }
            break;
        case 7:
            if (RemovePeer == id)
            {
                send(O::Remove, id);
                RemovePeer = 0;
            }
            else
            {
                RemovePeer = id;
                Status = TEXT("Silmek için aynı düğmeye tekrar bas");
            }
            break;
        }
        return;
    }
    if (key >= 201 && key <= 204)
    {
        PeopleTab = key - 201;
        PeoplePage = RemovePeer = 0;
        Status.Reset();
        Filter.Reset();
        return;
    }
    switch (key)
    {
    case 205:
        send(O::Status, 0, (Presence + 1) % 3);
        break;
    case 206:
        EditMode = 1;
        Typed.Reset();
        Status.Reset();
        break;
    case 207:
        EditMode = 2;
        Typed = Filter;
        Status.Reset();
        break;
    case 208:
        Filter.Reset();
        PeoplePage = 0;
        break;
    case 209:
        PeoplePage = FMath::Max(0, PeoplePage - 1);
        break;
    case 210:
        ++PeoplePage;
        break;
    case 211:
        if (Typed.Len())
            Typed.LeftChopInline(1);
        break;
    case 212:
        if (EditMode == 1 && !Typed.TrimStartAndEnd().IsEmpty())
        {
            send(O::Rename, 0, 0, Typed);
            EditMode = 0;
        }
        else if (EditMode == 2)
        {
            Filter = Typed.TrimStartAndEnd();
            PeoplePage = 0;
            EditMode = 0;
        }
        else if (EditMode == 3 && !Typed.TrimStartAndEnd().IsEmpty())
            send(O::Message, ChatPeer, 0, Typed);
        break;
    case 213:
        LowerCase = !LowerCase;
        break;
    case 214:
        EditMode = 0;
        ChatPeer = 0;
        Typed.Reset();
        Status.Reset();
        break;
    case 215:
        Typed.Reset();
        break;
    default:
        break;
    }
}
