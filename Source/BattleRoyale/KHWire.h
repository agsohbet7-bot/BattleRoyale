// Little-endian snapshot for a specific viewer. Server writes it. Only clients decode it.
// Excludes other players' inventories, health values, intent and distant enemy positions.
#pragma once
#include "KHSim.h"
#include <cstring>
namespace kh
{
struct Wire
{
    std::vector<uint8_t> bytes;
    size_t offset = 0;
    bool read = false, ok = true;
    explicit Wire(const uint8_t *data = nullptr, size_t n = 0) : read(data != nullptr)
    {
        if (data)
            bytes.assign(data, data + n);
        else
            bytes.reserve(3072);
    }
    template <class T> T io(T v)
    {
        if (read)
        {
            if (offset + sizeof(T) > bytes.size())
            {
                ok = false;
                return T();
            }
            std::memcpy(&v, bytes.data() + offset, sizeof(T));
            offset += sizeof(T);
        }
        else
        {
            const uint8_t *src = reinterpret_cast<const uint8_t *>(&v);
            bytes.insert(bytes.end(), src, src + sizeof(T));
        }
        return v;
    }
    void num(double &v)
    {
        float f = io(float(v));
        if (!std::isfinite(f))
            ok = false;
        if (read)
            v = f;
    }
    void xy(V &v)
    {
        num(v.x);
        num(v.y);
    }
    void small(int &x)
    {
        int a = io(int16_t(x));
        if (read)
            x = a;
    }
    template <class E> void code(E &x)
    {
        auto b = io(uint8_t(x));
        if (read)
            x = E(b);
    }
    bool view(Game &g, int me)
    {
        if (me < 0 || me >= slots || io(uint8_t(7)) != 7 || io(uint8_t(me)) != me ||
            io(uint8_t(g.map.id)) != g.map.id)
            return false;
        code(g.phase);
        num(g.clock);
        num(g.range);
        xy(g.circle);
        small(g.humans);
        small(g.living);
        small(g.winning);
        Player &own = g.roster[me];
        small(own.team);
        num(own.hp);
        small(own.med);
        small(own.energy);
        small(own.bombs);
        small(own.score);
        small(own.rank);
        num(own.heal);
        num(own.boost);
        num(own.reload);
        num(own.hit);
        num(own.recoil);
        small(own.optics);
        for (auto &ammo : own.reserve)
            small(ammo);
        for (auto &w : own.kit)
        {
            small(w.type);
            small(w.bullets);
            small(w.glass);
            if (w.type < -1 || w.type >= gunCount)
                return false;
        }
        small(own.active);
        if (own.active < -1 || own.active > 1)
            return false;
        if (read)
            for (int k = 0; k < slots; ++k)
                if (k != me)
                    g.roster[k].hp = 0;
        for (int j = 0; j <= slots; ++j)
        {
            if (!read && j == slots)
            {
                io(uint8_t(255));
                break;
            }
            if (!read && j != me)
            {
                const auto &q = g.roster[j];
                if (q.hp <= 0 || q.mode == Mode::Plane ||
                    (q.team != own.team && (q.pos - own.pos).len2() > 630. * 630.))
                    continue;
            }
            int i = io(uint8_t(j));
            if (i == 255)
                break;
            if (i >= slots || !ok)
                return false;
            auto &p = g.roster[i];
            xy(p.pos);
            num(p.z);
            num(p.yaw);
            num(p.pitch);
            num(p.walk);
            num(p.step);
            num(p.shot);
            num(p.lean);
            code(p.mode);
            code(p.stance);
            code(p.outfit);
            small(p.team);
            small(p.seat);
            code(p.human);
            if (p.seat < -1 || p.seat >= int(g.garage.size()) || p.outfit > 3)
                return false;
            if (p.team == own.team)
            {
                code(p.hasMark);
                if (p.hasMark)
                    xy(p.mark);
            }
            if (i != me)
            {
                int gun = p.gun(), glass = p.lens();
                small(gun);
                small(glass);
                if (gun < -1 || gun >= gunCount)
                    return false;
                if (read)
                {
                    p.active = gun < 0 ? -1 : 0;
                    p.kit[0] = {gun, 0, glass};
                    p.hp = 100;
                }
            }
        }
        for (auto &u : g.used)
            code(u);
        for (auto &c : g.garage)
        {
            uint8_t present = io(uint8_t(c.driver >= 0 || (own.pos - c.p).len2() < 480. * 480.));
            if (!present)
            {
                if (read)
                    c.driver = -2;
                continue;
            }
            xy(c.p);
            num(c.yaw);
            num(c.speed);
            small(c.driver);
            small(c.rounds);
        }
        return ok && (!read || offset == bytes.size());
    }
};
} // namespace kh
