#include "KHMotion.h"
#include <cassert>
#include <iostream>
#include <limits>
int main()
{
    kh::Motion m;
    m.reset();
    for (int j = 0; j < 100; ++j)
        m.sample(.01, 0, .02, 1. / 60, j / 60., false);
    assert(m.calibrated && !m.failed);
    auto a = m.sample(.01, 0, .02, .016, 2, false);
    assert(a.x == 0 && a.y == 0);
    auto b = m.sample(.51, 0, -.48, .02, 3, false);
    assert(std::abs(b.x - .01) < 1e-6 && std::abs(b.y - .01) < 1e-6);
    assert(!m.sample(0, 0, 0, .02, 3, false).x);
    assert(!m.sample(std::numeric_limits<double>::quiet_NaN(), 0, 0, .025, 3, false).y);
    m.reset();
    for (int j = 0; j < 60; ++j)
        m.sample(0, 0, 0, 1. / 30, 5, false);
    assert(m.failed && !m.calibrating);
    m = {};
    auto c = m.sample(0, .5, -.2, .04, 6, true);
    assert(std::abs(c.x - .02) < 1e-6 && std::abs(c.y - .008) < 1e-6);
    for (int j = 0; j < 5; ++j)
    {
        int lenses[] = {0, 3, 4, 6, 8};
        assert(kh::magnificationIndex(lenses[j]) == j);
    }
    std::cout << "OK: motion calibration, dead zone, missing sensor, axis mapping and optic selection\n";
}
