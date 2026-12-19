#include "BRMobileController.h"
#include "BRGameMode.h"
#include "BRField.h"
#include "KHWire.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "InputCoreTypes.h"

namespace keys
{
enum Code
{
    Look = 40,
    StickPad,
    Fire,
    Run,
    Aim,
    Map,
    Pack,
    Options,
    Close,
    Marker,
    Play,
    Costume,
    Level,
    Squad,
    Gyro,
    Sound,
    Fpp,
    MirrorMap,
    MirrorTeam,
    Slow,
    Fast,
    Return,
    Host,
    Address,
    Join,
    Erase,
    Less,
    More,
    FineAim,
    Calibrate,
    Axis,
    Invert,
    Layout,
    DragMap,
    DragTeam,
    ResetHud,
    Settings
};
static constexpr int weapon = 80, scope = 90, digit = 110;
} // namespace keys
ABRMobileController::ABRMobileController()
{
    bAutoManageActiveCameraTarget = false;
}
void ABRMobileController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController())
        return;
    bShowMouseCursor = true;
    bEnableTouchEvents = true;
    SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
    ViewCam = GetWorld()->SpawnActor<ACameraActor>();
    ViewCam->GetCameraComponent()->bConstrainAspectRatio = false;
    ViewCam->GetCameraComponent()->PostProcessSettings.bOverride_AutoExposureMinBrightness = true;
    ViewCam->GetCameraComponent()->PostProcessSettings.bOverride_AutoExposureMaxBrightness = true;
    ViewCam->GetCameraComponent()->PostProcessSettings.AutoExposureMinBrightness = 1;
    ViewCam->GetCameraComponent()->PostProcessSettings.AutoExposureMaxBrightness = 1;
    SetViewTarget(ViewCam);
    Field = GetWorld()->SpawnActor<ABRField>();
    Local = MakeUnique<kh::Game>();
    GConfig->GetBool(TEXT("Coast"), TEXT("Motion"), UseGyro, GGameUserSettingsIni);
    GConfig->GetBool(TEXT("Coast"), TEXT("Sound"), SoundOn, GGameUserSettingsIni);
    GConfig->GetBool(TEXT("Coast"), TEXT("FPP"), FirstPerson, GGameUserSettingsIni);
    GConfig->GetInt(TEXT("Coast"), TEXT("Suit"), Style, GGameUserSettingsIni);
    Style = FMath::Clamp(Style, 0, 3);
    GConfig->GetInt(TEXT("Coast"), TEXT("Radar"), MapSide, GGameUserSettingsIni);
    GConfig->GetInt(TEXT("Coast"), TEXT("Team"), TeamSide, GGameUserSettingsIni);
    GConfig->GetFloat(TEXT("Coast"), TEXT("Touch"), Sensitivity, GGameUserSettingsIni);
    GConfig->GetFloat(TEXT("Coast"), TEXT("Gyro"), GyroScale, GGameUserSettingsIni);
    GConfig->GetString(TEXT("Coast"), TEXT("Nick"), Nick, GGameUserSettingsIni);
    GConfig->GetBool(TEXT("Coast"), TEXT("SwapAxis"), SwapAxis, GGameUserSettingsIni);
    GConfig->GetBool(TEXT("Coast"), TEXT("InvertAim"), InvertAim, GGameUserSettingsIni);
    GConfig->GetBool(TEXT("Coast"), TEXT("DragLayout"), DragLayout, GGameUserSettingsIni);
    GConfig->GetFloat(TEXT("Coast"), TEXT("RadarX"), RadarX, GGameUserSettingsIni);
    GConfig->GetFloat(TEXT("Coast"), TEXT("RadarY"), RadarY, GGameUserSettingsIni);
    GConfig->GetFloat(TEXT("Coast"), TEXT("RosterX"), RosterX, GGameUserSettingsIni);
    GConfig->GetFloat(TEXT("Coast"), TEXT("RosterY"), RosterY, GGameUserSettingsIni);
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 5; j++)
            GConfig->GetFloat(TEXT("Coast"), *FString::Printf(TEXT("Aim%d_%d"), i, j), OpticScale[i][j],
                              GGameUserSettingsIni);
    ServerGreet();
}
kh::Game *ABRMobileController::State() const
{
    if (Slot < 0)
        return nullptr;
    if (auto *gm = GetWorld()->GetAuthGameMode<ABRGameMode>())
        return gm->Match.Get();
    return Local.Get();
}
void ABRMobileController::ServerLobby_Implementation(int32 squad, int32 suit)
{
    if (Slot >= 0)
        return;
    if (auto *gm = GetWorld()->GetAuthGameMode<ABRGameMode>())
    {
        if (gm->Club.team(Number, squad, suit) != kh::Feedback::Ok)
            ClientNote(TEXT("Ekip dolu veya seçim geçersiz"));
        gm->SyncDirectory();
    }
}
void ABRMobileController::ClientLineup_Implementation(int32 pack)
{
    Visitors = pack;
}
void ABRMobileController::ServerJoin_Implementation(int32 map, int32 suit, int32 squad)
{
    if (auto *gm = GetWorld()->GetAuthGameMode<ABRGameMode>())
        gm->Join(this, map, suit, squad);
}
void ABRMobileController::ServerReturn_Implementation()
{
    if (auto *g = State())
        g->disconnect(Slot);
    Slot = -1;
    ClientReady(-1, 0, 0);
    if (auto *gm = GetWorld()->GetAuthGameMode<ABRGameMode>())
        if (gm->Club.people.count(Number))
            gm->Club.people.at(Number).playing = false;
    ServerLobby_Implementation(LobbyGroup, LobbySuit);
}
void ABRMobileController::ClientReady_Implementation(int32 id, int32 map, int32 result)
{
    PendingJoin = false;
    Slot = id;
    Panel = 0;
    Ads = false;
    YawRad = 0;
    PitchRad = 0;
    Previous = kh::Mode::Out;
    Status = result == 2 ? TEXT("Ekip dolu") : result ? TEXT("Uçuş başladı veya maç dolu") : TEXT("");
    if (id >= 0)
    {
        Region = map;
        if (!HasAuthority() && Local)
        {
            Local->start(map);
            Local->phase = kh::Phase::Lobby;
        }
    }
}
void ABRMobileController::ServerControls_Implementation(float f, float s, float y, float e, uint8 flags)
{
    if (auto *g = State())
        g->steer(Slot, {f, s, y, e, bool(flags & 1), bool(flags & 2), bool(flags & 4)});
}
void ABRMobileController::ServerDo_Implementation(uint8 op, int32 value, float x, float y)
{
    if (op > uint8(kh::Operation::Slide))
        return;
    if (auto *g = State())
        g->action(Slot, kh::Operation(op), value, {x, y});
}
void ABRMobileController::BroadcastFrame(kh::Game &g)
{
    kh::Wire packet;
    if (!packet.view(g, Slot))
        return;
    TArray<uint8> data;
    data.Append(packet.bytes.data(), int32(packet.bytes.size()));
    ClientFrame(data);
}
void ABRMobileController::ClientFrame_Implementation(const TArray<uint8> &data)
{
    if (!Local || Slot < 0 || HasAuthority() || data.Num() < 20 || data.Num() > 12000)
        return;
    kh::Wire packet(data.GetData(), data.Num());
    if (!packet.view(*Local, Slot))
        Local->phase = kh::Phase::Lobby;
}
void ABRMobileController::LocalAction(kh::Operation op, int32 value, kh::V point)
{
    if (Slot >= 0)
        ServerDo(uint8(op), value, float(point.x), float(point.y));
}
void ABRMobileController::Tap(int32 id, FVector2D at)
{
    namespace k = keys;
    if (id > 0 && id <= int(kh::Operation::Slide))
    {
        LocalAction(kh::Operation(id));
        return;
    }
    if (id >= 150 && id < 180)
    {
        int ix = (id - 150) / 2;
        auto &value = OpticScale[ix / 5][ix % 5];
        value = float(kh::clamp(value + (id % 2 ? .05 : -.05), .1, 3));
        return;
    }
    if (id >= 200)
    {
        SocialTap(id);
        return;
    }
    if (id >= k::digit)
    {
        if (HostIP.Len() < 15)
            HostIP += id == k::digit + 10 ? FString(TEXT(".")) : FString::FromInt(id - k::digit);
        return;
    }
    if (id >= k::scope)
    {
        LocalAction(kh::Operation::Scope, id - k::scope);
        Panel = 0;
        return;
    }
    if (id >= k::weapon)
    {
        LocalAction(kh::Operation::Swap, id - k::weapon);
        Panel = 0;
        return;
    }
    switch (id)
    {
    case k::Play:
        if (!PendingJoin && Slot < 0)
        {
            PendingJoin = true;
            ServerJoin(Region, Style, Group);
        }
        break;
    case k::Host:
        UGameplayStatics::OpenLevel(this, FName(TEXT("/Engine/Maps/Entry")), true, TEXT("listen"));
        break;
    case k::Address:
        Panel = 4;
        break;
    case k::Erase:
        if (HostIP.Len())
            HostIP.LeftChopInline(1);
        break;
    case k::Join: {
        TArray<FString> parts;
        HostIP.ParseIntoArray(parts, TEXT("."), false);
        bool valid = parts.Num() == 4;
        for (const auto &s : parts)
            valid = valid && s.IsNumeric() && s.Len() <= 3 && FCString::Atoi(*s) <= 255;
        if (valid)
            ClientTravel(HostIP + TEXT(":7777"), TRAVEL_Absolute);
        else
            Status = TEXT("IPv4 adresini kontrol et");
        break;
    }
    case k::Costume:
        Style = (Style + 1) % 4;
        break;
    case k::Level:
        Region = 1 - Region;
        break;
    case k::Squad:
        Group = (Group + 1) % 26;
        break;
    case k::Map:
        Panel = 1;
        break;
    case k::Pack:
        Panel = 2;
        break;
    case k::Options:
        Panel = 3;
        break;
    case k::Close:
        EditMode = 0;
        ChatPeer = 0;
        RemovePeer = 0;
        Panel = 0;
        break;
    case k::Return:
        ServerReturn();
        break;
    case k::Aim:
        Ads = !Ads;
        break;
    case k::Sound:
        SoundOn = !SoundOn;
        break;
    case k::Settings:
        Panel = 3;
        break;
    case k::FineAim:
        Panel = 6;
        break;
    case k::Layout:
        Panel = 7;
        break;
    case k::ResetHud:
        DragLayout = false;
        MapSide = 1;
        TeamSide = 0;
        break;
    case k::Calibrate:
        UseGyro = true;
        MotionFilter.reset();
        break;
    case k::Axis:
        SwapAxis = !SwapAxis;
        MotionFilter = {};
        break;
    case k::Invert:
        InvertAim = !InvertAim;
        break;
    case k::Gyro:
        UseGyro = !UseGyro;
        break;
    case k::Fpp:
        FirstPerson = !FirstPerson;
        break;
    case k::MirrorMap:
        DragLayout = false;
        MapSide = !MapSide;
        TeamSide = !MapSide;
        break;
    case k::MirrorTeam:
        DragLayout = false;
        TeamSide = !TeamSide;
        MapSide = !TeamSide;
        break;
    case k::Slow:
    case k::Fast:
        Sensitivity = kh::clamp(Sensitivity + (id == k::Slow ? -.1 : .1), .2, 3);
        break;
    case k::Less:
    case k::More:
        GyroScale = kh::clamp(GyroScale + (id == k::Less ? -.1 : .1), .1, 4);
        break;
    case k::Marker:
        if (auto *g = State())
            for (const auto &area : Zones)
                if (area.Key == id)
                {
                    FVector2D f = (at - area.Origin) / area.Size;
                    LocalAction(kh::Operation::Ping, -1,
                                {(1 - 2 * f.Y) * g->map.radius, (2 * f.X - 1) * g->map.radius});
                    break;
                }
        break;
    default:
        return;
    }
    if (id == k::Squad || id == k::Costume)
        ServerLobby(Group, Style);
    if (id == k::Close || id == k::Costume || id == k::Return)
    {
        GConfig->SetBool(TEXT("Coast"), TEXT("Motion"), UseGyro, GGameUserSettingsIni);
        GConfig->SetBool(TEXT("Coast"), TEXT("Sound"), SoundOn, GGameUserSettingsIni);
        GConfig->SetBool(TEXT("Coast"), TEXT("FPP"), FirstPerson, GGameUserSettingsIni);
        GConfig->SetInt(TEXT("Coast"), TEXT("Suit"), Style, GGameUserSettingsIni);
        GConfig->SetInt(TEXT("Coast"), TEXT("Radar"), MapSide, GGameUserSettingsIni);
        GConfig->SetInt(TEXT("Coast"), TEXT("Team"), TeamSide, GGameUserSettingsIni);
        GConfig->SetFloat(TEXT("Coast"), TEXT("Touch"), Sensitivity, GGameUserSettingsIni);
        GConfig->SetFloat(TEXT("Coast"), TEXT("Gyro"), GyroScale, GGameUserSettingsIni);
        GConfig->SetBool(TEXT("Coast"), TEXT("SwapAxis"), SwapAxis, GGameUserSettingsIni);
        GConfig->SetBool(TEXT("Coast"), TEXT("InvertAim"), InvertAim, GGameUserSettingsIni);
        GConfig->SetBool(TEXT("Coast"), TEXT("DragLayout"), DragLayout, GGameUserSettingsIni);
        GConfig->SetFloat(TEXT("Coast"), TEXT("RadarX"), RadarX, GGameUserSettingsIni);
        GConfig->SetFloat(TEXT("Coast"), TEXT("RadarY"), RadarY, GGameUserSettingsIni);
        GConfig->SetFloat(TEXT("Coast"), TEXT("RosterX"), RosterX, GGameUserSettingsIni);
        GConfig->SetFloat(TEXT("Coast"), TEXT("RosterY"), RosterY, GGameUserSettingsIni);
        for (int i = 0; i < 3; i++)
            for (int j = 0; j < 5; j++)
                GConfig->SetFloat(TEXT("Coast"), *FString::Printf(TEXT("Aim%d_%d"), i, j), OpticScale[i][j],
                                  GGameUserSettingsIni);
        GConfig->Flush(false, GGameUserSettingsIni);
    }
}
void ABRMobileController::SampleInput(float seconds)
{
    namespace k = keys;
    int32 w = 0, h = 0;
    GetViewportSize(w, h);
    if (h <= 0 || w <= 0)
        return;
    auto *game = State();
    double zoom = game && Ads ? FMath::Max(1.45, double(game->roster[Slot].lens())) : 1;
    const int optic = game && Ads ? kh::magnificationIndex(game->roster[Slot].lens()) : 0;
    kh::Motion::Pair motion;
    if (UseGyro)
    {
        FVector tilt, rate, gravity, acceleration;
        GetInputMotionState(tilt, rate, gravity, acceleration);
        motion = MotionFilter.sample(rate.X, rate.Y, rate.Z, seconds, GetWorld()->GetTimeSeconds(), SwapAxis);
    }
    double horizontal = 0, vertical = 0;
    bool fire = false, run = false, touched = false;
    Stick = FVector2D::ZeroVector;
    for (int j = 0; j <= 10; ++j)
    {
        auto &finger = Fingers[j];
        bool pressed = false;
        float x = 0, y = 0;
        if (j < 10)
        {
            GetInputTouchState(ETouchIndex::Type(j), x, y, pressed);
            touched |= pressed;
        }
        else
            pressed = !touched && IsInputKeyDown(EKeys::LeftMouseButton) && GetMousePosition(x, y);
        if (!pressed)
        {
            finger.Key = 0;
            continue;
        }
        FVector2D pos(x, y);
        if (!finger.Key)
        {
            finger.Key = k::Look;
            finger.At = finger.Start = pos;
            for (int z = Zones.Num() - 1; z >= 0; --z)
                if (Zones[z].Inside(pos))
                {
                    finger.Key = Zones[z].Key;
                    finger.Start = Zones[z].Origin + Zones[z].Size * .5;
                    Tap(finger.Key, pos);
                    break;
                }
        }
        FVector2D delta = pos - finger.At;
        finger.At = pos;
        if (Panel == 7 && (finger.Key == k::DragMap || finger.Key == k::DragTeam))
        {
            double extent = .227 * h / w;
            if (!DragLayout)
            {
                RadarX = MapSide ? .95 - extent : .05;
                RadarY = .047;
                RosterX = TeamSide ? .758 : .05;
                RosterY = TeamSide == MapSide ? .284 : .046;
            }
            DragLayout = true;
            bool radar = finger.Key == k::DragMap;
            auto &axisX = radar ? RadarX : RosterX;
            auto &axisY = radar ? RadarY : RosterY;
            const double dx = radar ? extent : .19;
            const bool right = pos.X > w * .5;
            axisX = float(kh::clamp(pos.X / w - dx * .5, right ? .676 : .044, (right ? .956 : .324) - dx));
            axisY = float(kh::clamp(axisY + delta.Y / h, .042, radar ? .08 : .092));
            if (radar)
            {
                MapSide = right;
                TeamSide = !right;
                if ((RosterX > .5) == right)
                    RosterX = right ? .05f : .758f;
            }
            else
            {
                TeamSide = right;
                MapSide = !right;
                if ((RadarX > .5) == right)
                    RadarX = right ? .05f : float(.95 - extent);
            }
        }
        if (Panel)
            continue;
        if (finger.Key == k::StickPad)
        {
            Stick = (pos - finger.Start) / (h * .113);
            if (Stick.SizeSquared() > 1)
                Stick.Normalize();
        }
        if (finger.Key == k::Run)
            run = true;
        if (finger.Key == k::Fire)
            fire = true;
        if (finger.Key == k::Look || finger.Key == k::Fire)
        {
            horizontal += delta.X;
            vertical -= delta.Y;
        }
    }
    if (!State())
        return;
    if (WasInputKeyJustPressed(EKeys::Tab))
        Panel = Panel ? 0 : 1;
    if (WasInputKeyJustPressed(EKeys::I))
        Panel = Panel ? 0 : 2;
    if (!Panel)
    {
        fire |= IsInputKeyDown(EKeys::F);
        const double touch = Sensitivity * 2.48 / h * OpticScale[fire ? 1 : 0][optic] / zoom;
        const double gyro = GyroScale * OpticScale[2][optic] / zoom;
        YawRad += horizontal * touch + motion.x * gyro;
        PitchRad += vertical * touch + motion.y * gyro * (InvertAim ? -1 : 1);
        if (IsInputKeyDown(EKeys::W))
            Stick.Y = -1;
        if (IsInputKeyDown(EKeys::S))
            Stick.Y = 1;
        if (IsInputKeyDown(EKeys::D))
            Stick.X = 1;
        if (IsInputKeyDown(EKeys::A))
            Stick.X = -1;
        run |= IsInputKeyDown(EKeys::LeftShift) || Stick.Y < -.94;
        if (WasInputKeyJustPressed(EKeys::RightMouseButton))
            Ads = !Ads;
        if (WasInputKeyJustPressed(EKeys::SpaceBar))
            LocalAction(kh::Operation::Jump);
        if (WasInputKeyJustPressed(EKeys::C))
            LocalAction(kh::Operation::Crouch);
        if (WasInputKeyJustPressed(EKeys::Z))
            LocalAction(kh::Operation::Prone);
        if (WasInputKeyJustPressed(EKeys::E))
            LocalAction(kh::Operation::Use);
        if (WasInputKeyJustPressed(EKeys::R))
            LocalAction(kh::Operation::Reload);
        if (WasInputKeyJustPressed(EKeys::V))
            LocalAction(kh::Operation::Seat);
    }
    else
    {
        fire = run = false;
        Stick = FVector2D::ZeroVector;
    }
    YawRad = kh::delta(YawRad);
    PitchRad = kh::clamp(PitchRad, -1.32, 1.32);
    Cooldown -= seconds;
    if (Cooldown <= 0 || fire != LastFire)
    {
        ServerControls(float(-Stick.Y), float(Stick.X), float(YawRad), float(PitchRad),
                       uint8(fire + 2 * Ads + 4 * run));
        Cooldown = 1. / 30;
        LastFire = fire;
    }
}
void ABRMobileController::PlayerTick(float seconds)
{
    Super::PlayerTick(seconds);
    if (!IsLocalController() || !ViewCam || !Field)
        return;
    if (GetViewTarget() != ViewCam)
        SetViewTarget(ViewCam);
    SampleInput(seconds);
    auto *g = State();
    if (!g || g->phase == kh::Phase::Lobby)
    {
        Field->Lobby(ViewCam, Style, Visitors);
        return;
    }
    auto &p = g->roster[Slot];
    if (p.mode != Previous)
    {
        Ads = false;
        if (p.mode == kh::Mode::Driving)
        {
            YawRad = p.yaw;
            PitchRad = -.11;
        }
        Previous = p.mode;
    }
    Field->Display(ViewCam, *g, Slot, YawRad, PitchRad, Ads, FirstPerson, SoundOn);
}
void ABRHUD::DrawHUD()
{
    Super::DrawHUD();
    if (auto *pc = Cast<ABRMobileController>(PlayerOwner))
        if (Canvas)
            pc->DrawUI(this, Canvas->SizeX, Canvas->SizeY);
}
void ABRMobileController::DrawUI(ABRHUD *hud, float w, float h)
{
    namespace k = keys;
    using O = kh::Operation;
    Zones.Reset();
    const FLinearColor ink(.012f, .021f, .034f, .81f), snow(.97f, .98f, 1), amber(1, .62f, .085f),
        sea(.1f, .88f, .77f), fog(.57f, .68f, .73f);
    auto rect = [&](double x, double y, double dx, double dy, FLinearColor c) {
        hud->DrawRect(c, w * x, h * y, w * dx, h * dy);
    };
    auto label = [&](FString text, double x, double y, double size, FLinearColor c, double maxWidth = 1.) {
        float width = 0, height = 0;
        auto *font = GEngine->GetMediumFont();
        hud->GetTextSize(text, width, height, font, 1);
        double scale = FMath::Min(size * h / (height + 1), maxWidth * w / (width + 1));
        hud->DrawText(text, c, w * x - width * scale * .5, h * y - height * scale * .5, font, scale);
    };
    auto button = [&](int key, FString text, double x, double y, double dx, double dy, bool on = false) {
        Zones.Add(FKHZone{key, {w * x, h * y}, {w * dx, h * dy}});
        rect(x, y, dx, dy, on ? amber : ink);
        rect(x, y + dy - .004, dx, .004,
             on ? FLinearColor(.72f, .27f, .04f) : FLinearColor(.66f, .83f, .91f, .39f));
        label(text, x + dx * .5, y + dy * .49, dy * .53, on ? ink : snow, dx * .87);
    };
    auto circle = [&](double x, double y, double r, FLinearColor color, double line = 2) {
        for (int n = 0; n < 48; ++n)
        {
            double a = n * kh::pi / 24, b = (n + 1) * kh::pi / 24;
            hud->DrawLine(w * x + r * cos(a), h * y + r * sin(a), w * x + r * cos(b), h * y + r * sin(b), color,
                          line);
        }
    };
    auto *g = State();
    if (Field && !Field->ValidKit)
        label(TEXT("Model paketi bulunamadı • Field/Kit.khm"), .5, .06, .045, amber);
    if (g && (g->phase == kh::Phase::Final || g->roster[Slot].hp <= 0))
        Panel = 0;
    if (Panel == 5)
    {
        rect(0, 0, 1, 1, FLinearColor(.004f, .009f, .016f, .79f));
        rect(.046, .042, .908, .91, FLinearColor(.012f, .026f, .041f, .94f));
        rect(.046, .042, .004, .91, amber);
        VisibleNumbers.Reset();
        if (EditMode)
        {
            button(214, TEXT("GERİ"), .072, .075, .126, .083);
            label(EditMode == 3   ? ChatName + TEXT("  /  ") + FString::FromInt(ChatPeer)
                  : EditMode == 1 ? FString(TEXT("OYUNCU ADI"))
                                  : FString(TEXT("İSİM VEYA ID ARA")),
                  .50, .116, .052, snow, .51);
            button(215, TEXT("TEMİZLE"), .799, .075, .126, .083);
            if (EditMode == 3)
            {
                int n = 0;
                for (int j = Chats.Num() - 1; j >= 0 && n < 4; --j)
                {
                    const auto &line = Chats[j];
                    if (line.Peer != ChatPeer)
                        continue;
                    double ly = .361 - n++ * .054;
                    rect(line.Incoming ? .079 : .269, ly - .023, .65, .047,
                         line.Incoming ? ink : FLinearColor(.028, .106, .137, .9));
                    label(line.Body, line.Incoming ? .404 : .594, ly, .034, line.Incoming ? sea : snow, .614);
                }
                if (!n)
                    label(TEXT("Bu oturumdaki ilk mesajını gönder"), .5, .26, .041, fog);
            }
            else
            {
                label(EditMode == 1 ? TEXT("En fazla 16 karakter") : TEXT("Oyuncu adı veya altı haneli oda ID’si"),
                      .5, .26, .045, fog);
            }
            label(Status, .5, .42, .034, amber, .75);
            rect(.072, .452, .665, .091, ink);
            label(Typed.IsEmpty() ? FString(TEXT("…")) : Typed, .407, .497, .051, snow, .627);
            button(212,
                   EditMode == 3   ? TEXT("GÖNDER")
                   : EditMode == 1 ? TEXT("KAYDET")
                                   : TEXT("ARA"),
                   .748, .452, .177, .091, true);
            const FString lines[] = {TEXT("1234567890.-"), TEXT("QWERTYUIOPĞÜ"), TEXT("ASDFGHJKLŞİ"),
                                     TEXT("ZXCVBNMÖÇ!?")};
            for (int row = 0; row < 4; ++row)
            {
                auto &l = lines[row];
                double step = .699 / l.Len();
                for (int j = 0; j < l.Len(); ++j)
                {
                    TCHAR c = l[j], display = LowerCase ? (c == TEXT('İ')   ? TEXT('i')
                                                           : c == TEXT('I') ? TEXT('ı')
                                                                            : FChar::ToLower(c))
                                                        : c;
                    button(1000 + int(c), FString::Chr(display), .072 + j * step, .566 + .086 * row, step - .004,
                           .078);
                }
            }
            button(211, TEXT("SİL"), .778, .566, .147, .079);
            button(213, TEXT("Aa"), .778, .654, .147, .079, LowerCase);
            button(1032, TEXT("BOŞLUK"), .778, .742, .147, .155);
            return;
        }
        const TCHAR *visibility[] = {TEXT("MÜSAİT"), TEXT("RAHATSIZ ETME"), TEXT("GİZLİ")};
        button(206, Nick.IsEmpty() ? FString(TEXT("AD SEÇ")) : Nick, .069, .075, .206, .092);
        label(FString::Printf(TEXT("ID   %06d"), Number), .171, .202, .035, sea);
        button(205, visibility[FMath::Clamp(Presence, 0, 2)], .069, .255, .206, .095);
        int friends = 0, requests = 0, online = 0, teamCount = 0;
        TArray<const FKHDirectoryRow *> filtered;
        auto fold = [](FString v) {
            v.ReplaceInline(TEXT("İ"), TEXT("I"), ESearchCase::CaseSensitive);
            v.ReplaceInline(TEXT("ı"), TEXT("I"), ESearchCase::CaseSensitive);
            return v.ToUpper();
        };
        for (const auto &r : People)
        {
            bool member = Group && r.Squad == Group;
            friends += int(r.Linked);
            online += int(r.Availability > 0);
            teamCount += int(member);
            requests += int(r.Incoming || r.Invitation);
            bool show = PeopleTab == 0   ? r.Linked
                        : PeopleTab == 1 ? r.Availability > 0
                        : PeopleTab == 2 ? (r.Incoming || r.Invitation)
                                         : member;
            if (!show)
                continue;
            if (!Filter.IsEmpty() && !fold(r.Alias).Contains(fold(Filter)) &&
                !FString::FromInt(r.Number).Contains(Filter))
                continue;
            filtered.Add(&r);
        }
        const TCHAR *tabs[] = {TEXT("ARKADAŞ"), TEXT("ODADA"), TEXT("İSTEKLER"), TEXT("EKİP")};
        const int counts[] = {friends, online, requests, teamCount};
        for (int j = 0; j < 4; ++j)
            button(201 + j, FString::Printf(TEXT("%s    %d"), tabs[j], counts[j]), .069, .392 + .122 * j, .206,
                   .104, PeopleTab == j);
        button(207, Filter.IsEmpty() ? FString(TEXT("İsim veya ID ara")) : Filter, .301, .075, .319, .092);
        button(208, TEXT("SIFIRLA"), .63, .075, .129, .092);
        button(k::Close, TEXT("KAPAT"), .776, .075, .15, .092);
        int pages = FMath::Max(1, (filtered.Num() + 3) / 4);
        PeoplePage = FMath::Clamp(PeoplePage, 0, pages - 1);
        const TCHAR *stateNames[] = {TEXT("Çevrim dışı"), TEXT("Müsait"), TEXT("Meşgul"), TEXT("Maçta")};
        for (int j = 0; j < 4 && 4 * PeoplePage + j < filtered.Num(); ++j)
        {
            auto &r = *filtered[4 * PeoplePage + j];
            VisibleNumbers.Add(r.Number);
            double top = .217 + j * .145;
            int base = 300 + j * 10;
            rect(.301, top, .625, .127, FLinearColor(.036, .055, .074, .99));
            rect(.301, top, .003, .127, r.Availability == 1 ? sea : fog);
            label(r.Alias, .411, top + .042, .048, snow, .193);
            label(FString::Printf(TEXT("%06d   •   %s"), r.Number, stateNames[r.Availability]), .41, top + .094,
                  .031, fog, .191);
            if (r.Incoming || r.Invitation)
            {
                label(r.Invitation ? TEXT("Ekip daveti") : TEXT("Arkadaşlık"), .591, top + .062, .037, amber, .138);
                button(base + (r.Invitation ? 4 : 1), r.Invitation ? TEXT("KATIL") : TEXT("KABUL"), .674,
                       top + .018, .116, .09, true);
                button(base + (r.Invitation ? 5 : 2), TEXT("REDDET"), .799, top + .018, .114, .09);
            }
            else if (r.Linked)
            {
                button(base + 6, TEXT("MESAJ"), .529, top + .018, .118, .09, Unread.Contains(r.Number));
                if (r.Availability == 1 && (!Group || r.Squad != Group))
                    button(base + 3, TEXT("ÇAĞIR"), .656, top + .018, .124, .09, true);
                else
                    label(r.Availability == 1 ? TEXT("Ekipte") : TEXT("—"), .716, top + .062, .037, sea);
                button(base + 7, RemovePeer == r.Number ? TEXT("ONAYLA") : TEXT("SİL"), .79, top + .018, .123, .09,
                       RemovePeer == r.Number);
            }
            else if (r.Sent)
                label(TEXT("İstek gönderildi"), .762, top + .061, .041, fog);
            else
                button(base, TEXT("+ ARKADAŞ EKLE"), .671, top + .018, .242, .09, true);
        }
        if (filtered.IsEmpty())
        {
            label(!Filter.IsEmpty() ? TEXT("Aramana uygun oyuncu yok")
                  : PeopleTab == 0  ? TEXT("Henüz arkadaşın yok")
                  : PeopleTab == 2  ? TEXT("Bekleyen istek yok")
                  : PeopleTab == 3  ? TEXT("Henüz ekip arkadaşı yok")
                                    : TEXT("Odada başka oyuncu yok"),
                  .613, .43, .052, snow, .56);
            label(GetNetMode() == NM_Standalone ? TEXT("Lobide oda aç veya IP ile bağlan")
                                                : TEXT("Aynı odaya bağlı oyuncular burada görünür"),
                  .613, .515, .039, fog, .54);
        }
        label(Status, .503, .859, .036, amber, .385);
        if (pages > 1)
        {
            button(209, TEXT("<"), .719, .817, .062, .084);
            label(FString::Printf(TEXT("%d/%d"), PeoplePage + 1, pages), .819, .857, .038, snow);
            button(210, TEXT(">"), .864, .817, .062, .084);
        }
        return;
    }
    if (Panel)
    {
        rect(0, 0, 1, 1, FLinearColor(.008f, .014f, .023f, .86f));
        if (Panel != 7)
            button(k::Close, TEXT("KAPAT"), .83, .06, .12, .086);
        if (Panel == 7)
        {
            double dx = .227 * h / w;
            double rx = DragLayout ? kh::clamp(RadarX, .044, .956 - dx) : MapSide ? .95 - dx : .05;
            double ry = DragLayout ? RadarY : .047, tx = DragLayout ? RosterX : TeamSide ? .758 : .05;
            double ty = DragLayout ? RosterY : TeamSide == MapSide ? .284 : .046;
            button(k::DragMap, TEXT("HARİTA"), rx, ry, dx, .227, true);
            button(k::DragTeam, TEXT("EKİP"), tx, ty, .19, .158);
            rect(.05, .422, .9, .003, fog);
            label(TEXT("Haritayı ve ekip listesini sürükle"), .5, .485, .047, snow, .47);
            button(k::ResetHud, TEXT("SIFIRLA"), .074, .786, .19, .12);
            button(k::Settings, TEXT("GERİ"), .417, .786, .166, .12);
            button(k::Close, TEXT("KAYDET"), .733, .786, .19, .12, true);
            return;
        }
        if (Panel == 6)
        {
            button(k::Settings, TEXT("GERİ"), .05, .06, .12, .086);
            label(TEXT("DÜRBÜN HASSASİYETİ"), .5, .093, .061, snow);
            const TCHAR *titles[] = {TEXT("KAMERA"), TEXT("ATEŞ"), TEXT("JİROSKOP")};
            for (int i = 0; i < 3; i++)
            {
                double x = .203 + i * .246;
                label(titles[i], x + .104, .194, .042, sea);
                for (int j = 0; j < 5; j++)
                {
                    double y = .242 + j * .094;
                    if (!i)
                        label(j ? FString::Printf(TEXT("%dx"), kh::zooms[j - 1]) : FString(TEXT("Genel")), .121,
                              y + .038, .043, snow);
                    int action = 150 + 2 * (i * 5 + j);
                    button(action, TEXT("−"), x, y, .05, .077);
                    label(FString::Printf(TEXT("%.0f %%"), OpticScale[i][j] * 100), x + .105, y + .038, .043, snow);
                    button(action + 1, TEXT("+"), x + .16, y, .05, .077);
                    rect(x + .057, y + .074, .094 * OpticScale[i][j] / 3., .004, amber);
                }
            }
            button(k::Calibrate, TEXT("KALİBRE ET"), .105, .763, .235, .091);
            button(k::Axis, SwapAxis ? TEXT("EKSEN 2") : TEXT("EKSEN 1"), .383, .763, .235, .091, SwapAxis);
            button(k::Invert, TEXT("DİKEY TERS"), .659, .763, .235, .091, InvertAim);
            const bool active = GetWorld()->GetTimeSeconds() - MotionFilter.lastSignal < 2.;
            label(!UseGyro                   ? TEXT("Jiroskop kapalı")
                  : MotionFilter.calibrating ? TEXT("Telefonu sabit tut")
                  : MotionFilter.failed      ? TEXT("Ölçüm yetersiz, sabit tutup tekrar dene")
                  : !active                  ? TEXT("Sensör verisi bekleniyor • telefonu hafifçe eğ")
                  : MotionFilter.calibrated  ? TEXT("Kalibrasyon tamamlandı")
                                             : TEXT("Sensör verisi alınıyor"),
                  .5, .912, .04, active ? sea : amber, .8);
            return;
        }
        if (Panel == 3)
        {
            label(TEXT("AYARLAR"), .186, .12, .066, snow, .23);
            button(k::Layout, TEXT("DÜZEN"), .35, .068, .17, .092);
            button(k::FineAim, TEXT("HASSASİYET"), .535, .068, .236, .092, true);
            button(k::Gyro, UseGyro ? TEXT("Jiroskop açık") : TEXT("Jiroskop kapalı"), .13, .25, .32, .109,
                   UseGyro);
            button(k::Sound, SoundOn ? TEXT("Ses açık") : TEXT("Ses kapalı"), .13, .39, .32, .109, SoundOn);
            button(k::Fpp, FirstPerson ? TEXT("Birinci şahıs") : TEXT("Üçüncü şahıs"), .13, .53, .32, .109);
            button(k::MirrorMap, MapSide ? TEXT("Harita sağda") : TEXT("Harita solda"), .13, .67, .32, .109);
            button(k::MirrorTeam, TeamSide ? TEXT("Ekip sağda") : TEXT("Ekip solda"), .13, .81, .32, .109);
            label(FString::Printf(TEXT("Dokunma   %.0f %%"), Sensitivity * 100), .68, .265, .046, snow);
            button(k::Slow, TEXT("−"), .54, .34, .128, .1);
            button(k::Fast, TEXT("+"), .69, .34, .128, .1);
            label(FString::Printf(TEXT("Jiroskop   %.0f %%"), GyroScale * 100), .68, .53, .046, snow);
            button(k::Less, TEXT("−"), .54, .60, .128, .1);
            button(k::More, TEXT("+"), .69, .60, .128, .1);
            if (g)
                button(k::Return, TEXT("Lobiye dön"), .54, .81, .28, .109);
        }
        else if (Panel == 4)
        {
            label(TEXT("Odanın yerel IP adresi"), .5, .11, .05, fog);
            label(HostIP, .5, .226, .087, snow);
            for (int j = 0; j < 12; ++j)
                button(j == 11 ? k::Erase : k::digit + j,
                       j == 11   ? TEXT("Sil")
                       : j == 10 ? FString(TEXT("."))
                                 : FString::FromInt(j),
                       .238 + (j % 4) * .134, .34 + (j / 4) * .129, .121, .113);
            button(k::Join, TEXT("BAĞLAN"), .238, .76, .525, .12, true);
            label(Status, .5, .935, .034, amber);
        }
        else if (g && Panel == 2)
        {
            const auto &p = g->roster[Slot];
            label(TEXT("ÇANTA"), .2, .12, .072, snow);
            for (int j = 0; j < 2; ++j)
            {
                const auto &a = p.kit[j];
                FString name = a.type < 0
                                   ? FString(TEXT("Boş"))
                                   : FString::Printf(TEXT("%s     %d / %d"), UTF8_TO_TCHAR(kh::weapons[a.type].id),
                                                     a.bullets, p.reserve[kh::weapons[a.type].ammo]);
                button(k::weapon + j, name, .14, .23 + .16 * j, .34, .13, p.active == j);
            }
            button(int(O::Fist), TEXT("Silahı indir"), .14, .55, .34, .11);
            for (int j = 0; j < 4; ++j)
            {
                int power = kh::zooms[j];
                if ((p.optics & (1 << power)) || p.lens() == power)
                    button(k::scope + power, FString::Printf(TEXT("%dx"), power), .535 + j * .083, .24, .072, .117,
                           p.lens() == power);
            }
            button(k::scope, TEXT("Dürbünü çıkar"), .535, .39, .33, .116);
            button(int(O::Kit), FString::Printf(TEXT("Kit    %d"), p.med), .535, .545, .16, .107);
            button(int(O::Energy), FString::Printf(TEXT("Enerji    %d"), p.energy), .705, .545, .16, .107);
            for (int j = 0; j < 5; ++j)
                label(FString::Printf(TEXT("%s   %d"), UTF8_TO_TCHAR(kh::ammoNames[j]), p.reserve[j]),
                      .21 + j * .145, .817, .042, snow);
        }
        if (Panel != 1)
            return;
    }
    if (!g || g->phase == kh::Phase::Lobby)
    {
        rect(.055, .09, .25, .16, ink);
        rect(.055, .09, .004, .16, amber);
        label(TEXT("KÜL HATTI"), .18, .165, .092, snow, .225);
        label(GetNetMode() == NM_ListenServer ? TEXT("ODA AÇIK   /   7777")
              : GetNetMode() == NM_Client     ? TEXT("ODAYA BAĞLANDIN")
                                              : TEXT("KIYI OPERASYONU"),
              .18, .303, .038, snow);
        int notices = Unread.Num();
        for (const auto &row : People)
            if (row.Incoming || row.Invitation)
                ++notices;
        button(200,
               notices ? FString::Printf(TEXT("ÇAĞIR    /    %d YENİ"), notices)
                       : FString(TEXT("ÇAĞIR   /   ARKADAŞLAR")),
               .055, .381, .25, .106, notices > 0);
        label(FString::Printf(TEXT("%s    •    %06d"), *Nick, Number), .181, .535, .036, snow, .244);
        if (GetNetMode() == NM_Standalone)
        {
            button(k::Host, TEXT("ODA AÇ"), .746, .095, .19, .097);
            button(k::Address, TEXT("IP İLE BAĞLAN"), .746, .21, .19, .097);
        }
        if (Group)
            label(FString::Printf(TEXT("EKİP    %d / 4"), Visitors >= 256  ? 4
                                                          : Visitors >= 16 ? 3
                                                          : Visitors       ? 2
                                                                           : 1),
                  .837, .38, .041, snow);
        button(k::Squad, Group ? FString::Printf(TEXT("EKİP    %02d"), Group) : FString(TEXT("TEK KİŞİ")), .746,
               .431, .19, .094);
        const TCHAR *styles[] = {TEXT("KORU"), TEXT("KAR"), TEXT("ÇELİK"), TEXT("KUM")};
        button(k::Costume, FString::Printf(TEXT("KIYAFET    /    %s"), styles[Style]), .746, .55, .19, .097);
        button(k::Level, Region ? TEXT("TAŞLI KOY    /    15 dk") : TEXT("KUZEY KIYISI    /    30 dk"), .055, .636,
               .264, .096);
        button(k::Play, PendingJoin ? TEXT("BEKLE") : TEXT("BAŞLA"), .055, .752, .264, .171, true);
        button(k::Options, TEXT("AYARLAR"), .787, .82, .15, .103);
        label(Status, .53, .894, .042, amber);
        return;
    }
    const auto &p = g->roster[Slot];
    const auto &m = g->map;
    if (g->phase == kh::Phase::Final || p.hp <= 0)
    {
        rect(.245, .21, .51, .58, ink);
        label(g->winning == p.team ? TEXT("ZAFER") : TEXT("MAÇ SONU"), .5, .33, .09, amber);
        label(FString::Printf(TEXT("Sıra   #%d     /     Eleme   %d"), p.rank, p.score), .5, .498, .053, snow);
        button(k::Return, TEXT("LOBİYE DÖN"), .35, .60, .30, .12, true);
        return;
    }
    bool big = Panel == 1;
    double size = h * (big ? .85 : .227), sx = size / w, sy = size / h;
    double x = big ? .5 - sx * .5 : MapSide ? .95 - sx : .05, y = big ? .072 : .047;
    if (!big && DragLayout)
    {
        x = kh::clamp(RadarX, .044, .956 - sx);
        y = RadarY;
    }
    rect(x, y, sx, sy, FLinearColor(.065, .15, .12, .93));
    Zones.Add(FKHZone{big ? k::Marker : k::Map, {x * w, y * h}, {size, size}});
    auto uv = [&](kh::V v) {
        return FVector2D(x + sx * (.5 + v.y / (2 * m.radius)), y + sy * (.5 - v.x / (2 * m.radius)));
    };
    FLinearColor water(.03, .19, .29, .95);
    for (int row = 0; row < 64; ++row)
    {
        const auto shore = uv({0, m.coast(m.radius * (1. - row / 32.))});
        rect(shore.X, y + sy * row / 64, x + sx - shore.X, sy / 64 + .001, water);
        const auto stream = uv({m.river(m.radius * (row / 32. - 1)), 0});
        if (row < 55)
            rect(x + sx * row / 64, stream.Y - sy * .011, sx / 64 + .001, sy * .022, water);
    }
    const TCHAR *towns[] = {TEXT("Pist"),  TEXT("Dış Liman"), TEXT("Fener"), TEXT("Karakol"), TEXT("Dokuma"),
                            TEXT("Sedir"), TEXT("Batı Köy"),  TEXT("Geçit"), TEXT("Çiftlik")};
    for (int j = 0; j < int(m.names.size()); ++j)
    {
        auto u = uv(m.names[j].pos);
        rect(u.X - .002, u.Y - .003, .004, .006, fog);
        if (big)
            label(towns[j], u.X, u.Y + .019, .03, snow);
    }
    if (g->range < m.radius * .96)
    {
        auto c = uv(g->circle);
        circle(c.X, c.Y, size * g->range / (2 * m.radius), snow);
    }
    if (big && g->clock < g->trip)
    {
        auto start = uv({-.94 * m.radius, .27 * m.radius}), end = uv({.94 * m.radius, -.25 * m.radius});
        hud->DrawLine(start.X * w, start.Y * h, end.X * w, end.Y * h, amber, 2);
    }
    auto here = uv(p.pos);
    for (int j = 0; j < kh::slots; ++j)
    {
        const auto &other = g->roster[j];
        if (other.hp <= 0)
            continue;
        if (other.team == p.team)
        {
            if (other.hasMark)
            {
                auto loc = uv(other.mark);
                label(TEXT("X"), loc.X, loc.Y, big ? .052 : .035, amber);
            }
            auto a = uv(other.pos);
            circle(a.X, a.Y, h * .008, j == Slot ? snow : sea, 4);
            continue;
        }
        kh::V d = other.pos - p.pos;
        bool shot = g->clock - other.shot < 1.55 && d.len() < 340,
             step = g->clock - other.step < .73 && d.len() < 30;
        if (!shot && !step)
            continue;
        double a = std::round(kh::angle(d) * 4 / kh::pi) * kh::pi / 4;
        label(shot ? TEXT("!") : TEXT("::"), here.X + sin(a) * h * .039 / w, here.Y - cos(a) * .039, .038,
              shot ? amber : snow);
    }
    hud->DrawLine(here.X * w, here.Y * h, here.X * w + sin(YawRad) * h * .024, here.Y * h - cos(YawRad) * h * .024,
                  snow, 2);
    if (big)
    {
        button(int(O::Unping), TEXT("İŞARETİ SİL"), .052, .74, .17, .099);
        label(TEXT("Haritaya dokun"), .135, .642, .037, fog, .17);
        return;
    }
    double tx = TeamSide ? .758 : .05, ty = TeamSide == MapSide ? .284 : .046;
    if (DragLayout)
    {
        tx = RosterX;
        ty = RosterY;
    }
    rect(tx, ty, .19, .067, ink);
    label(FString::Printf(TEXT("KALAN  %d    /    %d ELEME"), g->living, p.score), tx + .095, ty + .033, .037, snow,
          .174);
    int mate = 0;
    for (int i = 0; i < kh::slots; ++i)
        if (i != Slot && g->roster[i].team == p.team && g->roster[i].hp > 0)
            label(FString::Printf(TEXT("Ekip %02d   /   %d m"), i + 1, int((g->roster[i].pos - p.pos).len())),
                  tx + .082, ty + .097 + .044 * mate++, .035, sea);
    button(k::Options, TEXT("AYARLAR"), .866, .877, .088, .076);
    // The radar itself is the map button, including after layout changes.
    if (g->phase == kh::Phase::Warm)
    {
        rect(.328, .09, .344, .077, ink);
        label(FString::Printf(TEXT("Kalkışa  %d sn    •    %d oyuncu"), int(std::ceil(-g->clock)), g->humans), .50,
              .128, .044, amber);
    }
    else
    {
        int sec = FMath::Max(0, int(m.span - g->clock));
        rect(.39, .044, .22, .062, ink);
        label(FString::Printf(TEXT(" %03d°     /    %02d:%02d"), int(YawRad * 57.296 + 360) % 360, sec / 60,
                              sec % 60),
              .5, .075, .038, snow);
        if ((p.pos - g->circle).len() > g->range)
            label(TEXT("Güvenli alana dön"), .5, .223, .047, amber);
        if (p.hasMark)
            label(FString::Printf(TEXT("X   %d m   /   %03d°"), int((p.mark - p.pos).len()),
                                  int(kh::angle(p.mark - p.pos) * 57.296 + 360) % 360),
                  .5, .162, .036, amber);
    }
    bool drive = p.mode == kh::Mode::Driving;
    if (p.mode == kh::Mode::Plane)
    {
        button(int(O::Jump), TEXT("ATLA"), .733, .535, .199, .16, true);
        return;
    }
    Zones.Add(FKHZone{k::StickPad, {.067 * w, .518 * h}, {.19 * w, .345 * h}});
    circle(.162, .699, h * .126, FLinearColor(1, 1, 1, .49), 3);
    circle(.162 + Stick.X * .096 * h / w, .699 + Stick.Y * .096, h * .052, snow, 5);
    if (p.mode == kh::Mode::Chute || p.mode == kh::Mode::Dive)
    {
        if (p.mode == kh::Mode::Dive)
            button(int(O::Jump), TEXT("PARAŞÜT"), .733, .535, .199, .16, true);
        label(FString::Printf(TEXT("%d m"), int(p.z - m.land(p.pos))), .5, .78, .056, snow);
        return;
    }
    if (Ads && p.lens())
    {
        double r = .432 * h;
        for (int i = 0; i < 120; ++i)
        {
            double b = (i + .5) / 120. - .5;
            double fit = FMath::Sqrt(FMath::Max(0., r * r - b * b * h * h)) / w;
            rect(0, i / 120., .5 - fit, .009, FLinearColor(0, 0, 0, .75));
            rect(.5 + fit, i / 120., .5 - fit, .009, FLinearColor(0, 0, 0, .75));
        }
        circle(.5, .5, r, ink, 9);
        hud->DrawLine(w / 2 - r, h / 2, w / 2 + r, h / 2, ink, 1);
        hud->DrawLine(w / 2, h / 2 - r, w / 2, h / 2 + r, ink, 1);
    }
    circle(.5, .5, h * .012, snow, 1.5);
    if (g->clock - p.hit < .24)
        circle(.5, .5, h * .186, FLinearColor(1, .29, .11), 3);
    button(k::Fire, TEXT("ATEŞ"), .812, .484, .108, .155);
    button(k::Fire, TEXT("ATEŞ"), .057, .32, .09, .119);
    if (drive || g->seatNear(p) >= 0)
        button(int(O::Seat), drive ? TEXT("İN") : TEXT("BİN"), .634, .597, .102, .101, true);
    if (drive)
    {
        const auto &car = g->garage[p.seat];
        label(FString::Printf(TEXT("%s    %d km/h"), UTF8_TO_TCHAR(kh::cars[car.kind]),
                              int(std::abs(car.speed) * 3.6)),
              .5, .824, .055, snow);
    }
    else
    {
        button(k::Aim, p.lens() ? FString::Printf(TEXT("%dx"), p.lens()) : FString(TEXT("NİŞAN")), .856, .32, .084,
               .113, Ads);
        button(int(O::Jump), TEXT("ZIPLA"), .861, .68, .09, .117);
        button(int(O::Crouch), TEXT("EĞİL"), .759, .715, .085, .102, p.stance == kh::Stance::Low);
        button(int(O::Prone), TEXT("YAT"), .759, .842, .085, .102, p.stance == kh::Stance::Flat);
        button(int(O::Slide), TEXT("KAY"), .654, .842, .085, .102);
        button(int(O::LeanL), TEXT("SOL"), .204, .333, .065, .089, p.lean < 0);
        button(int(O::LeanR), TEXT("SAĞ"), .279, .333, .065, .089, p.lean > 0);
        button(k::Pack, TEXT("ÇANTA"), .054, .874, .097, .084);
        button(int(O::Reload), TEXT("DOLDUR"), .663, .723, .081, .093);
        if (p.bombs)
            button(int(O::Grenade), TEXT("BOMBA"), .197, .887, .097, .073);
        int loot = g->nearest(p);
        if (loot >= 0 && g->phase == kh::Phase::Air)
            button(int(O::Use), FString::Printf(TEXT("AL   %s"), UTF8_TO_TCHAR(kh::weapons[g->dropType(loot)].id)),
                   .55, .364, .171, .107, true);
        for (int j = 0; j < 2; ++j)
            if (p.kit[j].type >= 0)
            {
                const auto &a = p.kit[j];
                const auto &gun = kh::weapons[a.type];
                button(k::weapon + j,
                       FString::Printf(TEXT("%s  %d/%d"), UTF8_TO_TCHAR(gun.id), a.bullets, p.reserve[gun.ammo]),
                       .333 + j * .155, .799, .149, .092, p.active == j);
            }
        if (p.heal || p.reload)
            label(p.heal ? TEXT("Tedavi") : TEXT("Dolduruluyor"), .5, .747, .046, amber);
    }
    rect(.337, .909, .298, .021, ink);
    rect(.337, .909, .298 * p.hp * .01, .021, p.hp < 31 ? amber : snow);
    if (p.boost > 0 && p.boost > g->clock)
        rect(.337, .938, .298 * (p.boost - g->clock) / 35, .008, amber);
}
