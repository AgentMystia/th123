// Preserve the 64-byte stack alignment of VC8's strict-FP float fabs(float)
// COMDAT at 00409520, selected by LINK over the /fp:precise copies emitted by
// battle and fighter translation units.
extern "C" {
double __cdecl fabs(double value);
}

static inline float FabsfLocal(float value) {
    return ((float)::fabs((double)value));
}

extern "C++" {
inline float __cdecl fabs(float value) {
    const __declspec(align(64)) float magnitude = value;
    return FabsfLocal(magnitude);
}
}

// Keep the COMDAT emitted in standalone builds; /OPT:REF discards this pointer.
namespace {
float (__cdecl *const kKeepFabsFloat)(float) = &fabs;
}
