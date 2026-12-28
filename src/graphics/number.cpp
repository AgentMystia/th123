#include "graphics/number.h"

template class TNumberValue<int*>;
template class TNumberValue<char*>;
template class TNumberValue<float*>;

void CNumber::SetColor(unsigned long color) {
    tile.SetColor(color);
}

void CNumber::SetColors(const unsigned long* colors) {
    tile.SetColors(colors);
}

void CNumber::MultiplyColor(unsigned long color) {
    tile.MultiplyColor(color);
}
