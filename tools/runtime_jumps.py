"""Verify the one absolute symbol used by VC8's two C jump routines."""

import hashlib
from collections.abc import Iterator
from pathlib import Path
from typing import TYPE_CHECKING

from coff import DIR32, Object, Relocation, Section, Symbol

if TYPE_CHECKING:
    from compare import Definition
    from runtime import Library

EXCEPT_LIST = "__except_list"
PROVIDER = "build/intel/mt_obj/exsup.obj"
ROUTINES = {
    "build/intel/mt_obj/longjmp.obj": "_longjmp",
    "build/intel/mt_obj/setjmp3.obj": "__setjmp3",
}


def absolute_source(archive: str, requested: list[str],
                    members: Iterator[tuple[str, bytes]], *,
                    handler_block: bool = False) -> str | None:
    """Validate the absolute definition separately from any registered code."""
    if not handler_block and not ROUTINES.keys() & set(requested):
        return None
    if (archive != "libcmt" or not ROUTINES.keys() <= set(requested)
            or (PROVIDER in requested) != handler_block):
        raise ValueError("expected the two VC8 C jump members in libcmt")
    source = None
    for name, data in members:
        if Path(name).name.lower() == "exsup.obj" and name != PROVIDER:
            raise ValueError("ambiguous __except_list provider")
        if name != PROVIDER and EXCEPT_LIST.encode() not in data:
            continue
        symbols = [s for s in Object.parse(data).symbols.values()
                   if s.name == EXCEPT_LIST or s.fallback == EXCEPT_LIST]
        if name == PROVIDER:
            if source or symbols != [Symbol(EXCEPT_LIST, 0, -1, False)]:
                raise ValueError("expected a unique absolute __except_list at zero")
            source = hashlib.sha256(data).hexdigest()
        elif symbols and symbols != [Symbol(EXCEPT_LIST, 0, 0, False)]:
            raise ValueError("unexpected __except_list definition")
    if not source:
        raise ValueError("missing __except_list provider")
    return source


def jump_reference(name: str, obj: Object, entry: Symbol, code: Section) -> Relocation | None:
    if name not in ROUTINES:
        return None
    symbols = [s for s in obj.symbols.values() if s.name == EXCEPT_LIST]
    uses = [r for section in obj.sections.values() for r in section.relocations
            if r.target.name == EXCEPT_LIST]
    if (entry.name != ROUTINES[name] or symbols != [Symbol(EXCEPT_LIST, 0, 0, False)]
            or len(uses) != 1 or uses[0] not in code.relocations or uses[0].kind != DIR32
            or code.data[uses[0].offset:uses[0].offset + 4] != bytes(4)):
        raise ValueError(f"invalid __except_list reference in {name}")
    return uses[0]


def absolute_value(definition: "Definition", rel: Relocation) -> int:
    from runtime import SingleFunction

    if type(definition) is not SingleFunction or definition.jump_reference is not rel:
        raise ValueError("unverified __except_list relocation")
    return 0


def check_jump_map(path: Path, libraries: list["Library"]) -> None:
    if not any(lib.jump_source for lib in libraries):
        return
    public = False
    found = False
    for line in path.read_text(encoding="cp932", errors="replace").splitlines():
        fields = line.split()
        if fields[:4] == ["Address", "Publics", "by", "Value"]:
            public = True
        elif fields == ["Static", "symbols"]:
            public = False
        elif EXCEPT_LIST in fields:
            if (found or not public
                    or fields != ["0000:00000000", EXCEPT_LIST, "00000000", "<absolute>"]):
                raise ValueError(f"{path}: expected one absolute __except_list at zero")
            found = True
    if not found:
        raise ValueError(f"{path}: missing absolute __except_list")
