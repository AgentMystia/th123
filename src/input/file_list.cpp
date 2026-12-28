#include "input/file_list.h"
#include "io/system.h"

CFileList::CFileList() {
    max_bytes = 0;
    suffix_bytes = 4;
    include_directories = false;
}

CFileList::~CFileList() {}

void CFileList::TrimName(std::string& name) const {
    if (suffix_bytes) {
        name.erase(name.size() - suffix_bytes, suffix_bytes);
    }
    if (max_bytes) {
        size_t offset = 0;
        while (offset < name.size()) {
            offset += 1 + g_System.IsSjisLeadByte(name[offset]);
            if (offset >= max_bytes) {
                name.erase(offset, name.size() - offset);
            }
        }
    }
}

unsigned CFileList::Count() const {
    return names.size();
}

std::string* CFileList::Name(unsigned index) {
    if (index >= names.size()) {
        return NULL;
    }
    return &names[index];
}

void CFileList::DrawName(float x, float y, unsigned index) {
    if (index < names.size()) {
        pages[index / kRowsPerPage].Draw(x, y, 0, index % kRowsPerPage);
    }
}

bool CFileList::IsDirectory(unsigned index) const {
    if (index >= directories.size()) {
        return false;
    }
    return directories[index];
}

void CFileList::EnterDirectory(unsigned index) {
    if (index < names.size() && directories[index]) {
        current += "/" + names[index];
    }
}

size_t CFileList::AppendLabel(std::string& text, Names::iterator item) {
    std::string name = *item;
    TrimName(name);
    text += name;
    return name.size();
}

void CFileList::Clear() {
    for (size_t i = 0; i < textures.size(); ++i) {
        g_TextureManager.Release(textures[i]);
    }
    pages.clear();
    names.clear();
    textures.clear();
}
