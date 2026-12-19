// Kül Hattı. Authoritative fixed-step rules shared between Unreal and headless tests.
// Coordinates in metres. No device-reported positions, damage, loot grants or outcomes.
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cmath>
#include <vector>
namespace kh
{
constexpr double pi = 3.141592653589793;
constexpr int slots = 100, gunCount = 9;
inline double clamp(double x, double lo, double hi)
{
    return x < lo ? lo : (x > hi ? hi : x);
}
struct V
{
    double x = 0, y = 0;
    V operator+(V q) const { return {x + q.x, y + q.y}; }
    V operator-(V q) const { return {x - q.x, y - q.y}; }
    V operator*(double v) const { return {x * v, y * v}; }
    double len2() const { return x * x + y * y; }
    double len() const { return std::sqrt(len2()); }
    double dot(V q) const { return x * q.x + y * q.y; }
    V unit() const { return *this * (1 / std::max(.0001, len())); }
};
inline V fwd(double a)
{
    return {std::cos(a), std::sin(a)};
}
inline V side(double a)
{
    return {-std::sin(a), std::cos(a)};
}
inline double angle(V v)
{
    return std::atan2(v.y, v.x);
}
inline double delta(double a)
{
    return std::remainder(a, 2 * pi);
}
struct Rand
{
    uint32_t x;
    double next()
    {
        x = x * 1664525u + 1013904223u;
        return double(x >> 8) / 16777216.;
    }
    double jitter(double size) { return (next() - .5) * 2 * size; }
};
enum class Phase : uint8_t
{
    Lobby,
    Warm,
    Air,
    Final
};
enum class Mode : uint8_t
{
    Foot,
    Plane,
    Dive,
    Chute,
    Driving,
    Out
};
enum class Stance : uint8_t
{
    Up,
    Low,
    Flat
};
enum class Operation : uint8_t
{
    None,
    Jump,
    Crouch,
    Prone,
    Reload,
    Use,
    Scope,
    Kit,
    Energy,
    Seat,
    Swap,
    Fist,
    Ping,
    Unping,
    Grenade,
    LeanL,
    LeanR,
    Slide
};
enum class Shape : uint8_t
{
    Cabin,
    Shed,
    Cargo,
    Pine,
    Stone,
    Crane,
    Bridge
};
struct Weapon
{
    const char *id;
    int mag, ammo;
    double dt, damage, range, velocity, kick, spread, reload;
    bool automatic;
};
inline constexpr Weapon weapons[gunCount] = {{"M416", 30, 0, .093, 35, 240, 820, .012, .005, 1.9, true},
                                             {"AKM", 30, 1, .114, 47, 218, 696, .021, .008, 2.1, true},
                                             {"SCARL", 30, 0, .102, 39, 236, 768, .014, .005, 2.2, true},
                                             {"M249", 100, 0, .081, 38, 256, 790, .018, .009, 4.9, true},
                                             {"AWM", 5, 2, 1.47, 119, 548, 935, .049, .0012, 3.2, false},
                                             {"M24", 5, 1, 1.19, 89, 460, 881, .035, .0014, 2.85, false},
                                             {"P92", 15, 3, .191, 29, 79, 350, .009, .011, 1.2, false},
                                             {"Sahil9", 35, 3, .069, 25, 118, 385, .011, .012, 1.8, true},
                                             {"Tufan12", 6, 4, .74, 16, 55, 366, .043, .049, 2.7, false}};
inline constexpr int zooms[] = {3, 4, 6, 8};
inline constexpr const char *cars[] = {"Enduro", "Sedan", "Rover", "Sentinel", "Strider", "Tracked"};
inline constexpr const char *ammoNames[] = {"5.56", "7.62", ".300", "9 mm", "12 GA"};
struct ZoneName
{
    const char *label;
    V pos;
};
struct Prop
{
    Shape shape;
    V p;
    double z, scale;
    int style;
};
struct Box
{
    V p, h;
    double base, roof;
};
struct Site
{
    V p;
    int order;
};
struct Car
{
    V p;
    double yaw = 0, speed = 0, steer = 0, wear = 0;
    int kind = 0, driver = -1, rounds = 14;
};
struct Region
{
    int id = 0;
    double radius = 2000, span = 1800;
    V runway, port;
    std::vector<Prop> props;
    std::vector<Site> sites;
    std::vector<ZoneName> names;
    std::vector<Box> walls;
    std::vector<Car> vehicles;
    static constexpr int Dim = 66;
    std::array<std::vector<int>, Dim * Dim> cells;
    int ix(double a) const { return int(clamp(std::floor(a / 64) + 33, 0, Dim - 1)); }
    int cell(V p) const { return ix(p.x) * Dim + ix(p.y); }
    double coast(double x) const { return radius * (.732 + .050 * std::sin(x * .006) + .025 * std::sin(.012 * x)); }
    double river(double y) const { return -.31 * radius + .044 * radius * std::sin(y * .005); }
    double riverWidth() const { return id ? 21. : 33.; }
    bool bridge(V p) const { return std::abs(p.y) < 4.46 && std::abs(p.x - river(p.y)) < riverWidth() + 15; }
    double ground(V p) const
    {
        double r = radius;
        double v = std::min(coast(p.x) - p.y, std::abs(p.x - river(p.y)) - riverWidth());
        if (bridge(p))
            v = std::max(v, 9.);
        double rolling = 1.8 + std::abs(4.4 * std::sin(p.y * .007) + 3.2 * std::sin(p.x * .008)) +
                         std::max(0., p.x / r - .06) * std::max(0., -p.y / r + .52) * 136;
        double edge = clamp((v + 2.) * .24, -5., 6.);
        double z = v < 19 ? edge : std::min(rolling, edge + .13 * (v - 19));
        if (v >= 0)
            z = std::max(.47, z);
        for (const ZoneName &district : names)
        {
            double d = (p - district.pos).len();
            if (d < 165 && v > 0)
            {
                double t = clamp((d - 118.) / 47., 0, 1);
                z = (1 - t) * 1.25 + z * t;
            }
        }
        if (bridge(p))
            z = 1.25;
        return z;
    }
    double land(V p) const { return std::max(0., ground(p)); }
    bool wet(V p) const { return !bridge(p) && (p.y > coast(p.x) || std::abs(p.x - river(p.y)) < riverWidth()); }
    void wall(V p, V h, double bottom, double height)
    {
        int idx = (int)walls.size();
        walls.push_back({p, h, bottom, bottom + height});
        for (int x = ix(p.x - h.x - 3); x <= ix(p.x + h.x + 3); ++x)
            for (int y = ix(p.y - h.y - 3); y <= ix(p.y + h.y + 3); ++y)
                cells[x * Dim + y].push_back(idx);
    }
    bool solid(V p, double z, double width = .34) const
    {
        if (std::abs(p.x) > radius - width || std::abs(p.y) > radius - width)
            return true;
        for (int i : cells[cell(p)])
        {
            const auto &w = walls[i];
            if (z < w.roof && z >= w.base - .5 && std::abs(w.p.x - p.x) < w.h.x + width &&
                std::abs(w.p.y - p.y) < w.h.y + width)
                return true;
        }
        return false;
    }
    bool clear(V a, double z, V b, double zz) const
    {
        V d = b - a;
        int n = 1 + int(d.len() / 12);
        int prev = -1;
        for (int k = 0; k <= n; ++k)
        {
            double t = double(k) / n;
            V p = a + d * t;
            if (k && k < n && land(p) > z + (zz - z) * t + .09)
                return false;
            int c = cell(p);
            if (c == prev)
                continue;
            prev = c;
            for (int i : cells[c])
            {
                const auto &w = walls[i];
                if (std::min(z, zz) > w.roof)
                    continue;
                double lo = 0, hi = 1;
                auto slab = [&](double v, double dir, double half) {
                    if (std::abs(dir) < 1.e-8)
                        return std::abs(v) < half;
                    double u = (-half - v) / dir, h = (half - v) / dir;
                    lo = std::max(lo, std::min(u, h));
                    hi = std::min(hi, std::max(u, h));
                    return hi >= lo;
                };
                if (slab(a.x - w.p.x, d.x, w.h.x) && slab(a.y - w.p.y, d.y, w.h.y) &&
                    slab(z - (w.base + w.roof) * .5, zz - z, (w.roof - w.base) * .5))
                    return false;
            }
        }
        return true;
    }
    V open(V p, double width = .36) const
    {
        p.x = clamp(p.x, -radius + 4, radius - 4);
        p.y = clamp(p.y, -radius + 4, radius - 4);
        for (int i = 0; i < 550; ++i)
        {
            V v = p + fwd(i * 2.39996) * (i * .135);
            if (!wet(v) && !solid(v, land(v) + .2, width))
                return v;
        }
        return runway;
    }
    void build(int choice)
    {
        id = choice == 1;
        radius = id ? 1000 : 2000;
        span = id ? 900 : 1800;
        props.clear();
        walls.clear();
        vehicles.clear();
        names.clear();
        sites.clear();
        for (auto &c : cells)
            c.clear();
        Rand random{uint32_t(id + 191)};
        runway = {-.71 * radius, -.42 * radius};
        port = {.24 * radius, coast(.24 * radius) - 92};
        names = {{"PIST", runway},
                 {"DIS LIMAN", port},
                 {"FENER", {-.7 * radius, .4 * radius}},
                 {"KARAKOL", {.48 * radius, -.22 * radius}},
                 {"DOKUMA", {.1 * radius, .063 * radius}},
                 {"SEDIR", {.714 * radius, .353 * radius}},
                 {"BATI KOY", {-.19 * radius, -.63 * radius}}};
        if (!id)
        {
            names.push_back({"GECIT", {.76 * radius, -.71 * radius}});
            names.push_back({"CIFTLIK", {-.58 * radius, -.057 * radius}});
        }
        auto put = [&](Shape k, V p, double sc = 1, int style = 0) { props.push_back({k, p, land(p), sc, style}); };
        auto stock = [&](V p) {
            if (!wet(p) && !solid(p, land(p) + .1))
                sites.push_back({p, (int)sites.size()});
        };
        auto car = [&](V p, int type) {
            vehicles.push_back({type == 4 ? p : open(p, 2.3), 0, 0, 0, 0, type, -1, 14});
        };
        for (int i = 0; i < (int)names.size(); ++i)
        {
            V town = names[i].pos;
            for (int u = -3; u <= 3; ++u)
                for (int v = -3; v <= 3; ++v)
                {
                    V p = town + V{u * 28., v * 26.};
                    if (!u || !v || (i == 0 && std::abs(u) < 2) || (i == 1 && u > 0) || wet(p) ||
                        std::abs(p.x - river(p.y)) < riverWidth() + 12 || p.y > coast(p.x) - 12)
                        continue;
                    double z = land(p);
                    bool shed = (u == -3 && v == 2) || (i == 1 && u == -1 && v == -2);
                    put(shed ? Shape::Shed : Shape::Cabin, p, 1, int(random.next() * 4));
                    double wide = shed ? 8 : 4, deep = shed ? 12 : 5;
                    // Cabin ridge follows Y after conversion from the Blender stage. Through-doors lie on the X
                    // axis.
                    if (!shed)
                    {
                        for (int s : {-1, 1})
                        {
                            wall(p + V{0, deep * s}, {wide, .14}, z, 3.35);
                            for (int k : {-1, 1})
                                wall(p + V{wide * s, 3.15 * k}, {.14, 1.85}, z, 3.35);
                        }
                    }
                    else
                        for (int s : {-1, 1})
                        {
                            wall(p + V{wide * s, 0}, {.16, deep}, z, 5.5);
                            for (int k : {-1, 1})
                                wall(p + V{5.5 * k, deep * s}, {2.63, .15}, z, 5.5);
                        }
                    stock(p);
                    if (shed)
                    {
                        stock(p + V{0, 6});
                        stock(p - V{0, 6});
                    }
                }
            for (int k = 0; k < 4; ++k)
                car(town + V{-46. + k * 16, 5.}, k);
            if (i == 1 || i == 3)
                car(town + V{0, 51}, 5);
        }
        for (int i = 0; i < 6; ++i)
            for (int k = -4; k <= 4; ++k)
            {
                V p = port + V{24. + i * 10., k * 12.};
                if (wet(p) || k == 0)
                    continue;
                put(Shape::Cargo, p, 1, (i + k + 6) % 3);
                wall(p, {3.05, 1.26}, land(p), 2.6);
                if ((i + k) % 3 == 0)
                {
                    props.push_back({Shape::Cargo, p, land(p) + 2.6, 1, (i + 2) % 3});
                    walls.back().roof += 2.6;
                }
                if (i % 2 == 0)
                    stock(p + V{0, 3});
            }
        for (int s : {-1, 1})
        {
            put(Shape::Crane, port + V{42. * s, 67});
            double x = port.x + 34. * s;
            car({x, coast(x) + 5}, 4);
            car({river(0) + riverWidth() * .42, 77. * s}, 4);
        }
        for (int k = -2; k <= 2; ++k)
            props.push_back({Shape::Bridge, {river(0) + k * 26., 0}, 1.25, 1, 0});
        for (int i = 0; i < (id ? 1750 : 3700); ++i)
        {
            V p = {random.jitter(radius - 8), random.jitter(radius - 8)};
            if (wet(p) || std::abs(p.y) < 13 || std::abs(p.x) < 11)
                continue;
            bool free = true;
            for (const ZoneName &n : names)
                if ((p - n.pos).len2() < 129 * 129)
                    free = false;
            if (!free)
                continue;
            bool tree = random.next() > .18;
            double size = .67 + random.next() * .84;
            put(tree ? Shape::Pine : Shape::Stone, p, size, i % 3);
            double w = (tree ? .22 : 1.26) * size;
            wall(p, {w, w}, land(p) - .35, (tree ? 8 : 1.66) * size);
        }
    }
};

struct Pad
{
    double move = 0, strafe = 0, yaw = 0, pitch = 0;
    bool trigger = false, ads = false, sprint = false;
};
struct Loadout
{
    int type = -1, bullets = 0, glass = 0;
};
struct Player
{
    V pos, mark, goal;
    double z = 0, yaw = 0, pitch = 0, hp = 100, climb = 0, fall = 0, walk = 0, nextShot = 0, heal = 0, boost = 0,
           reload = 0, step = -100, shot = -100;
    double brain = -31, launch = 0, dropped = 0, recoil = 0, slide = 0, lean = 0, jumpTime = -100, hit = -100,
           lastInput = 0;
    bool human = false, hasMark = false, fired = false;
    int team = -1, outfit = 0, seat = -1, score = 0, target = -1, med = 0, energy = 0, bombs = 0, active = -1,
        rank = 0;
    Mode mode = Mode::Foot;
    Stance stance = Stance::Up;
    Pad pad;
    Loadout kit[2];
    std::array<int, 5> reserve{};
    int optics = 0;
    int gun() const { return active < 0 ? -1 : kit[active].type; }
    int lens() const { return active < 0 ? 0 : kit[active].glass; }
    double height() const { return stance == Stance::Flat ? .43 : (stance == Stance::Low ? 1.08 : 1.61); }
};
struct Blast
{
    V p;
    double t;
    int src;
};
struct Bullet
{
    V p, dir;
    double z, pitch, time, damage, speed, remaining;
    int src;
};
struct Game
{
    Region map;
    Rand rng{17};
    std::array<Player, slots> roster;
    std::vector<Car> garage;
    std::vector<int> used;
    std::vector<Blast> bombs;
    std::vector<Bullet> traces;
    double clock = 0, range = 0, trip = 0;
    int living = slots, winning = -1, humans = 0;
    Phase phase = Phase::Lobby;
    V circle;
    void start(int region, uint32_t seed = 7)
    {
        map.build(region);
        garage = map.vehicles;
        used.assign(map.sites.size(), 0);
        rng.x = seed;
        bombs.clear();
        traces.clear();
        clock = -30;
        phase = Phase::Warm;
        living = slots;
        humans = 0;
        winning = -1;
        circle = {0, 0};
        range = 1.46 * map.radius;
        trip = map.id ? 29 : 49;
        for (int i = 0; i < slots; ++i)
        {
            Player &p = roster[i];
            p = Player();
            p.outfit = i % 4;
            p.team = 1000 + i;
            p.pos = map.runway + V{(i % 10 - 4.5) * 2.46, (i / 10 - 4.5) * 2.48};
            p.z = map.land(p.pos);
            p.goal = map.sites[size_t(rng.next() * map.sites.size())].p;
            p.launch = trip * clamp((p.goal.x / map.radius + 1.) * .5 + rng.jitter(.032), .03, .97);
        }
    }
    int connect(int clothing, int squad = -1)
    {
        if (phase != Phase::Warm)
            return -1;
        for (int i = 0; i < slots; ++i)
            if (!roster[i].human)
            {
                Player &p = roster[i];
                p.human = true;
                p.pad = {};
                p.fired = false;
                p.team = squad < 0 ? 2000 + i : squad;
                p.outfit = std::max(0, std::min(3, clothing));
                ++humans;
                return i;
            }
        return -1;
    }
    void disconnect(int i)
    {
        if (i < 0 || i >= slots)
            return;
        auto &p = roster[i];
        if (!p.human)
            return;
        p.human = false;
        --humans;
        p.team = 1000 + i;
        p.pad = {};
        p.target = -1;
        if (p.seat >= 0)
            leave(p);
    }
    V flight() const
    {
        double t = clamp(clock / trip, 0, 1);
        return {(t * 1.88 - .94) * map.radius, (.27 - .52 * t) * map.radius};
    }
    void steer(int i, Pad q)
    {
        if (i < 0 || i >= slots || !roster[i].human || !std::isfinite(q.yaw + q.pitch + q.move + q.strafe))
            return;
        q.move = clamp(q.move, -1, 1);
        q.strafe = clamp(q.strafe, -1, 1);
        q.pitch = clamp(q.pitch, -1.32, 1.32);
        q.yaw = delta(q.yaw);
        Player &p = roster[i];
        p.pad = q;
        p.lastInput = clock;
        if (!q.trigger)
            p.fired = false;
    }
    void leave(Player &p)
    {
        if (p.seat < 0)
            return;
        Car &c = garage[p.seat];
        c.driver = -1;
        c.speed = 0;
        p.seat = -1;
        p.pos = map.open(c.p + side(c.yaw) * 2.9);
        p.z = map.land(p.pos);
        p.mode = Mode::Foot;
    }
    void hurt(int id, double amount, int killer = -1)
    {
        if (phase != Phase::Air)
            return;
        Player &p = roster[id];
        if (p.hp <= 0 || p.mode == Mode::Plane)
            return;
        if (killer >= 0 && killer != id && roster[killer].team == p.team)
            return;
        if (p.seat >= 0 && killer >= 0)
        {
            int kind = garage[p.seat].kind;
            amount *= kind == 3 ? .41 : kind == 5 ? .22 : .82;
        }
        p.hp = std::max(0., p.hp - amount);
        p.hit = clock;
        p.heal = 0;
        if (p.hp <= 0)
        {
            leave(p);
            p.rank = living--;
            p.mode = Mode::Out;
            if (killer >= 0 && killer != id)
                ++roster[killer].score;
        }
    }
    int nearest(const Player &p) const
    {
        int best = -1;
        double d = 4.8 * 4.8;
        for (int k = 0; k < (int)map.sites.size(); ++k)
        {
            double sl = (map.sites[k].p - p.pos).len2();
            if (sl < d && used[k] != 127 &&
                map.clear(p.pos, p.z + .61, map.sites[k].p, map.land(map.sites[k].p) + .35))
            {
                best = k;
                d = sl;
            }
        }
        return best;
    }
    int seatNear(const Player &p) const
    {
        int seat = -1;
        double best = 45;
        for (int k = 0; k < (int)garage.size(); ++k)
        {
            const auto &v = garage[k];
            double d = (v.p - p.pos).len2();
            if (v.driver == -1 && d < best)
            {
                seat = k;
                best = d;
            }
        }
        return seat;
    }
    int dropType(int k) const { return (k * 7 + map.id + 2) % gunCount; }
    void pick(Player &p, int k, int index = -1)
    {
        if (k < 0 || k >= (int)used.size())
            return;
        int type = dropType(k), ammo = weapons[type].ammo;
        auto take = [&](int id) {
            if ((index != -1 && index != id) || (used[k] & (1 << id)))
                return false;
            used[k] |= 1 << id;
            return true;
        };
        if (take(0))
        {
            int n = p.kit[0].type < 0 ? 0 : p.kit[1].type < 0 ? 1 : std::max(p.active, 0);
            if (p.kit[n].glass)
                p.optics |= 1 << p.kit[n].glass;
            p.active = n;
            p.kit[n] = {type, weapons[type].mag, 0};
            p.reload = 0;
        }
        if (take(1))
            p.reserve[ammo] = std::min(600, p.reserve[ammo] + weapons[type].mag * 2);
        if (take(2))
            p.optics |= 1 << zooms[k % 4];
        if (take(3))
            ++p.med;
        if (take(4))
            ++p.energy;
        if (take(5))
            ++p.bombs;
        if (take(6))
            p.reserve[(ammo + 1) % 5] += 24;
    }
    void action(int i, Operation op, int v = -1, V at = {})
    {
        if (i < 0 || i >= slots || phase == Phase::Final || phase == Phase::Lobby)
            return;
        auto &p = roster[i];
        if (p.hp <= 0)
            return;
        if (op == Operation::Ping && std::isfinite(at.x + at.y) &&
            std::max(std::abs(at.x), std::abs(at.y)) <= map.radius)
        {
            p.mark = at;
            p.hasMark = true;
            return;
        }
        if (op == Operation::Unping)
        {
            p.hasMark = false;
            return;
        }
        if (p.mode == Mode::Plane && op == Operation::Jump)
        {
            p.mode = Mode::Dive;
            p.dropped = clock;
            p.fall = 8;
            return;
        }
        if (p.mode == Mode::Dive && op == Operation::Jump)
        {
            p.mode = Mode::Chute;
            return;
        }
        if (p.mode == Mode::Driving)
        {
            if (op == Operation::Seat)
                leave(p);
            return;
        }
        if (p.mode != Mode::Foot)
            return;
        if (op == Operation::Jump && clock - p.jumpTime > .84 && p.climb == 0)
        {
            p.stance = Stance::Up;
            p.slide = 0;
            p.jumpTime = clock;
            p.climb = 5.14;
        }
        if ((op == Operation::Prone || op == Operation::Crouch) && p.climb == 0)
        {
            Stance t = op == Operation::Prone ? Stance::Flat : Stance::Low;
            p.stance = p.stance == t ? Stance::Up : t;
            p.lean = 0;
            p.slide = 0;
        }
        if (op == Operation::LeanL || op == Operation::LeanR)
        {
            double a = op == Operation::LeanL ? -1. : 1.;
            p.lean = p.lean == a ? 0 : a;
        }
        if (op == Operation::Slide && p.climb == 0 && (p.slide == 0 || clock > p.slide + 1.1))
        {
            p.slide = clock + .58;
            p.stance = Stance::Low;
        }
        if (phase != Phase::Air)
            return;
        if (op == Operation::Seat)
        {
            int k = seatNear(p);
            if (k < 0)
                return;
            p.seat = k;
            p.mode = Mode::Driving;
            p.stance = Stance::Up;
            p.climb = p.reload = p.heal = p.lean = 0;
            garage[k].driver = i;
            p.pos = garage[k].p;
            p.pad.yaw = p.yaw = garage[k].yaw;
            return;
        }
        if (op == Operation::Use)
            pick(p, nearest(p), v);
        if (op == Operation::Fist)
        {
            p.active = -1;
            p.reload = 0;
        }
        if (op == Operation::Swap && v >= 0 && v < 2 && p.kit[v].type >= 0)
        {
            p.active = v;
            p.reload = 0;
        }
        if (op == Operation::Energy && p.energy > 0)
        {
            --p.energy;
            p.boost = clock + 35.;
        }
        if (op == Operation::Kit && p.med > 0 && p.hp < 100 && p.heal == 0)
        {
            p.heal = clock + 2.65;
            p.reload = 0;
        }
        if (op == Operation::Grenade && p.bombs > 0)
        {
            --p.bombs;
            V to = p.pos;
            for (double d = 1; d < clamp(23. + p.pitch * 21, 6, 38); d += .42)
            {
                V pt = p.pos + fwd(p.yaw) * d;
                if (map.solid(pt, p.z + 1.1))
                    break;
                to = pt;
            }
            bombs.push_back({to, clock + 1.95, i});
        }
        if (p.gun() < 0)
            return;
        auto &w = p.kit[p.active];
        const auto &spec = weapons[w.type];
        if (op == Operation::Reload && w.bullets < spec.mag && p.reserve[spec.ammo] > 0 && p.reload == 0 &&
            p.heal == 0)
            p.reload = clock + spec.reload;
        if (op == Operation::Scope && (v == 0 || v == 3 || v == 4 || v == 6 || v == 8))
        {
            if (v && !(p.optics & (1 << v)))
                return;
            if (w.glass)
                p.optics |= 1 << w.glass;
            w.glass = v;
            p.optics &= ~(1 << v);
        }
    }
    void motor(Player &p, double dt)
    {
        Car &c = garage[p.seat];
        bool boat = c.kind == 4;
        const double top[] = {38, 44, 34, 24, 29, 17};
        double throttle = p.pad.move;
        if (c.speed * throttle < 0)
            throttle *= 2.6;
        double resistance = .03 * c.speed + (.0038 + (boat ? .004 : 0.)) * c.speed * std::abs(c.speed);
        c.speed = clamp(c.speed + (throttle * (boat ? 7 : 9) - resistance) * dt, -9., top[c.kind]);
        if (std::abs(throttle) < .03)
            c.speed *= std::exp(-.94 * dt);
        c.steer += (p.pad.strafe - c.steer) * clamp(dt * 6, 0, 1);
        c.yaw = delta(c.yaw + dt * c.steer * clamp(c.speed * .189, -1.28, 1.28));
        V q = c.p + fwd(c.yaw) * (c.speed * dt);
        if (map.wet(q) != boat || map.solid(q, map.land(q) + .42, c.kind == 0 ? .51 : 1.38))
            c.speed *= -.16;
        else
            c.p = q;
        p.pos = c.p;
        p.z = map.land(c.p) + (boat ? .08 : .24);
    }
    void fire(int id)
    {
        Player &p = roster[id];
        if (clock < p.nextShot || phase != Phase::Air || p.heal || p.reload)
            return;
        bool tank = p.seat >= 0 && garage[p.seat].kind == 5;
        if (p.mode != Mode::Foot && !tank)
            return;
        if (tank)
        {
            auto &c = garage[p.seat];
            if (c.rounds <= 0)
                return;
            --c.rounds;
            p.nextShot = clock + 1.58;
            p.shot = clock;
            traces.push_back({p.pos, fwd(p.yaw), p.z + 2.14, p.pitch, 0, 155, 282, 374, id});
            return;
        }
        if (p.gun() < 0)
        {
            p.nextShot = clock + .43;
            for (int j = 0; j < slots; ++j)
            {
                auto &q = roster[j];
                V d = q.pos - p.pos;
                if (q.hp > 0 && q.team != p.team && d.len2() < 4.9 && d.unit().dot(fwd(p.yaw)) > .48 &&
                    std::abs(p.z - q.z) < 1.25 && map.clear(p.pos, p.z + 1, q.pos, q.z + 1))
                {
                    hurt(j, 23, id);
                    break;
                }
            }
            return;
        }
        int t = p.gun();
        const auto &w = weapons[t];
        if (!w.automatic && p.fired)
            return;
        if (!p.kit[p.active].bullets)
        {
            action(id, Operation::Reload);
            return;
        }
        --p.kit[p.active].bullets;
        p.nextShot = clock + w.dt;
        p.shot = clock;
        p.fired = true;
        double spread = w.spread * (p.pad.ads ? .36 : 1.) * (p.stance == Stance::Flat ? .62 : 1.);
        V origin = p.pos + side(p.yaw) * (.27 * p.lean);
        if (map.solid(origin, p.z + p.height(), .07))
            origin = p.pos;
        for (int k = 0; k < (t == 8 ? 9 : 1); ++k)
            traces.push_back({origin, fwd(p.yaw + rng.jitter(spread)), p.z + p.height(),
                              p.pitch + p.recoil + rng.jitter(spread), 0, w.damage, w.velocity, w.range, id});
        p.recoil = std::min(.15, p.recoil + w.kick * (p.stance == Stance::Up ? 1. : .55));
    }
    void ballistics(double dt)
    {
        for (auto &b : traces)
        {
            double step = std::min(b.remaining, b.speed * dt);
            V end = b.p + b.dir * step;
            double zz = b.z + step * std::tan(b.pitch) - 9.81 * (b.time + .5 * dt) * dt;
            int best = -1;
            double hit = step, damage = 0;
            for (int i = 0; i < slots; ++i)
            {
                const Player &q = roster[i];
                if (q.hp <= 0 || q.team == roster[b.src].team || q.mode == Mode::Plane)
                    continue;
                V d = q.pos - b.p;
                double proj = clamp(d.dot(b.dir), 0, step);
                if (proj > hit)
                    continue;
                double width = q.seat >= 0 ? 1.08 : q.stance == Stance::Flat ? .54 : .365;
                if ((d - b.dir * proj).len2() > width * width)
                    continue;
                double above = b.z + (zz - b.z) * proj / std::max(step, .001) - q.z;
                if (above < 0 || above > q.height() + .23)
                    continue;
                hit = proj;
                best = i;
                damage = b.damage * (above > q.height() - .15 ? 1.78 : 1.);
            }
            if (best >= 0)
            {
                if (map.clear(b.p, b.z, b.p + b.dir * hit, b.z + (zz - b.z) * hit / std::max(step, .001)))
                    hurt(best, damage, b.src);
                b.remaining = 0;
            }
            else if (zz <= map.land(end) || !map.clear(b.p, b.z, end, zz))
                b.remaining = 0;
            else
            {
                b.p = end;
                b.z = zz;
                b.time += dt;
                b.remaining -= step;
            }
        }
        traces.erase(
            std::remove_if(traces.begin(), traces.end(), [](const Bullet &b) { return b.remaining <= .001; }),
            traces.end());
        for (const Blast &g : bombs)
            if (clock >= g.t)
            {
                for (int i = 0; i < slots; ++i)
                {
                    auto &p = roster[i];
                    double d = (p.pos - g.p).len();
                    if (d < 9 && map.clear(g.p, map.land(g.p) + .25, p.pos, p.z + .74))
                        hurt(i, 162 * (1. - d / 9.), g.src);
                }
            }
        bombs.erase(std::remove_if(bombs.begin(), bombs.end(), [this](const Blast &g) { return g.t <= clock; }),
                    bombs.end());
    }

    void brain(int i)
    {
        Player &p = roster[i];
        if (p.human || p.hp <= 0)
            return;
        if (p.mode == Mode::Plane)
        {
            if (clock >= p.launch)
                action(i, Operation::Jump);
            return;
        }
        if (p.mode == Mode::Dive || p.mode == Mode::Chute)
        {
            V d = p.goal - p.pos;
            p.pad.yaw = angle(d);
            p.pad.move = d.len() > 5 ? 1 : -1;
            p.pad.strafe = 0;
            if (p.mode == Mode::Dive && d.len() > 238)
                action(i, Operation::Jump);
            return;
        }
        if (clock < p.brain)
            return;
        p.brain = clock + .24 + rng.next() * .17;
        p.pad = {};
        p.fired = false;
        if (phase == Phase::Warm)
        {
            p.pad.yaw = delta(i * 2. + clock * .74);
            p.pad.move = .39;
            return;
        }
        bool danger = (p.pos - circle).len() > range * .81;
        p.target = -1;
        double best = 107.;
        if (p.gun() < 0)
        {
            int k = nearest(p);
            if (k >= 0)
                pick(p, k);
            double distance = 1e8;
            for (int s = 0; s < (int)map.sites.size(); ++s)
                if (!(used[s] & 1))
                {
                    double value = (p.pos - map.sites[s].p).len2();
                    if (value < distance)
                    {
                        distance = value;
                        p.goal = map.sites[s].p;
                    }
                }
        }
        if (p.gun() >= 0)
        {
            for (int j = 0; j < slots; ++j)
            {
                const auto &q = roster[j];
                double d = (q.pos - p.pos).len2();
                if (q.team == p.team || q.hp <= 0 || q.mode != Mode::Foot || d >= best * best ||
                    clock - q.dropped < 8)
                    continue;
                if (map.clear(p.pos, p.z + 1.55, q.pos, q.z + .97))
                {
                    p.target = j;
                    best = std::sqrt(d);
                }
            }
            if (p.hp < 48 && p.med && p.target < 0)
                action(i, Operation::Kit);
        }
        if (p.target >= 0)
        {
            const auto &q = roster[p.target];
            double err = .018 + std::min(.09, .44 / std::max(best, 1.));
            p.pad.yaw = angle(q.pos - p.pos) + rng.jitter(err);
            p.pad.pitch = std::atan2(q.z + q.height() * .69 - p.z - p.height(), best) + rng.jitter(err);
            p.pad.trigger = rng.next() > .48;
            p.pad.strafe = rng.jitter(.6);
            p.pad.move = best > 25 ? .54 : 0;
            if (!danger)
                return;
        }
        if (danger || p.gun() >= 0)
            p.goal = circle + fwd(i * 4.91 + clock * .009) * std::min(range * .59, 278.);
        V d = p.goal - p.pos;
        p.pad.yaw = angle(d);
        p.pad.move = d.len() < 2 ? .05 : .83;
        p.pad.sprint = danger;
        if (map.solid(p.pos + d.unit() * 1.42, p.z + .24))
        {
            p.pad.yaw += ((i + (int(clock / 4))) % 2 == 0 ? 1.62 : -1.62);
            p.pad.move = 1.;
        }
    }
    void move(int i, double dt)
    {
        auto &p = roster[i];
        if (p.human && clock - p.lastInput > .48)
        {
            p.pad.strafe = p.pad.move = 0;
            p.pad.trigger = false;
        }
        p.recoil = std::max(0., p.recoil - dt * .168);
        p.yaw = p.pad.yaw;
        p.pitch = p.pad.pitch;
        if (p.mode == Mode::Plane)
        {
            p.pos = flight();
            p.z = 336;
            if (clock >= trip)
                action(i, Operation::Jump);
            return;
        }
        if (p.mode == Mode::Dive || p.mode == Mode::Chute)
        {
            bool chute = p.mode == Mode::Chute;
            p.fall = chute ? std::max(7.6, p.fall - 57 * dt) : std::min(54., p.fall + dt * 9.81);
            p.z -= p.fall * dt;
            V glide = fwd(p.yaw) * (1 + p.pad.move * .81) + side(p.yaw) * p.pad.strafe * .51;
            p.pos = p.pos + glide * (dt * (chute ? 10. : 19.));
            p.pos.x = clamp(p.pos.x, 5 - map.radius, map.radius - 5);
            p.pos.y = clamp(p.pos.y, 5 - map.radius, map.radius - 5);
            if (p.z < map.land(p.pos) + 83)
                p.mode = Mode::Chute;
            if (p.z <= map.land(p.pos) + .21)
            {
                p.pos = map.open(p.pos);
                p.mode = Mode::Foot;
                p.fall = p.climb = 0;
                p.z = map.land(p.pos);
                p.dropped = clock;
            }
            return;
        }
        if (p.mode == Mode::Driving)
        {
            motor(p, dt);
            if (p.pad.trigger)
                fire(i);
            return;
        }
        if (p.heal > 0 && p.heal <= clock)
        {
            p.heal = 0;
            if (p.med)
            {
                --p.med;
                p.hp = std::min(100., p.hp + 76);
            }
        }
        if (p.boost > 0 && p.boost > clock)
            p.hp = std::min(100., p.hp + dt * .87);
        if (p.reload > 0 && p.reload <= clock && p.gun() >= 0)
        {
            auto &g = p.kit[p.active];
            auto &pool = p.reserve[weapons[g.type].ammo];
            int take = std::min(pool, weapons[g.type].mag - g.bullets);
            g.bullets += take;
            pool -= take;
            p.reload = 0;
        }
        bool sliding = p.slide > 0 && p.slide > clock;
        V v = sliding ? fwd(p.yaw) : fwd(p.yaw) * p.pad.move + side(p.yaw) * p.pad.strafe;
        if (v.len2() > 1)
            v = v.unit();
        double speed = sliding                    ? 10.8
                       : p.stance == Stance::Flat ? 1.42
                       : p.stance == Stance::Low  ? 2.85
                       : p.pad.ads                ? 2.79
                       : p.pad.sprint             ? 7.82
                                                  : 4.61;
        if (map.wet(p.pos))
            speed *= .46;
        if (p.heal > 0)
            speed *= .23;
        if (p.boost > 0 && p.boost > clock)
            speed *= 1.1;
        V d = v * (speed * dt);
        V start = p.pos;
        V dest = p.pos + V{d.x, 0};
        if (!map.solid(dest, p.z + .37))
            p.pos = dest;
        dest = p.pos + V{0, d.y};
        if (!map.solid(dest, p.z + .37))
            p.pos = dest;
        double ground = map.land(p.pos);
        if (p.climb != 0)
        {
            p.climb -= dt * 10.61;
            p.z += dt * p.climb;
            if (p.z <= ground)
            {
                p.z = ground;
                p.climb = 0;
            }
        }
        else
            p.z = ground;
        double walked = (p.pos - start).len();
        p.walk += walked;
        if (walked > .011 && p.stance != Stance::Flat && p.climb == 0 &&
            clock - p.step > (p.stance == Stance::Low ? .52 : .30))
            p.step = clock;
        if (p.pad.trigger)
            fire(i);
        else
            p.fired = false;
    }
    void step(double dt)
    {
        if (phase == Phase::Final || phase == Phase::Lobby)
            return;
        clock += dt;
        if (phase == Phase::Warm && clock >= -1e-7)
        {
            phase = Phase::Air;
            clock = std::max(0., clock);
            for (auto &p : roster)
            {
                p.mode = Mode::Plane;
                p.stance = Stance::Up;
                p.climb = p.lean = p.slide = 0;
                p.pad.trigger = false;
                p.pos = flight();
                p.z = 336;
                p.step = p.shot = -100;
            }
        }
        if (phase == Phase::Air)
        {
            double t = clamp((clock / map.span - .095) / .885, 0, 1);
            range = 1.46 * map.radius * (1 - t) + 3 * t;
            circle = {t * map.radius * .037, -t * map.radius * .029};
        }
        for (int i = 0; i < slots; ++i)
        {
            auto &p = roster[i];
            if (p.hp <= 0)
                continue;
            brain(i);
            move(i, dt);
            if (phase == Phase::Air && (p.pos - circle).len() > range)
                hurt(i, dt * (clock > map.span * .74 ? 9. : 2.9));
        }
        if (phase == Phase::Warm)
            return;
        ballistics(dt);
        int winner = -1, team = -1;
        bool several = false;
        double high = -1.e10;
        for (int i = 0; i < slots; ++i)
        {
            const auto &p = roster[i];
            if (p.hp <= 0)
                continue;
            if (team >= 0 && p.team != team)
                several = true;
            team = p.team;
            double score = p.hp + 4 * p.score - (p.pos - circle).len() * .028;
            if (score > high)
            {
                high = score;
                winner = i;
            }
        }
        if (!several || clock >= map.span)
        {
            phase = Phase::Final;
            winning = winner < 0 ? -1 : roster[winner].team;
            for (auto &p : roster)
                if (p.hp > 0)
                    p.rank = p.team == winning ? 1 : 2;
        }
    }
};
} // namespace kh
