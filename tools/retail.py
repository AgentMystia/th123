"""Read file-backed data and named import slots at their preferred PE addresses."""

import re

import pefile


class ImportTable:
    """Named PE imports needed to place COFF relocations at their reviewed VAs."""

    def __init__(self, imports: dict[str, int]):
        self.imports = imports

    def import_address(self, name: str) -> int | None:
        match = re.fullmatch(r"__imp__([^@]+)(?:@\d+)?", name)
        return self.imports.get(match[1]) if match else None


class Retail(ImportTable):
    def __init__(self, data: bytes):
        self.data = data
        pe = pefile.PE(data=data, fast_load=True)
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"]])
        if pe.FILE_HEADER.Machine != 0x14C or pe.OPTIONAL_HEADER.Magic != 0x10B:
            raise ValueError("expected an x86 PE32 executable")
        self.base = pe.OPTIONAL_HEADER.ImageBase
        self.entry = self.base + pe.OPTIONAL_HEADER.AddressOfEntryPoint
        self.sections = pe.sections
        self.imports = {}
        for library in pe.DIRECTORY_ENTRY_IMPORT:
            for symbol in library.imports:
                if symbol.name:
                    name = symbol.name.decode("ascii")
                    if name in self.imports:
                        raise ValueError(f"ambiguous import {name}")
                    self.imports[name] = symbol.address

    def section(self, address: int):
        for section in self.sections:
            start = self.base + section.VirtualAddress
            if start <= address < start + section.Misc_VirtualSize:
                return section
        raise ValueError(f"address {address:#x} is outside the image")

    def read(self, address: int, size: int, *, code: bool = False) -> bytes:
        section = self.section(address)
        offset = address - self.base - section.VirtualAddress
        limit = min(section.Misc_VirtualSize, section.SizeOfRawData)
        if size <= 0 or offset + size > limit:
            raise ValueError(f"range {address:#x}+{size} is not backed by a single file section")
        if bool(section.IMAGE_SCN_CNT_CODE) != code:
            raise ValueError(f"wrong section for {address:#x}")
        pos = section.PointerToRawData + offset
        return self.data[pos:pos + size]
