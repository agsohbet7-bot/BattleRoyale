#pragma once
#include <algorithm>
#include <cmath>
namespace kh
{
struct Motion
{
    struct Pair
    {
        double x = 0, y = 0;
    };
    Pair center, total;
    double elapsed = 0, lastSignal = -100;
    int samples = 0;
    bool calibrating = false, calibrated = false, failed = false;
    void reset()
    {
        elapsed = 0;
        samples = 0;
        total = {};
        calibrating = true;
        calibrated = failed = false;
    }
    Pair sample(double x, double y, double z, double dt, double now, bool swap)
    {
        if (!std::isfinite(x + y + z + dt + now) || dt <= 0)
            return {};
        if (x * x + y * y + z * z > 0.00000001)
            lastSignal = now;
        Pair v = swap ? Pair{y, -z} : Pair{-z, x};
        if (calibrating)
        {
            elapsed += dt;
            if (std::abs(x) + std::abs(y) + std::abs(z) < .16 && x * x + y * y + z * z > 0)
            {
                ++samples;
                total.x += v.x;
                total.y += v.y;
            }
            if (elapsed >= 1.6)
            {
                calibrating = false;
                if (samples >= 15)
                {
                    center = {total.x / samples, total.y / samples};
                    calibrated = true;
                }
                else
                    failed = true;
            }
            return {};
        }
        auto integrate = [&](double value) {
            return std::abs(value) < .003 ? 0. : std::clamp(value, -7., 7.) * std::min(dt, .055);
        };
        if (x == 0 && y == 0 && z == 0)
            return {};
        return {integrate(v.x - center.x), integrate(v.y - center.y)};
    }
};
inline int magnificationIndex(int lens)
{
    return lens == 3 ? 1 : lens == 4 ? 2 : lens == 6 ? 3 : lens == 8 ? 4 : 0;
}
} // namespace kh
