"""Translate VC8 MAP positions into checked, file-backed PE32 locations."""

import re
from pathlib import Path

import pefile


class LinkedImage:
    def __init__(self, image: Path):
        self.data = image.read_bytes()
        try:
            self.pe = pefile.PE(data=self.data, fast_load=True)
        except pefile.PEFormatError as error:
            raise ValueError(f"{image}: invalid diagnostic PE") from error
        if self.pe.FILE_HEADER.Machine != 0x14C or self.pe.OPTIONAL_HEADER.Magic != 0x10B:
            raise ValueError(f"{image}: expected a VC8 x86 image")
        self.base = self.pe.OPTIONAL_HEADER.ImageBase

    def locate(self, position: str, name: bytes, size: int) -> tuple[int, int]:
        if not re.fullmatch("[0-9a-fA-F]{4}:[0-9a-fA-F]{8}", position):
            raise ValueError("malformed runtime MAP position")
        number, offset = (int(v, 16) for v in position.split(":"))
        if not 1 <= number <= len(self.pe.sections):
            raise ValueError("unexpected runtime MAP segment")
        section = self.pe.sections[number - 1]
        start = section.PointerToRawData
        if (size <= 0 or section.Name.rstrip(b"\0") != name
                or bool(section.IMAGE_SCN_CNT_CODE) != (name == b".text")
                or bool(section.IMAGE_SCN_MEM_EXECUTE) != (name == b".text")
                or bool(section.IMAGE_SCN_MEM_WRITE) != (name == b".data")
                or start < self.pe.OPTIONAL_HEADER.SizeOfHeaders
                or start + section.SizeOfRawData > len(self.data)
                or offset + size > min(section.SizeOfRawData, section.Misc_VirtualSize)):
            raise ValueError(f"invalid runtime MAP location {position}")
        return self.base + section.VirtualAddress + offset, start + offset
