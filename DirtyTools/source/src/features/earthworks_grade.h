#pragma once
#include <cstdint>

namespace earth::grades {
inline constexpr const char* names[]={"Red","Blue","Yellow","Green","Black","Purple","Pink","Cyan"};
// Read live groups on the simulation thread. Empty groups never appear as choices.
unsigned available();
int closest(double x,double z);
bool height(int area,double x,double z,double& y);
}
