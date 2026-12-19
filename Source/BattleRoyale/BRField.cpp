#include "BRField.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"

namespace coast
{
static FVector point(kh::V p, double z)
{
    return FVector(p.x * 100, p.y * 100, z * 100);
}
static constexpr double deg = 180. / kh::pi;
static FString tag(const TCHAR *base, int n)
{
    return FString(base) + FString::FromInt(n);
}
static FQuat rot(double a, double pitch = 0, double bank = 0)
{
    return FRotator(pitch * deg, a * deg, bank * deg).Quaternion();
}
} // namespace coast
void FKHModel::Add(FVector V, FVector Normal, FColor RGB)
{
    P.Add(V);
    N.Add(Normal);
    UV.Add(FVector2D(V.X * .01, V.Y * .01));
    Tint.Add(FLinearColor::FromSRGBColor(RGB).ToFColor(false));
    FVector axis = FMath::Abs(Normal.Z) > .85 ? FVector::RightVector : FVector::UpVector;
    Tangents.Emplace(FVector::CrossProduct(axis, Normal).GetSafeNormal(), false);
}
ABRField::ABRField()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Field")));
    auto *sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Evening"));
    sun->SetupAttachment(RootComponent);
    sun->SetMobility(EComponentMobility::Movable);
    sun->SetRelativeRotation(FRotator(-32, 127, 0));
    sun->SetIntensity(5.1f);
    sun->SetLightColor(FLinearColor(1.f, .83f, .66f));
    sun->SetAtmosphereSunLight(true);
    auto *air = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Air"));
    air->SetupAttachment(RootComponent);
    auto *fill = CreateDefaultSubobject<USkyLightComponent>(TEXT("Sky"));
    fill->SetupAttachment(RootComponent);
    fill->SetMobility(EComponentMobility::Movable);
    fill->SetIntensity(.76f);
    auto *fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("SeaHaze"));
    fog->SetupAttachment(RootComponent);
    fog->SetFogDensity(.017f);
    fog->SetStartDistance(3400.f);
}
void ABRField::BeginPlay()
{
    Super::BeginPlay();
    Surface = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/KH/M_Field.M_Field"));
    InitKit();
}
void ABRField::InitKit()
{
    TArray<uint8> bin;
    if (!FFileHelper::LoadFileToArray(bin, *(FPaths::ProjectContentDir() / TEXT("Field/Kit.khm"))) || bin.Num() < 8)
        return;
    FMemoryReader rd(bin, true);
    uint32 magic = 0, count = 0;
    rd << magic << count;
    if (magic != 0x374D484B || count != 60)
        return;
    for (uint32 k = 0; k < count; ++k)
    {
        ANSICHAR name[25] = {};
        uint32 n = 0, m = 0;
        rd.Serialize(name, 24);
        rd << n << m;
        if (rd.IsError() || n > 65535 || m > 1000000 || m % 3 ||
            rd.TotalSize() - rd.Tell() < int64(n) * 19 + int64(m) * 2)
            return;
        FKHModel &mesh = Models.Add(FString(UTF8_TO_TCHAR(name)));
        for (uint32 j = 0; j < n; ++j)
        {
            float xyz[3];
            int8 normal[3];
            uint8 colour[4];
            rd.Serialize(xyz, 12);
            rd.Serialize(normal, 3);
            rd.Serialize(colour, 4);
            mesh.Add(FVector(xyz[0], xyz[1], xyz[2]), FVector(normal[0], normal[1], normal[2]).GetSafeNormal(),
                     FColor(colour[0], colour[1], colour[2]));
        }
        mesh.Faces.Reserve(m);
        for (uint32 j = 0; j < m; ++j)
        {
            uint16 ix = 0;
            rd << ix;
            if (ix >= n)
                return;
            mesh.Faces.Add(ix);
        }
    }
    ValidKit = !rd.IsError() && rd.Tell() == rd.TotalSize();
    auto plane = [this](const TCHAR *key, FColor c) {
        auto &m = Models.Add(FString(key));
        for (int y : {-1, 1})
            for (int x : {-1, 1})
                m.Add(FVector(50 * x, 50 * y, 0), FVector::UpVector, c);
        m.Faces = {0, 2, 1, 1, 2, 3};
    };
    plane(TEXT("Ocean"), FColor(36, 97, 113));
    plane(TEXT("Asphalt"), FColor(89, 91, 87));
    plane(TEXT("Paint"), FColor(222, 207, 165));
}
UProceduralMeshComponent *ABRField::NewSection()
{
    auto *m = NewObject<UProceduralMeshComponent>(this);
    m->SetupAttachment(RootComponent);
    m->SetMobility(EComponentMobility::Movable);
    m->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    m->SetGenerateOverlapEvents(false);
    m->SetCanEverAffectNavigation(false);
    m->RegisterComponent();
    return m;
}
void ABRField::Upload(UProceduralMeshComponent *section, const FKHModel &data)
{
    section->CreateMeshSection(0, data.P, data.Faces, data.N, data.UV, data.Tint, data.Tangents, false);
    if (Surface)
        section->SetMaterial(0, Surface);
    else if (auto *fallback = LoadObject<UMaterialInterface>(
                 nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
    {
        auto *tint = UMaterialInstanceDynamic::Create(fallback, this);
        if (!data.Tint.IsEmpty())
            tint->SetVectorParameterValue(TEXT("Color"), data.Tint[0].ReinterpretAsLinear());
        section->SetMaterial(0, tint);
    }
}
void ABRField::Put(int32 key, const FString &name, FVector p, FQuat rotation, FVector scale)
{
    FKHInstance &entry = Items.FindOrAdd(key);
    if (!entry.Part || entry.Type != name)
    {
        FKHModel *model = Models.Find(name);
        if (!model)
            return;
        if (!entry.Part)
            entry.Part = NewSection();
        Upload(entry.Part, *model);
        entry.Type = name;
        entry.Part->SetCastShadow(name != TEXT("Ocean") && name != TEXT("Asphalt") && name != TEXT("Paint"));
    }
    entry.Stamp = Frame;
    entry.Part->SetWorldTransform(FTransform(rotation, p, scale));
    if (!entry.Part->IsVisible())
        entry.Part->SetVisibility(true);
}
void ABRField::Conclude()
{
    for (auto it = Items.CreateIterator(); it; ++it)
    {
        auto &e = it.Value();
        if (e.Stamp == Frame)
            continue;
        if (!e.Part)
        {
            it.RemoveCurrent();
            continue;
        }
        if (e.Part->IsVisible())
            e.Part->SetVisibility(false);
        if (Frame - e.Stamp > 120)
        {
            e.Part->DestroyComponent();
            it.RemoveCurrent();
        }
    }
}
void ABRField::Landscape(const kh::Region &m, kh::V origin)
{
    using namespace coast;
    const int size = 16;
    double edge = m.radius * 2 / size;
    if (CurrentMap != m.id)
    {
        for (auto *mesh : Tiles)
            mesh->DestroyComponent();
        CurrentMap = m.id;
        Tiles.Reset();
        Detail.Init(0, size * size);
        for (int k = 0; k < size * size; k++)
        {
            auto *mesh = NewSection();
            mesh->SetCastShadow(false);
            Tiles.Add(mesh);
        }
    }
    for (int k = 0; k < size * size; k++)
    {
        kh::V base{edge * (k % size) - m.radius, edge * (k / size) - m.radius};
        double d = (origin - base - kh::V{edge * .5, edge * .5}).len();
        int n = d < edge * 1.6 ? 64 : d < edge * 3 ? 24 : 8;
        if (Detail[k] == n)
            continue;
        Detail[k] = n;
        FKHModel mesh;
        for (int y = 0; y <= n; ++y)
            for (int x = 0; x <= n; ++x)
            {
                kh::V pos = base + kh::V{double(x), double(y)} * (edge / n);
                double h = m.ground(pos);
                bool road = (std::abs(pos.y) < 4.5 || std::abs(pos.x) < 4.5);
                int noise = int(11 * std::sin(.078 * pos.x) * std::cos(.061 * pos.y));
                FColor c = road     ? FColor(92, 89, 79)
                           : h < 1. ? FColor(179, 157, 111)
                           : h > 75 ? FColor(105 + noise, 108 + noise, 99)
                                    : FColor(98 + noise, 112 + noise, 64 + noise);
                FVector normal(h - m.ground(pos + kh::V{1, 0}), h - m.ground(pos + kh::V{0, 1}), 1);
                int i = mesh.P.Num();
                mesh.Add(point(pos, h), normal.GetSafeNormal(), c);
                if (x && y)
                    mesh.Faces.Append({i - n - 2, i - 1, i - n - 1, i - n - 1, i - 1, i});
            }
        // Skirts cover transitions between different terrain resolutions.
        for (int s = 0; s < 4; ++s)
        {
            for (int j = 0; j <= n; ++j)
            {
                int v = s < 2 ? s * (n + 1) * n + j : j * (n + 1) + (s - 2) * n;
                int t = mesh.P.Num();
                FVector bottom = mesh.P[v] - FVector(0, 0, 1400);
                mesh.Add(bottom, FVector::UpVector, FColor(72, 82, 53));
                if (j)
                {
                    int prev = v - (s < 2 ? 1 : n + 1);
                    mesh.Faces.Append({prev, t - 1, v, v, t - 1, t});
                }
            }
        }
        Upload(Tiles[k], mesh);
    }
    Put(7000, TEXT("Ocean"), FVector::ZeroVector, FQuat::Identity, FVector(11000, 11000, 1));
    Put(7001, TEXT("Asphalt"), point(m.runway, 1.28), FQuat::Identity, FVector(32, 206, 1));
    for (int i = 0; i < 13; ++i)
        Put(7010 + i, TEXT("Paint"), point(m.runway + kh::V{0., (i - 6) * 15.}, 1.31), FQuat::Identity,
            FVector(.45, 6, 1));
    for (int i = 0; i < int(m.names.size()); ++i)
    {
        auto p = m.names[i].pos;
        if ((p - origin).len() > 650)
            continue;
        Put(7100 + i, TEXT("Asphalt"), point(p, 1.266), FQuat::Identity, FVector(190, 8, 1));
        Put(7200 + i, TEXT("Asphalt"), point(p, 1.265), FQuat::Identity, FVector(8, 190, 1));
    }
}
void ABRField::Populate(const kh::Game &g, kh::V origin, double altitude)
{
    using namespace coast;
    const auto &m = g.map;
    Landscape(m, origin);
    for (int j = 0; j < int(m.props.size()); ++j)
    {
        const auto &a = m.props[j];
        double d = (origin - a.p).len2();
        if (d > 580. * 580. || (d > 265. * 265. && (a.shape == kh::Shape::Pine || a.shape == kh::Shape::Stone)))
            continue;
        FString name;
        switch (a.shape)
        {
        case kh::Shape::Cabin:
            name = TEXT("House");
            break;
        case kh::Shape::Shed:
            name = TEXT("Hall");
            break;
        case kh::Shape::Cargo:
            name = tag(TEXT("Container"), a.style);
            break;
        case kh::Shape::Pine:
            name = tag(TEXT("Pine"), a.style);
            break;
        case kh::Shape::Stone:
            name = TEXT("Stone");
            break;
        case kh::Shape::Crane:
            name = TEXT("DockCrane");
            break;
        default:
            name = TEXT("Bridge");
            break;
        }
        Put(10000 + j, name, point(a.p, a.z), a.shape == kh::Shape::Pine ? rot(j * 1.6) : FQuat::Identity,
            FVector(a.scale));
    }
    for (int j = 0; j < int(g.garage.size()); ++j)
    {
        const auto &c = g.garage[j];
        if (c.driver == -2 || (c.p - origin).len2() > 360. * 360.)
            continue;
        double z = m.land(c.p);
        double tilt = std::atan2(m.land(c.p + kh::fwd(c.yaw)) - z, 1.);
        Put(5000 + j, UTF8_TO_TCHAR(kh::cars[c.kind]), point(c.p, z),
            rot(c.yaw, tilt, c.kind == 0 ? c.steer * c.speed * .008 : 0));
    }
    if (altitude < 100)
        for (int j = 0; j < int(m.sites.size()); ++j)
        {
            auto p = m.sites[j].p;
            if (g.used[j] == 127 || (p - origin).len2() > 60. * 60.)
                continue;
            FVector loc = point(p, m.land(p));
            Put(20000 + j, TEXT("Crate"), loc);
            if (!(g.used[j] & 1))
                Put(21000 + j, UTF8_TO_TCHAR(kh::weapons[g.dropType(j)].id), loc + FVector(-11, 0, 69),
                    rot(.14, 0, 1.57));
            if (!(g.used[j] & 8))
                Put(22000 + j, TEXT("Medic"), loc + FVector(12, 59, 0));
            if (!(g.used[j] & 16))
                Put(23000 + j, TEXT("Fuel"), loc + FVector(33, 60, 0));
        }
    if (g.clock >= 0 && g.clock < g.trip + .5)
        Put(6200, TEXT("Atlas"), point(g.flight(), 336), rot(-.27));
}
void ABRField::Human(int32 key, const kh::Player &p, double t, bool preview)
{
    using namespace coast;
    const int style = p.outfit;
    bool flat = p.stance == kh::Stance::Flat, low = p.stance == kh::Stance::Low;
    bool air = p.mode == kh::Mode::Dive || p.mode == kh::Mode::Chute;
    bool bike = p.mode == kh::Mode::Driving;
    FVector root = point(p.pos, p.z);
    FQuat facing = rot(p.yaw);
    double stride = air || bike ? 0 : std::sin(p.walk * 2.76) * (low ? 14 : 24);
    double tilt = flat ? -1.49 : p.mode == kh::Mode::Dive ? -1.17 : low || bike ? -.32 : -.075;
    FVector hip(0, 0, flat ? 23 : low ? 57 : bike ? 65 : 91.5 + 1.6 * std::sin(p.walk * 5.52));
    FQuat bend = rot(0, tilt, p.lean * .32);
    auto loc = [&](FVector v) { return root + facing.RotateVector(v); };
    auto torso = [&](FVector v) { return hip + bend.RotateVector(v); };
    auto segment = [&](int id, const TCHAR *name, FVector a, FVector b, double length) {
        FVector d = b - a;
        FQuat r = FQuat::FindBetweenNormals(FVector::DownVector, d.GetSafeNormal());
        Put(key + id, tag(name, style), loc(a), facing * r, FVector(1, 1, d.Size() / length));
    };
    Put(key, tag(TEXT("Body"), style), loc(hip), facing * bend);
    Put(key + 1, tag(TEXT("Head"), style), loc(torso({2, 0, 52})), facing * rot(0, p.pitch * .65, p.lean * .22));
    bool armed = p.gun() >= 0 && !air && !bike;
    FVector grip = torso({32, 15, 38});
    FQuat aim = rot(preview ? -.76 : 0, preview ? -.35 : p.pitch + p.recoil);
    for (int s : {-1, 1})
    {
        int idx = s == 1 ? 2 : 6;
        FVector start = hip + FVector(0, s * 10, 0);
        FVector knee = flat          ? FVector(-39, s * 14, 17)
                       : low || bike ? FVector(36, s * 18, 36)
                                     : FVector(7 + s * stride * .6, s * 12, 49);
        FVector ankle = flat   ? FVector(-82, s * 18, 12)
                        : low  ? FVector(-6, s * 16, 4)
                        : bike ? FVector(8, s * 20, 2)
                               : FVector(stride * s, s * 15, 2 + std::max(0., s * stride * .38) + (air ? 24 : 0));
        segment(idx, TEXT("Thigh"), start, knee, 42.6);
        segment(idx + 1, TEXT("Boot"), knee, ankle, 49);
        FVector shoulder = torso({5, 22. * s, 41});
        FVector elbow = torso({18, 32. * s, 17});
        FVector hand = armed ? grip + aim.RotateVector(s == 1 ? FVector(1, 0, -6) : FVector(33, -5, 1))
                             : torso({14. - stride * s, 23. * s, -5});
        if (air)
        {
            elbow = torso({9, 47. * s, 47});
            hand = torso({13, 54. * s, 74});
        }
        if (bike)
            hand = torso({44, 24. * s, 28});
        if (flat)
            elbow.Z = 12;
        segment(idx + 2, TEXT("Arm"), shoulder, elbow, 31);
        segment(idx + 3, TEXT("Glove"), elbow, hand, 31);
    }
    if (armed)
    {
        Put(key + 10, UTF8_TO_TCHAR(kh::weapons[p.gun()].id), loc(grip), facing * aim);
        if (p.lens())
            Put(key + 11, tag(TEXT("Scope"), p.lens()), loc(grip + aim.RotateVector(FVector(8, 0, 10))),
                facing * aim);
    }
    if (p.mode == kh::Mode::Chute)
        Put(key + 12, TEXT("Parachute"), root, facing);
}
void ABRField::Lobby(ACameraActor *eye, int32 suit, int32 guests)
{
    using namespace coast;
    ++Frame;
    if (CurrentMap != -1)
    {
        for (auto *tile : Tiles)
            tile->DestroyComponent();
        Tiles.Reset();
        CurrentMap = -1;
    }
    Put(9000, TEXT("Asphalt"), FVector::ZeroVector, FQuat::Identity, FVector(140, 140, 1));
    Put(9001, TEXT("Rover"), FVector(-260, -252, 0), rot(.22));
    Put(9002, TEXT("Enduro"), FVector(100, 197, 0), rot(-.67));
    Put(9003, TEXT("DockCrane"), FVector(-3500, -430, 0), rot(.27));
    Put(9004, TEXT("Hall"), FVector(-2400, -1700, 0));
    for (int j = 0; j < 9; ++j)
        Put(9100 + j, tag(TEXT("Container"), j % 3), FVector(-1600, -1840 + 420 * j, 0), rot(.39));
    kh::Player man;
    man.outfit = suit;
    man.active = 0;
    man.kit[0] = {suit, 30, 4};
    man.yaw = .28 + .09 * std::sin(GetWorld()->GetTimeSeconds() * .47);
    int count = 1;
    for (int pack = guests; pack > 0; pack >>= 4)
        ++count;
    for (int i = 0; i < count; ++i)
    {
        if (i)
        {
            man.outfit = (guests & 15) - 1;
            guests >>= 4;
            man.kit[0].type = man.outfit;
        }
        man.pos = {i ? -.56 : 0., (i - (count - 1) * .5) * .90};
        Human(9200 + i * 20, man, 0, true);
    }
    eye->SetActorLocationAndRotation(FVector(388 + 23 * (count - 1), 62, 110), FRotator(-2, -170, 0));
    eye->GetCameraComponent()->SetFieldOfView(64);
    Conclude();
}
void ABRField::Audio(bool gun, double volume)
{
    auto *wave = NewObject<USoundWaveProcedural>(this);
    wave->SetSampleRate(22050);
    wave->NumChannels = 1;
    wave->Duration = gun ? .26f : .11f;
    wave->bLooping = false;
    TArray<int16> signal;
    FRandomStream stream(Frame);
    for (int j = 0; j < int(wave->Duration * 22050); ++j)
    {
        double t = j / 22050.;
        double w = std::sin(t * (gun ? 790 : 378) * std::exp(-t * 3.)) + .72 * stream.FRandRange(-1.f, 1.f);
        signal.Add(int16(w * 16600 * std::exp(-t * (gun ? 18 : 40))));
    }
    wave->QueueAudio(reinterpret_cast<uint8 *>(signal.GetData()), signal.Num() * 2);
    if (auto *sound = UGameplayStatics::SpawnSound2D(this, wave, float(volume)))
        sound->StopDelayed(wave->Duration + .02f);
}
void ABRField::Display(ACameraActor *eye, const kh::Game &g, int32 id, double yaw, double pitch, bool ads, bool fps,
                       bool sound)
{
    using namespace coast;
    ++Frame;
    const auto &me = g.roster[id];
    auto mode = me.mode;
    if (g.clock < RecentShot - 1 || g.clock < RecentStep - 1)
        RecentShot = RecentStep = -100;
    bool plane = mode == kh::Mode::Plane, car = mode == kh::Mode::Driving;
    bool direct = mode == kh::Mode::Foot && (fps || ads);
    Populate(g, me.pos, me.z - g.map.land(me.pos));
    double lastShot = RecentShot, lastStep = RecentStep, volume = 0, foot = 0;
    TArray<TPair<double, int32>> nearList;
    for (int j = 0; j < kh::slots; ++j)
    {
        const auto &o = g.roster[j];
        if (o.hp <= 0 || o.mode == kh::Mode::Plane)
            continue;
        double d = (o.pos - me.pos).len();
        if (o.shot > RecentShot && d < 340 && g.clock - o.shot < .23)
        {
            lastShot = FMath::Max(lastShot, o.shot);
            volume = FMath::Max(volume, 1. / (1. + d * .037));
        }
        if (o.step > RecentStep && d < 32 && g.clock - o.step < .18)
        {
            lastStep = FMath::Max(lastStep, o.step);
            foot = FMath::Max(foot, .26 / (1. + d * .09));
        }
        if (j == id && direct)
            continue;
        if (o.seat >= 0 && g.garage[o.seat].kind != 0)
            continue;
        if (d < 490)
            nearList.Emplace(d, j);
    }
    if (sound && volume > .001)
        Audio(true, volume);
    if (sound && foot > .001)
        Audio(false, foot);
    RecentShot = lastShot;
    RecentStep = lastStep;
    nearList.Sort([](const auto &a, const auto &b) { return a.Key < b.Key; });
    int limit = g.phase == kh::Phase::Warm ? 18 : nearList.Num();
    for (int i = 0; i < FMath::Min(limit, nearList.Num()); ++i)
    {
        int k = nearList[i].Value;
        Human(32 * k, g.roster[k], g.clock);
    }
    double angle = plane ? -.27 : yaw;
    double slope = plane                                               ? -.46
                   : mode == kh::Mode::Dive || mode == kh::Mode::Chute ? pitch - .52
                                                                       : pitch + me.recoil;
    auto turn = rot(angle, slope);
    double offset = direct ? 0 : car ? 878 : plane ? 3730 : mode == kh::Mode::Chute ? 980 : 338;
    double height = plane ? 1 : car ? 2.62 : me.height();
    FVector focus = point(me.pos, me.z + height);
    FVector boom = turn.RotateVector(FVector(-offset,
                                             direct         ? me.lean * 27
                                             : plane || car ? 0
                                                            : 57,
                                             direct ? 0
                                             : car  ? 140
                                                    : 37));
    FVector cam = focus + boom;
    if (mode == kh::Mode::Foot && !direct)
    {
        for (int n = 0; n < 12; ++n)
        {
            if (g.map.clear(me.pos, focus.Z / 100, {cam.X / 100, cam.Y / 100}, cam.Z / 100))
                break;
            boom *= .76;
            cam = focus + boom;
        }
        cam.Z = FMath::Max(cam.Z, 100 * g.map.land({cam.X / 100, cam.Y / 100}) + 20);
    }
    eye->SetActorLocationAndRotation(cam, turn);
    eye->GetCameraComponent()->SetFieldOfView(
        ads && direct ? float(2 * deg * std::atan(1. / FMath::Max(1.44, double(me.lens())))) : 89.f);
    Conclude();
}
