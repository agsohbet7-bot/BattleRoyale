// One authoritative directory per listen server. IDs are local to this host.
// The engine adapter owns connection identity, storage, labels and RPC transport.
#pragma once
#include <algorithm>
#include <map>
#include <set>
#include <vector>
namespace kh
{
enum class Presence
{
    Available,
    Busy,
    Invisible
};
enum class SocialOp
{
    Request,
    Accept,
    Decline,
    Invite,
    Join,
    Ignore,
    Remove,
    Message,
    Rename,
    Status,
    Refresh
};
enum class Feedback
{
    Ok,
    Missing,
    Denied,
    Already,
    Busy,
    Full,
    Expired,
    Invalid,
    Throttle
};
struct Member
{
    bool online = false, playing = false;
    int squad = 0, style = 0;
    Presence presence = Presence::Available;
    std::set<int> friends, inbound;
    int inviter = 0, offered = 0;
    double deadline = 0, lastChat = -1, lastOffer = -4;
    void cancel()
    {
        inviter = offered = 0;
        deadline = 0;
    }
    bool visible() const { return online && presence != Presence::Invisible; }
};
class Directory
{
  public:
    std::map<int, Member> people;
    static constexpr int capacity = 4;
    int size(int squad, int except = 0) const
    {
        if (squad <= 0)
            return 0;
        int n = 0;
        for (const auto &pair : people)
            if (pair.first != except && pair.second.online && pair.second.squad == squad)
                ++n;
        return n;
    }
    void revoke(int id)
    {
        for (auto &pair : people)
            if (pair.second.inviter == id)
                pair.second.cancel();
    }
    void logout(int id)
    {
        auto it = people.find(id);
        if (it == people.end())
            return;
        auto &a = it->second;
        a.online = a.playing = false;
        a.squad = 0;
        a.cancel();
        revoke(id);
    }
    bool login(int id, int style)
    {
        if (id <= 0 || people[id].online)
            return false;
        auto &a = people[id];
        a.online = true;
        a.style = std::clamp(style, 0, 3);
        a.playing = false;
        a.squad = 0;
        a.lastChat = -1;
        a.lastOffer = -4;
        a.cancel();
        return true;
    }
    Feedback team(int id, int squad, int style)
    {
        if (!people.count(id) || !people.at(id).online || squad < 0 || squad > 25 || style < 0 || style > 3)
            return Feedback::Invalid;
        auto &a = people.at(id);
        if (a.playing)
            return Feedback::Busy;
        if (size(squad, id) >= capacity)
            return Feedback::Full;
        if (a.squad != squad)
        {
            revoke(id);
            a.cancel();
        }
        a.squad = squad;
        a.style = style;
        return Feedback::Ok;
    }
    bool expire(double now)
    {
        bool changed = false;
        for (auto &pair : people)
        {
            auto &a = pair.second;
            if (a.inviter && now >= a.deadline)
            {
                a.cancel();
                changed = true;
            }
        }
        return changed;
    }
    Feedback act(int id, SocialOp op, int peer, double now, int value = 0)
    {
        using F = Feedback;
        if (!people.count(id) || !people.at(id).online)
            return F::Missing;
        auto &a = people.at(id);
        if (op == SocialOp::Refresh || op == SocialOp::Rename)
            return F::Ok;
        if (op == SocialOp::Status)
        {
            if (value < 0 || value > 2)
                return F::Invalid;
            a.presence = Presence(value);
            if (value)
            {
                a.cancel();
                revoke(id);
            }
            return F::Ok;
        }
        if (peer == id || !people.count(peer))
            return F::Missing;
        auto &b = people.at(peer);
        const bool friends = a.friends.count(peer) && b.friends.count(id);
        switch (op)
        {
        case SocialOp::Request:
            if (!b.visible())
                return F::Missing;
            if (friends || b.inbound.count(id) || a.inbound.count(peer))
                return F::Already;
            if (b.inbound.size() >= 64 || a.friends.size() >= 100 || b.friends.size() >= 100)
                return F::Full;
            b.inbound.insert(id);
            return F::Ok;
        case SocialOp::Accept:
            if (!a.inbound.count(peer))
                return F::Denied;
            if (a.friends.size() >= 100 || b.friends.size() >= 100)
                return F::Full;
            a.inbound.erase(peer);
            b.inbound.erase(id);
            a.friends.insert(peer);
            b.friends.insert(id);
            return F::Ok;
        case SocialOp::Decline:
            return a.inbound.erase(peer) ? F::Ok : F::Denied;
        case SocialOp::Remove:
            if (!friends)
                return F::Denied;
            a.friends.erase(peer);
            b.friends.erase(id);
            if (a.inviter == peer)
                a.cancel();
            if (b.inviter == id)
                b.cancel();
            return F::Ok;
        case SocialOp::Ignore:
            if (a.inviter != peer)
                return F::Denied;
            a.cancel();
            return F::Ok;
        case SocialOp::Invite:
            if (!friends)
                return F::Denied;
            if (!a.visible() || !b.visible() || a.playing || b.playing || a.presence != Presence::Available ||
                b.presence != Presence::Available)
                return F::Busy;
            if (now - a.lastOffer < 1)
                return F::Throttle;
            if (a.squad && a.squad == b.squad)
                return F::Already;
            if (b.inviter && b.deadline > now && b.inviter != id)
                return F::Busy;
            if (!a.squad)
            {
                int freeTeam = 1;
                while (freeTeam <= 25 && size(freeTeam) > 0)
                    ++freeTeam;
                if (freeTeam > 25)
                    return F::Full;
                a.squad = freeTeam;
            }
            if (size(a.squad) >= capacity)
                return F::Full;
            a.lastOffer = now;
            b.inviter = id;
            b.offered = a.squad;
            b.deadline = now + 45;
            return F::Ok;
        case SocialOp::Join:
            if (!friends || a.inviter != peer || now >= a.deadline || !a.offered || a.offered != b.squad ||
                !b.online)
                return F::Expired;
            if (a.playing || b.playing)
                return F::Busy;
            if (size(b.squad, id) >= capacity)
                return F::Full;
            a.cancel();
            revoke(id);
            a.squad = b.squad;
            return F::Ok;
        case SocialOp::Message:
            if (!friends)
                return F::Denied;
            if (!a.visible() || !b.visible() || b.presence == Presence::Busy || b.playing || a.playing)
                return F::Busy;
            if (now - a.lastChat < .4)
                return F::Throttle;
            a.lastChat = now;
            return F::Ok;
        default:
            return F::Invalid;
        }
    }
};
} // namespace kh
