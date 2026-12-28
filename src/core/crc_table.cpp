// The resource index uses the first table of the zlib CRC-32 interface.
// Compute the 256 remainders at compile time, with no initialization code.
namespace {

template<unsigned long Remainder, int Bits = 8>
struct ByteCrc : ByteCrc<(Remainder >> 1) ^ ((Remainder & 1) ? 0xedb88320ul : 0),
                         Bits - 1> {};

template<unsigned long Remainder>
struct ByteCrc<Remainder, 0> {
    enum { value = Remainder };
};

} // namespace

#define CRC_FOUR(n) ByteCrc<n>::value, ByteCrc<n + 1>::value, \
                    ByteCrc<n + 2>::value, ByteCrc<n + 3>::value
#define CRC_ROW(n) CRC_FOUR(n), CRC_FOUR(n + 4), CRC_FOUR(n + 8), CRC_FOUR(n + 12)

extern const unsigned long kCrcTable[256] = {
    CRC_ROW(0x00), CRC_ROW(0x10), CRC_ROW(0x20), CRC_ROW(0x30),
    CRC_ROW(0x40), CRC_ROW(0x50), CRC_ROW(0x60), CRC_ROW(0x70),
    CRC_ROW(0x80), CRC_ROW(0x90), CRC_ROW(0xa0), CRC_ROW(0xb0),
    CRC_ROW(0xc0), CRC_ROW(0xd0), CRC_ROW(0xe0), CRC_ROW(0xf0)
};

#undef CRC_ROW
#undef CRC_FOUR

extern "C" const unsigned long* get_crc_table() {
    return kCrcTable;
}
