#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace earth {
struct Material { const char* name; double density; };
// Nominal bulk densities from staging 27184849, materials/materials.toml, kg/m3.
inline constexpr Material materials[] = {
    {"sand",1600},{"gravel",1800},{"clay",1600},{"asphalt",2400},{"ice",917},
    {"snow",200},{"rock",2700},{"roadmix",1900},{"concrete",2400},{"duff",1300},
    {"topsoil",1300},{"moraine",1800},{"dirt",1600},{"quartz",3400},{"quartz_gravel",3000},
    {"rusty_ore",3000},{"blue_ore_2",3000},{"rusty_ore_2",3000}
};
struct Cell {
    unsigned char geometry[12], material[4];
    float depth[4];
};
static_assert(sizeof(Cell) == 32);
inline int top(const Cell& c) {
    int last = -1;
    for (int i=0; i<4; ++i) {
        if (!std::isfinite(c.depth[i]) || c.depth[i]<0) return -2;
        if (c.depth[i]>0) {
            if (last != i-1) return -2;
            last=i;
        }
    }
    return last;
}
// Returns the editable surface layer. Preserve bedrock, unsupported layouts and buried layers.
inline int slot(const Cell& c, int material, bool remove) {
    int t=top(c);
    if (t < -1) return -1;
    if (t >= 0 && (c.material[t]&31)==material) return t;
    return !remove && t<3 ? t+1 : -1;
}
inline double weight(double distance, double radius, bool cone) {
    if (!(radius>0 && distance<radius)) return 0;
    return cone ? 1-distance/radius : 1;
}
inline double volume(double tonnes, double density) { return tonnes*1000.0/density; }
inline double mass(double cubicMetres, double density) { return cubicMetres*density/1000.0; }
}
