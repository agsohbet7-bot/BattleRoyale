#include "KHSim.h"
#include <fstream>
#include <iomanip>
#include <memory>
#include <string>
int main(int argc, char **argv)
{
    if (argc != 2)
        return 1;
    for (int choice : {0, 1})
    {
        auto region = std::make_unique<kh::Region>();
        auto &m = *region;
        m.build(choice);
        std::ofstream out(std::string(argv[1]) + "/Map" + std::to_string(choice) + ".txt");
        if (!out)
            return 2;
        const int side = choice ? 160 : 256;
        out << std::fixed << std::setprecision(3) << m.radius << " " << side << "\n";
        for (int j = 0; j <= side; ++j)
        {
            for (int i = 0; i <= side; ++i)
                out << m.ground({m.radius * (i * 2. / side - 1), m.radius * (j * 2. / side - 1)}) << " ";
            out << "\n";
        }
        auto row = [&](std::string family, std::string name, kh::V p, double z, double scale = 1.) {
            out << family << " " << name << " " << p.x << " " << p.y << " " << z << " " << scale << "\n";
        };
        const std::string names[] = {"House", "Hall", "Container", "Pine", "Stone", "DockCrane", "Bridge"};
        for (auto &a : m.props)
        {
            auto name = names[int(a.shape)];
            if (name == "Container" || name == "Pine")
                name += std::to_string(a.style);
            row("Field", name, a.p, a.z, a.scale);
        }
        for (auto &c : m.vehicles)
            row("Garage", kh::cars[c.kind], c.p, m.land(c.p));
        for (auto &s : m.sites)
            row("Supply", "Crate", s.p, m.land(s.p));
        for (int j = 0; j < int(m.names.size()); ++j)
            row("Signs", std::to_string(j), m.names[j].pos, m.land(m.names[j].pos) + 38);
    }
}
