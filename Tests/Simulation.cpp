#include "KHSim.h"
#include "KHWire.h"
#include <cassert>
#include <iostream>
#include <memory>
using namespace kh;
constexpr double tick = 1. / 30;
static void advance(Game &g, int n)
{
    for (int j = 0; j < n; ++j)
        g.step(tick);
}
int main()
{
    auto ptr = std::make_unique<Game>();
    Game &g = *ptr;
    for (int region : {0, 1})
    {
        g.start(region);
        const int leader = g.connect(3, 9), ally = g.connect(2, 9), rival = g.connect(1, 7);
        auto &mate = g.roster[ally];
        g.phase = Phase::Air;
        g.clock = 2;
        g.hurt(leader, 40, ally);
        assert(g.roster[leader].hp == 100);
        g.hurt(leader, 20, rival);
        assert(g.roster[leader].hp == 80);
        g.action(ally, Operation::Ping, -1, g.map.port);
        mate.pos = g.map.port;
        g.roster[rival].pos = g.map.port;
        Wire sent;
        assert(sent.view(g, leader));
        auto replica = std::make_unique<Game>();
        replica->start(region);
        Wire received(sent.bytes.data(), sent.bytes.size());
        assert(received.view(*replica, leader));
        assert(replica->roster[ally].hasMark && replica->roster[ally].hp > 0 && replica->roster[rival].hp == 0);
        g.start(region);
        assert(g.map.sites.size() > 100);
        for (int j = 0; j < 100; ++j)
            assert(g.connect(j % 4) == j);
        assert(g.connect(0) < 0 && g.humans == 100);
        g.disconnect(43);
        assert(g.humans == 99 && g.connect(2) == 43 && g.roster[43].outfit == 2);
        auto &a = g.roster[0];
        auto verify = [&]() {
            auto shadow = std::make_unique<Game>();
            shadow->start(region);
            Wire out;
            assert(out.view(g, 0));
            Wire in(out.bytes.data(), out.bytes.size());
            assert(in.view(*shadow, 0));
            const Player &self = shadow->roster[0];
            assert((self.pos - a.pos).len() < .001 && self.gun() == a.gun() && self.hp == a.hp &&
                   self.seat == a.seat && self.lens() == a.lens());
            Wire bad(out.bytes.data(), out.bytes.size() - 1);
            assert(!bad.view(*shadow, 0));
        };
        verify();
        assert(a.gun() < 0 && a.lens() == 0);
        double z = a.z;
        g.action(0, Operation::Jump);
        advance(g, 13);
        assert(a.z > z + 1);
        advance(g, 30);
        assert(a.z == z);
        g.action(0, Operation::Crouch);
        assert(a.stance == Stance::Low);
        g.action(0, Operation::Prone);
        assert(a.stance == Stance::Flat);
        g.action(0, Operation::Ping, -1, g.map.port);
        assert(a.hasMark);
        g.action(0, Operation::Unping);
        assert(!a.hasMark);
        advance(g, 856);
        assert(g.phase == Phase::Warm);
        advance(g, 1);
        assert(g.phase == Phase::Air && a.mode == Mode::Plane && g.connect(0) < 0);
        verify();
        g.action(0, Operation::Jump);
        assert(a.mode == Mode::Dive);
        advance(g, 228);
        assert(a.mode == Mode::Chute);
        advance(g, 480);
        assert(a.mode == Mode::Foot && a.gun() == -1);
        int k = 0;
        while (g.dropType(k) != 0)
            ++k;
        a.pos = g.map.sites[k].p;
        a.z = g.map.land(a.pos);
        assert(g.nearest(a) == k);
        g.action(0, Operation::Use);
        assert(a.gun() == 0 && a.lens() == 0 && a.med == 1 && a.reserve[0] == 60);
        g.action(0, Operation::Scope, zooms[k % 4]);
        assert(a.lens() == zooms[k % 4]);
        g.action(0, Operation::Use);
        assert(a.med == 1);
        verify();
        a.pos = g.map.runway;
        a.z = 1.25;
        auto &b = g.roster[1];
        b.pos = a.pos + V{16, 0};
        b.z = a.z;
        b.mode = Mode::Foot;
        g.steer(0, {0, 0, 0, -.027, true, true});
        advance(g, 1);
        assert(b.hp == 65 && a.kit[0].bullets == 29);
        g.steer(0, {});
        g.action(0, Operation::Reload);
        advance(g, 65);
        assert(a.kit[0].bullets == 30 && a.reserve[0] == 59);
        g.hurt(0, 50);
        g.action(0, Operation::Kit);
        advance(g, 90);
        assert(a.hp == 100 && a.med == 0);
        g.garage[0].p = a.pos;
        g.action(0, Operation::Seat);
        assert(a.mode == Mode::Driving);
        verify();
        g.steer(0, {1, 0});
        advance(g, 12);
        assert(g.garage[0].speed > 2);
        g.action(0, Operation::Seat);
        assert(a.mode == Mode::Foot && g.garage[0].driver == -1);
        for (int j = 1; j < 100; ++j)
        {
            g.roster[j].mode = Mode::Foot;
            g.hurt(j, 150, 0);
        }
        g.step(tick);
        assert(g.phase == Phase::Final && g.winning == a.team && a.score == 99);
        std::cout << "network snapshot + controls + squads + weapons + flight + pickups + vehicle + result OK map "
                  << region << std::endl;
        g.start(region, 2026);
        int armed = 0;
        for (int j = 0; j <= int((g.map.span + 31) * 30) && g.phase != Phase::Final; ++j)
        {
            g.step(tick);
            if (j % 30 == 0)
            {
                int count = 0;
                for (auto &p : g.roster)
                {
                    if (p.hp > 0)
                        ++count;
                    assert(std::isfinite(p.z + p.pos.x + p.pos.y));
                }
                assert(g.living == count);
                int n = 0;
                for (auto &p : g.roster)
                    if (p.gun() >= 0)
                        ++n;
                armed = std::max(n, armed);
            }
        }
        assert(g.phase == Phase::Final && g.winning >= 0 && armed > 1);
        std::cout << "100 bots map " << region << " time " << g.clock << " s; standing " << g.living
                  << "; winner squad " << g.winning << "; armed " << armed << "; loot " << g.used.size()
                  << "; props " << g.map.props.size() << std::endl;
    }
}
