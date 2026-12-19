#include "KHSocial.h"
#include <cassert>
#include <iostream>
using namespace kh;
int main()
{
    using Op = SocialOp;
    using F = Feedback;
    Directory d;
    for (int i = 1; i <= 6; ++i)
        assert(d.login(i, i % 4));
    assert(!d.login(1, 0));
    assert(d.act(2, Op::Accept, 1, 1) == F::Denied);
    assert(d.act(2, Op::Message, 1, 1) == F::Denied);
    assert(d.act(1, Op::Request, 1, 1) == F::Missing);
    for (int i = 2; i <= 6; ++i)
    {
        assert(d.act(1, Op::Request, i, 1) == F::Ok);
        assert(d.act(1, Op::Request, i, 2) == F::Already);
        assert(d.act(i, Op::Accept, 1, 2) == F::Ok);
        assert(d.people[i].friends.count(1) && d.people[1].friends.count(i));
    }
    assert(d.act(1, Op::Message, 2, 3) == F::Ok);
    assert(d.act(1, Op::Message, 2, 3.1) == F::Throttle);
    assert(d.act(2, Op::Status, 0, 4, 1) == F::Ok);
    assert(d.act(1, Op::Invite, 2, 4) == F::Busy);
    assert(d.act(2, Op::Status, 0, 4, 2) == F::Ok && !d.people[2].visible());
    assert(d.act(2, Op::Status, 0, 4, 0) == F::Ok);
    assert(d.act(1, Op::Invite, 2, 5) == F::Ok);
    assert(d.act(2, Op::Join, 1, 51) == F::Expired && d.expire(51));
    for (int i = 2; i <= 5; ++i)
        assert(d.act(1, Op::Invite, i, 60 + i) == F::Ok);
    for (int i = 2; i <= 4; ++i)
        assert(d.act(i, Op::Join, 1, 70) == F::Ok);
    assert(d.size(1) == 4 && d.act(5, Op::Join, 1, 71) == F::Full);
    assert(d.team(5, 1, 0) == F::Full && d.team(2, 1, 3) == F::Ok);
    d.logout(2);
    assert(d.size(1) == 3 && d.act(5, Op::Join, 1, 72) == F::Ok);
    assert(d.login(2, 1) && d.people[1].friends.count(2));
    assert(d.act(2, Op::Remove, 1, 73) == F::Ok);
    assert(d.act(1, Op::Message, 2, 74) == F::Denied);
    assert(d.act(1, Op::Request, 2, 75) == F::Ok && d.act(2, Op::Decline, 1, 76) == F::Ok);
    d.logout(1);
    assert(d.act(3, Op::Invite, 1, 80) == F::Busy);
    std::cout << "OK: friend requests, presence, messaging, invite timeout, four-player capacity, reconnect and "
                 "removal\n";
}
