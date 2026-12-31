"""Select every input of the final application link without reading the PE."""

from dataclasses import dataclass
from pathlib import Path

from build import compile_objects
from compare import Entry, index_objects, read_catalogs
from cpp_initializers import Initializers
from linked_sdk import LinkSDK, link_sdk
from matcher_archive import MatcherArchive, matcher_archive
from project import CONFIG, catalogs, library_owners, link_order
from runtime import Library, add_runtime, load_libraries
from text_layout import TextLayout, text_layout


@dataclass(frozen=True)
class ApplicationInputs:
    """The reviewed objects, archives, order and SDK inputs of the application."""

    version: str
    snapshot: Path
    entries: dict[str, Entry]
    objects: list[Path]
    libraries: list[Library]
    matcher: MatcherArchive
    layout: TextLayout
    runtime: dict[str, str]
    sdk: LinkSDK | None

    def link_objects(self) -> list[Path]:
        """Application objects without the members that are built into matcher.lib."""
        return [obj for obj in self.objects
                if not self.matcher or obj not in self.matcher.inputs]


def prepare(version: str, snapshot: Path, work: Path, *, sdk: bool = True) -> ApplicationInputs:
    """Reproduce the reviewed selection used by both diagnostic links.

    Nothing in this path reads the original executable. The published snapshot
    supplies the import slots and the recorded addresses of the address book.
    """
    modules, configs = catalogs()
    entries = read_catalogs(configs)
    owners = library_owners()
    objects = link_order(compile_objects(modules, version, False))
    index = index_objects(objects)
    libraries = load_libraries(configs, version)
    # Only the application needs retail startup order. Keep the independent
    # forced-provider link in its original module order and check its own table.
    if any(lib.callbacks for lib in libraries):
        initializers = Initializers.collect(objects, entries, None)
        objects, _ = initializers.arrange(objects, index, owners)
        ranks = {path: i for i, path in enumerate(objects)}
        for definitions in index.values():
            if len(definitions) > 1:
                definitions.sort(key=lambda d: ranks[d.path])
    runtime = add_runtime(libraries, entries, index)
    matcher = matcher_archive(CONFIG["link"].get("matcher"), objects, entries, index,
                              owners, libraries)
    layout = text_layout(CONFIG["link"].get("text_prefix_end"),
                         CONFIG["link"].get("text_ranges"), objects, entries, index, owners,
                         matcher_members=matcher.inputs)
    extra = link_sdk(work, entries, snapshot, None) if sdk else None
    return ApplicationInputs(version, snapshot, entries, objects, libraries, matcher,
                             layout, runtime, extra)
