#pragma once

// Non-cryptographic ID for the resource-name tables. Pass the byte count
// without the terminating zero. Null names and empty names both map to zero.
unsigned int ResourceKey(const char* name, int length);
