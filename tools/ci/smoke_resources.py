"""Run the native resource compiler with a synthetic 32x32 indexed icon."""

from pathlib import Path
from struct import pack
from tempfile import TemporaryDirectory

from project import ROOT
from resources import GROUP, ICON, MANIFEST, build, icon_file, records


def main() -> None:
    # A 16-color palette, 32x32 four-bit XOR bitmap and one-bit AND mask.
    header = pack("<IiiHHIIiiII", 40, 32, 64, 1, 4, 0, 0, 0, 0, 0, 0)
    dib = header + bytes(16 * 4) + bytes(32 * 16) + bytes(32 * 4)
    expected = pack("<HHHBBBBHHIH", 0, 1, 1, 32, 32, 16, 0, 1, 4, len(dib), 1)
    out = ROOT / "build"
    out.mkdir(exist_ok=True)
    with TemporaryDirectory(dir=out) as folder:
        compiled, data = build(icon_file(dib), Path(folder))
    resources = records(compiled)
    if (resources[ICON] != dib or resources[GROUP] != expected or len(resources[MANIFEST]) != 86
            or len(data) != 1084):
        raise ValueError("unexpected resource compiler output")
    print("Compiled icon group and manifest using a synthetic bitmap")


if __name__ == "__main__":
    main()
