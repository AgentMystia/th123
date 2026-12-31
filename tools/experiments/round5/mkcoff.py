"""Write a minimal i386 COFF object holding one function COMDAT that calls an external symbol.

mkcoff.py OUT FUNC TARGET [options]
  --align 1|2|4|8|16|32   section alignment (default 16)
  --sel 1|2|3|4           COMDAT selection (default 2 = ANY)
  --no-code-flag          drop IMAGE_SCN_CNT_CODE (keep MEM_EXECUTE|READ)
  --data-flags            MEM_READ only, no CNT_CODE (a function in a data-looking section)
  --notype                symbol type 0 instead of 0x20 (function)
  --static                function symbol storage class 3 (static) instead of 2 (external)
  --no-debugf             omit the associated .debug$F COMDAT
  --section NAME          section name (default .text)
  --discardable           add IMAGE_SCN_MEM_DISCARDABLE
  --pad N                 append N int3 bytes to the function body
  --extra-call SYM        add a second call to SYM before the pop
  --wrapper NAME          add a second function COMDAT NAME that calls FUNC (keeps a static FUNC alive)
  --extra-label SYM       add a label symbol (storage class 6) at offset 0 of the function section
  --debugf HEX            16 bytes of the associated .debug$F record (default is cl's frame record)
"""
import struct
import sys

out, func, target = sys.argv[1:4]
opts = sys.argv[4:]


def opt(name, default):
    return opts[opts.index(name) + 1] if name in opts else default


align = int(opt("--align", "16"))
sel = int(opt("--sel", "2"))
symtype = 0 if "--notype" in opts else 0x20
storage = 3 if "--static" in opts else 2
debugf = "--no-debugf" not in opts
secname = opt("--section", ".text")
pad = int(opt("--pad", "0"))
extra_call = opt("--extra-call", None)
wrapper = opt("--wrapper", None)
extra_label = opt("--extra-label", None)
debugf_hex = opt("--debugf", "000000000b0000000000000001000200")
ALIGN = {1: 0x00100000, 2: 0x00200000, 4: 0x00300000, 8: 0x00400000, 16: 0x00500000, 32: 0x00600000}
flags = ALIGN[align] | 0x1000 | (0x02000000 if "--discardable" in opts else 0)
if "--data-flags" in opts:
    flags |= 0x40000000 | 0x40
elif "--no-code-flag" in opts:
    flags |= 0x60000000
else:
    flags |= 0x60000000 | 0x20

# push esi; mov esi, ecx; call target; [call extra;] pop esi; ret; [int3 padding]
body = bytes.fromhex("568bf1e800000000")
calls = [(3, target)]
if extra_call:
    body += bytes.fromhex("e800000000")
    calls.append((8, extra_call))
body += bytes.fromhex("5ec3") + b"\xcc" * pad

strings = bytearray()
section_symbols = []
function_symbols = []


def add_name(raw: bytes) -> bytes:
    if len(raw) <= 8:
        return raw.ljust(8, b"\0")
    strings.extend(raw + b"\0")
    return struct.pack("<II", 0, 4 + len(strings) - len(raw) - 1)


symtab = bytearray()


def symbol(name_raw, value, section, typ, storage_class, aux=b""):
    symtab.extend(name_raw + struct.pack("<IhHBB", value, section, typ, storage_class, 1 if aux else 0))
    symtab.extend(aux)


def section_symbol(name, number, size, nrel, selection, parent):
    aux = struct.pack("<IHHI", size, nrel, 0, 0) + struct.pack("<HB", parent, selection) + b"\0\0\0"
    assert len(aux) == 18
    symbol(name.encode().ljust(8, b"\0"), 0, number, 0, 3, aux)


symbol_index = {}


def next_index():
    return len(symtab) // 18


# Function bytes of the wrapper: push esi; mov esi, ecx; call func; pop esi; ret
wrap_body = bytes.fromhex("568bf1e8000000005ec3")
wrap_calls = [(3, func)]

# Section 1: the function COMDAT.  Section 2: its .debug$F frame record (associative).
# Section 3: the optional wrapper COMDAT.
nsec = (2 if debugf else 1) + (1 if wrapper else 0)
idx = next_index()
section_symbol(secname, 1, len(body), len(calls), sel, 0)
if debugf:
    section_symbol(".debug$F", 2, 16, 1, 5, 1)
symbol_index[func] = next_index()
symbol(add_name(func.encode()), 0, 1, symtype, storage)
if extra_label:
    symbol(add_name(extra_label.encode()), 0, 1, 0, 6)
symbol_index[target] = next_index()
symbol(add_name(target.encode()), 0, 0, 0x20, 2)
if extra_call:
    symbol_index[extra_call] = next_index()
    symbol(add_name(extra_call.encode()), 0, 0, 0x20, 2)
if wrapper:
    wrap_sec = nsec
    section_symbol(secname, wrap_sec, len(wrap_body), len(wrap_calls), sel, 0)
    symbol_index[wrapper] = next_index()
    symbol(add_name(wrapper.encode()), 0, wrap_sec, 0x20, 2)
nsyms = len(symtab) // 18

offset = 20 + nsec * 40
data_at = offset
offset += len(body)
rel_at = offset
offset += len(calls) * 10
if debugf:
    f_data_at = offset
    offset += 16
    f_rel_at = offset
    offset += 10
if wrapper:
    w_data_at = offset
    offset += len(wrap_body)
    w_rel_at = offset
    offset += len(wrap_calls) * 10
symtab_at = offset
offset += len(symtab)
header = struct.pack("<HHIIIHH", 0x14C, nsec, 0, symtab_at, nsyms, 0, 0)

sections = struct.pack("<8sIIIIIIHHI", secname.encode().ljust(8, b"\0"), 0, 0, len(body),
                       data_at, rel_at, 0, len(calls), 0, flags)
if debugf:
    sections += struct.pack("<8sIIIIIIHHI", b".debug$F", 0, 0, 16, f_data_at, f_rel_at, 0, 1, 0,
                            0x42101040)
if wrapper:
    sections += struct.pack("<8sIIIIIIHHI", secname.encode().ljust(8, b"\0"), 0, 0, len(wrap_body),
                            w_data_at, w_rel_at, 0, len(wrap_calls), 0, flags)
image = bytearray(header + sections)
assert len(image) == data_at, (len(image), data_at)
image += body
for roff, tsym in calls:
    image += struct.pack("<IIH", roff, symbol_index[tsym], 0x14)
if debugf:
    image += bytes.fromhex(debugf_hex)
    image += struct.pack("<IIH", 0, symbol_index[func], 0x07)
if wrapper:
    image += wrap_body
    for roff, tsym in wrap_calls:
        image += struct.pack("<IIH", roff, symbol_index[tsym], 0x14)
assert len(image) == symtab_at
image += symtab
image += struct.pack("<I", 4 + len(strings)) + strings
with open(out, "wb") as stream:
    stream.write(image)
print(f"wrote {out}: {nsec} sections, {nsyms} symbols, {len(image)} bytes")
