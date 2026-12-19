#include "../Source/BattleRoyale/BRRules.h"
#include <cassert>
#include <cmath>
#include <iostream>
int main()
{
    using namespace Northshore;
    static_assert(WeaponCount==6);
    for (const Weapon& gun:Arsenal)
    {
        assert(gun.Damage>0 && gun.Reload>0 && gun.Interval>0 && gun.Magazine>0 && gun.Range>0);
        int ammo=gun.Magazine, spare=41;
        float clock=0, next=0;
        while (ammo>0)
        {
            assert(CanFire(clock,next,false,ammo,true));
            assert(!CanFire(clock,next,true,ammo,true));
            assert(!CanFire(clock,next,false,ammo,false));
            next=clock+gun.Interval;
            --ammo;
            assert(!CanFire(clock,next,false,ammo,true));
            clock=next;
        }
        assert(!CanFire(clock,next,false,ammo,true));
        const int loaded=Refill(ammo,gun.Magazine,spare);
        ammo+=loaded; spare-=loaded;
        assert(ammo==gun.Magazine && ammo+spare==41);
        assert(Refill(ammo,gun.Magazine,spare)==0);
        assert(Refill(0,gun.Magazine,1)==1);
        assert(Refill(0,gun.Magazine,-1)==0);
    }
    float prev=Radius(-1);
    for (int i=0; i<6500;++i)
    {
        float t=i*.1f;
        assert(Radius(t)>=0 && Radius(t)<=prev);
        if (t>35 && t<=RoundSeconds) assert(Radius(t)<prev);
        prev=Radius(t);
    }
    assert(Radius(0)==197000 && Radius(RoundSeconds)==0);
    assert(CanHear(false,2200) && !CanHear(false,2201) && !CanHear(false,-10));
    assert(CanHear(true,16000) && !CanHear(true,16001));
    assert(ZoneDamage(480)>ZoneDamage(300) && ZoneDamage(300)>ZoneDamage(0));
    assert(DriveSpeed(2)==0 && DriveSpeed(5)>DriveSpeed(3) && DriveSpeed(6)>0);
    std::cout<<"Passed: 6 weapon profiles, reserves, reloads, timing, zone, hearing and speeds.\n";
}
