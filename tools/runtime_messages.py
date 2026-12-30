"""Check the VC8 runtime diagnostic strings and their private message table."""

from dataclasses import dataclass
from pathlib import Path
from struct import pack, unpack_from

from coff import CODE, COMDAT, DIR32, INITIALIZED, SELECT_ANY, SELECT_NODUPLICATES, Object
from compare import Entry
from runtime_image import LinkedImage

MEMBER = "build/intel/mt_obj/crt0msg.obj"
OWNER = "libcmt:crt0msg.obj"
WRITER = "__NMSG_WRITE"
TABLE = "_rterrs"
CODES = (2, 8, 9, 10, 16, 17, 18, 19, 24, 25, 26, 27, 28, 30, 31, 32, 33, 34, 120, 121, 122, 252, 255)
NEWLINE = "??_C@_02PCIJFNDE@?$AN?6?$AA@"


@dataclass(frozen=True)
class Messages:
    strings: tuple[tuple[str, bytes], ...]
    references: tuple[tuple[int, int], ...]
    writer_size: int

    @classmethod
    def collect(cls, obj: Object) -> "Messages":
        roots = [(s, z) for s, z in obj.definitions() if s.name == TABLE]
        writers = [(s, z) for s, z in obj.definitions() if s.name == WRITER]
        if len(roots) != 1 or len(writers) != 1:
            raise ValueError("expected one runtime message table and writer")
        table, data = roots[0]
        writer, code = writers[0]
        if (not table.static or table.external or table.offset or table.is_function
                or data.name != ".data" or len(data.data) != 8 * len(CODES)
                or len(data.relocations) != len(CODES)):
            raise ValueError("invalid runtime message table")
        strings = {}
        for i, rel in enumerate(sorted(data.relocations, key=lambda r: r.offset)):
            target = rel.target
            section = obj.sections.get(target.section)
            if (rel.kind != DIR32 or rel.offset != i * 8 + 4
                    or unpack_from("<II", data.data, i * 8) != (CODES[i], 0)
                    or not target.external or target.is_function or target.offset or target.fallback
                    or target.name in strings or not target.name.startswith("??_C@_0")
                    or not section or section.name != ".rdata" or section.relocations
                    or section.flags & (INITIALIZED | COMDAT) != INITIALIZED | COMDAT
                    or section.selection != SELECT_ANY or not section.data.endswith(b"\0")
                    or b"\0" in section.data[:-1]):
                raise ValueError(f"invalid runtime message at index {i}")
            strings[target.name] = section.data
        if tuple(strings)[CODES.index(252)] != NEWLINE or strings[NEWLINE] != b"\r\n\0":
            raise ValueError("expected the shared runtime line break")

        # _rterrs is static. The writer addresses its first record once and
        # indexes the pointer field from two call sites.
        if (not writer.external or not writer.is_function or writer.offset or writer.fallback
                or code.name != ".text" or code.flags & (CODE | COMDAT) != CODE | COMDAT
                or code.selection != SELECT_NODUPLICATES):
            raise ValueError("invalid runtime message writer")
        references = []
        for rel in sorted(code.relocations, key=lambda r: r.offset):
            if rel.target.name != TABLE:
                continue
            if (rel.target != table or rel.kind != DIR32
                    or not 0 <= rel.offset <= len(code.data) - 4):
                raise ValueError("invalid runtime message reference")
            references.append((rel.offset, unpack_from("<I", code.data, rel.offset)[0]))
        if [offset for _, offset in references] != [0, 4, 4]:
            raise ValueError("incorrect runtime message references")
        return cls(tuple(strings.items()), tuple(references), len(code.data))

    def check_entries(self, entries: dict[str, Entry]) -> None:
        for key, data in self.strings:
            entry = entries.get(key)
            if (not entry or entry.symbol != key or entry.kind != "literal" or entry.prefix
                    or entry.size != len(data) or (key != NEWLINE and entry.module != "runtime")):
                raise ValueError(f"missing complete runtime message {key}")
        writer = entries.get(WRITER)
        if (not writer or writer.symbol != WRITER or writer.module != "runtime"
                or writer.kind != "library" or writer.prefix or writer.size != self.writer_size):
            raise ValueError("missing complete runtime message writer")

    def check_link(self, path: Path, image: Path | None, providers: dict[str, str]) -> None:
        if image is None:
            raise ValueError("runtime messages require a linked image")
        linked = LinkedImage(image)
        strings = dict(self.strings)
        addresses = {}
        public = False
        for line in path.read_text(encoding="cp932", errors="replace").splitlines():
            fields = line.split()
            if fields[:4] == ["Address", "Publics", "by", "Value"]:
                public = True
            elif fields == ["Static", "symbols"]:
                public = False
            elif len(fields) >= 2 and fields[1] == TABLE:
                raise ValueError("runtime message table must remain private")
            elif len(fields) >= 2 and (fields[1] in strings or fields[1] == WRITER):
                key = fields[1]
                is_code = key == WRITER
                # The pooled CRLF can come from a source object in either link.
                if (not public or key in addresses or len(fields) != (5 if is_code else 4)
                        or (is_code and fields[3] != "f")
                        or (key != NEWLINE and (providers.get(key) != OWNER or fields[-1] != OWNER))):
                    raise ValueError(f"invalid runtime message label {key}")
                length = self.writer_size if is_code else len(strings[key])
                va, pos = linked.locate(fields[0], b".text" if is_code else b".rdata", length)
                if (fields[2].lower() != f"{va:08x}"
                        or (not is_code and linked.data[pos:pos + length] != strings[key])):
                    raise ValueError(f"incorrect linked runtime message {key}")
                addresses[key] = va
                if is_code:
                    code = pos
        if addresses.keys() != strings.keys() | {WRITER}:
            raise ValueError("missing runtime message labels")
        bases = {unpack_from("<I", linked.data, code + i)[0] - addend
                 for i, addend in self.references}
        if len(bases) != 1:
            raise ValueError("inconsistent linked runtime message references")
        base, = bases
        expected = b"".join(pack("<II", n, addresses[key]) for n, key in zip(CODES, strings))
        for i, section in enumerate(linked.pe.sections, 1):
            offset = base - linked.base - section.VirtualAddress
            if 0 <= offset < section.Misc_VirtualSize:
                _, pos = linked.locate(f"{i:04x}:{offset:08x}", b".data", len(expected))
                if linked.data[pos:pos + len(expected)] == expected:
                    print(f"Verified {len(CODES)} runtime message records in {path.name}")
                    return
                break
        raise ValueError("incorrect linked runtime message table")
