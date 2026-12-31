#include "io/package_file.h"
#include "io/archive.h"
#include "core/critical_section_cleanup.h"
#include "core/random.h"
#include "core/resource_key.h"

#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace {

const DWORD kTableSeedOffset = 6;
const unsigned char kTableXorKey = 0xc5;
const unsigned char kTableXorStep = 0x83;
const unsigned char kTableXorStepDelta = 0x53;

} // namespace

struct PackageEntry {
    char* name;
    unsigned int archive;
    DWORD length;
    DWORD origin;
    PackageEntry* next;

    PackageEntry(const char* entry_name, unsigned int archive_index, DWORD entry_length,
                 DWORD entry_origin);
    // Shallow copy of next is only safe because temporaries inserted into the
    // map always have next == 0.
    PackageEntry(const PackageEntry& other);
    ~PackageEntry();

private:
    PackageEntry& operator=(const PackageEntry&);
};

TH123_SIZE(PackageEntry, 0x14);
TH123_OFFSET(PackageEntry, name, 0x00);
TH123_OFFSET(PackageEntry, archive, 0x04);
TH123_OFFSET(PackageEntry, length, 0x08);
TH123_OFFSET(PackageEntry, origin, 0x0c);
TH123_OFFSET(PackageEntry, next, 0x10);

PackageEntry::PackageEntry(const char* entry_name, unsigned int archive_index, DWORD entry_length,
                           DWORD entry_origin) {
    const size_t capacity = std::strlen(entry_name) + 1;
    name = new char[capacity];
    strcpy_s(name, capacity, entry_name);
    archive = archive_index;
    length = entry_length;
    origin = entry_origin;
    next = 0;
}

PackageEntry::PackageEntry(const PackageEntry& other) {
    const size_t capacity = std::strlen(other.name) + 1;
    name = new char[capacity];
    strcpy_s(name, capacity, other.name);
    archive = other.archive;
    length = other.length;
    origin = other.origin;
    next = other.next;
}

PackageEntry::~PackageEntry() {
    if (name)
        delete[] name;
    if (next)
        delete next;
}

struct PackageSystem {
    typedef std::map<unsigned int, PackageEntry> Entries;

    CCriticalSection lock;
    std::vector<std::string> archives;
    Entries entries;

    PackageSystem();
    ~PackageSystem();

    void AddEntry(const char* name, unsigned int archive, DWORD length, DWORD origin);
};

// Keep node allocation out of line so both _Buynode overloads call 0041d520.
struct PackageTreeAccess : PackageSystem::Entries::_Mybase {
    typedef _Nodeptr NodePtr;
};
template __declspec(noinline) PackageTreeAccess::NodePtr
    std::_Allocate(size_t, PackageTreeAccess::NodePtr);

TH123_SIZE(PackageSystem, 0x38);
TH123_OFFSET(PackageSystem, lock, 0x00);
TH123_OFFSET(PackageSystem, archives, 0x1c);
TH123_OFFSET(PackageSystem, entries, 0x2c);

PackageSystem::PackageSystem() {
    g_PackageCount = 0;
}

PackageSystem::~PackageSystem() {
    archives.clear();
    entries.clear();
    g_PackageCount = 0;
}

void PackageSystem::AddEntry(const char* name, unsigned int archive, DWORD length, DWORD origin) {
    const unsigned int key = ResourceKey(name, static_cast<int>(std::strlen(name)));
    std::map<unsigned int, PackageEntry>::iterator it = entries.find(key);
    if (it == entries.end()) {
        std::map<unsigned int, PackageEntry>::value_type item(
            key, PackageEntry(name, archive, length, origin));
        entries.insert(item);
        return;
    }

    PackageEntry* slot = &it->second;
    while (_stricmp(slot->name, name) != 0) {
        if (!slot->next) {
            slot->next = new PackageEntry(name, archive, length, origin);
            return;
        }
        slot = slot->next;
    }
    slot->archive = archive;
    slot->length = length;
    slot->origin = origin;
}

PackageSystem g_Packages;

bool __fastcall RegisterArchive(const char* path) {
    HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, 0);
    if (file == INVALID_HANDLE_VALUE)
        return false;

    unsigned short count = 0;
    DWORD table_size = 0;
    const unsigned int archive_index = static_cast<unsigned int>(g_Packages.archives.size());
    DWORD read_bytes = 0;
    g_Packages.archives.push_back(std::string(path));
    g_PackageCount = static_cast<unsigned int>(g_Packages.archives.size());

    ReadFile(file, &count, sizeof(count), &read_bytes, 0);
    ReadFile(file, &table_size, sizeof(table_size), &read_bytes, 0);

    unsigned char* table = new unsigned char[table_size];
    ReadFile(file, table, table_size, &read_bytes, 0);
    CloseHandle(file);

    SeedRandom(table_size + kTableSeedOffset);
    for (DWORD i = 0; i < table_size; ++i)
        table[i] ^= static_cast<unsigned char>(RandomU32());

    unsigned char key = kTableXorKey;
    unsigned char step = kTableXorStep;
    for (DWORD i = 0; i < table_size; ++i) {
        table[i] ^= key;
        key = static_cast<unsigned char>(key + step);
        step = static_cast<unsigned char>(step + kTableXorStepDelta);
    }

    unsigned char* cursor = table;
    for (unsigned int i = 0; i < count; ++i) {
        DWORD origin = 0;
        DWORD length = 0;
        std::memcpy(&origin, cursor, sizeof(origin));
        cursor += sizeof(origin);
        std::memcpy(&length, cursor, sizeof(length));
        cursor += sizeof(length);
        const unsigned int name_length = *cursor++;
        char name[MAX_PATH];
        std::memcpy(name, cursor, name_length);
        name[name_length] = 0;
        cursor += name_length;
        g_Packages.AddEntry(name, archive_index, length, origin);
    }

    delete[] table;
    return true;
}

HANDLE __stdcall OpenPackageFile(const char* path, DWORD* length, DWORD* origin) throw() {
    const unsigned int key = ResourceKey(path, static_cast<int>(std::strlen(path)));
    std::map<unsigned int, PackageEntry>::iterator it = g_Packages.entries.find(key);
    if (it != g_Packages.entries.end()) {
        PackageEntry* entry = &it->second;
        if (entry->next) {
            // Retail skips the name check when the hash bucket has only one entry.
            while (_stricmp(entry->name, path) != 0) {
                entry = entry->next;
                if (!entry)
                    return 0;
            }
        }

        *length = entry->length;
        *origin = entry->origin;
        const std::string& archive_path = g_Packages.archives[entry->archive];
        HANDLE file = CreateFileA(archive_path.c_str(), GENERIC_READ, FILE_SHARE_READ, 0,
                                  OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
        if (file != INVALID_HANDLE_VALUE) {
            SetFilePointer(file, static_cast<LONG>(*origin), 0, FILE_BEGIN);
            return file;
        }
    }
    return 0;
}

bool CPackageFileReader::Read(void* buffer, DWORD bytes) {
    if (origin + length < position + bytes)
        bytes = origin + length - position;
    ReadFile(handle, buffer, bytes, &transferred, 0);
    if (transferred == 0)
        return false;

    position += transferred;
    unsigned char* cursor = static_cast<unsigned char*>(buffer);
    for (DWORD i = 0; i < bytes; ++i)
        cursor[i] ^= offset_tag;
    return true;
}
