#include "input/file_list.h"

const std::string& CFileList::CurrentDirectory() const {
    return current;
}

int CFileList::FindName(const std::string& name) const {
    for (Names::const_iterator it = names.begin(); it != names.end(); ++it) {
        if (_stricmp(it->c_str(), name.c_str()) == 0) {
            return it - names.begin();
        }
    }
    return -1;
}

bool CFileList::BackToParent() {
    if (current == root) {
        return true;
    }
    current.erase(current.rfind('/'));
    return false;
}

bool CFileList::Contains(const std::string& name) const {
    for (Names::const_iterator it = names.begin(); it != names.end(); ++it) {
        if (_stricmp(it->c_str(), name.c_str()) == 0) {
            return true;
        }
    }
    return false;
}
