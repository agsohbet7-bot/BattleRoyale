#pragma once

// Server and UI use the same game balance. Durations are seconds, distances cm.
namespace Northshore
{
struct Weapon
{
    const char* Asset;
    const char* Label;
    int Magazine;
    float Damage, Interval, Reload, Range, Zoom;
    int Pellets;
    bool Automatic;
};
inline constexpr Weapon Arsenal[] = {
    {"AKM", "AKM", 30, 29, .115f, 2.1f, 27000, 57, 1, true},
    {"SCAR_L", "SCAR-L", 30, 24, .093f, 1.9f, 25000, 54, 1, true},
    {"SMG", "SMG", 35, 17, .072f, 1.6f, 11500, 65, 1, true},
    {"Shotgun", "POMPA", 6, 15, .82f, 2.65f, 3600, 67, 8, false},
    {"Sniper", "KESKIN", 5, 83, 1.35f, 2.9f, 65000, 19, 1, false},
    {"Pistol", "TABANCA", 12, 21, .21f, 1.3f, 10000, 63, 1, false}
};
inline constexpr int WeaponCount = sizeof(Arsenal) / sizeof(*Arsenal);
inline constexpr float RoundSeconds = 540;
inline constexpr float WarmupSeconds = 12;
inline float Radius(float elapsed)
{
    if (elapsed <= 35) return 197000;
    if (elapsed >= RoundSeconds) return 0;
    return (RoundSeconds - elapsed) * (197000.f / (RoundSeconds - 35));
}
inline int Refill(int magazine, int capacity, int reserve)
{
    if (reserve <= 0 || magazine < 0 || magazine >= capacity) return 0;
    return reserve < capacity - magazine ? reserve : capacity - magazine;
}
inline bool CanFire(float now, float next, bool loading, int ammo, bool active)
{
    return active && !loading && ammo > 0 && now >= next;
}
inline bool CanHear(bool shot, float distance)
{
    return distance >= 0 && distance <= (shot ? 16000.f : 2200.f);
}
inline float ZoneDamage(float elapsed) { return elapsed < 240 ? 3 : elapsed < 460 ? 7 : 16; }
inline float DriveSpeed(int kind)
{
    return kind == 3 ? 1780 : kind == 4 ? 2110 : kind == 5 ? 2260 : kind == 6 ? 1450 : 0;
}
}
