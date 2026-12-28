#pragma once

void SeedRandom(unsigned int seed);
unsigned int RandomU32();

// The game divides by (UINT_MAX / limit) and never clamps the quotient.
// The caller must supply a nonzero limit. A result >= limit is possible.
unsigned int RandomRange(unsigned int limit);
