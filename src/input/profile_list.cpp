#include "input/file_list.h"
#include "io/profiles.h"

CProfileList::CProfileList() {
    pattern = "profile/*.pf";
    max_bytes = 24;
    suffix_bytes = 3;
}

void CProfileList::Refresh() {
    CFileList::Refresh();
    if (names.empty()) {
        EnsureDefaultProfiles();
        CFileList::Refresh();
    }
}
