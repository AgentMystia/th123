#include "input/file_list.h"
#include <windows.h>

// Directory browsing visits subdirectories first, then files matching the pattern.
void CFileList::Refresh() {
    names.clear();
    directories.clear();
    WIN32_FIND_DATAA data;
    if (include_directories) {
        std::string path;
        path = current + "/*";
        HANDLE handle = FindFirstFileA(path.c_str(), &data);
        if (handle != INVALID_HANDLE_VALUE) {
            do {
                if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
                    strcmp(data.cFileName, ".") && strcmp(data.cFileName, "..")) {
                    directories.push_back(true);
                    names.push_back(data.cFileName);
                }
            } while (FindNextFileA(handle, &data));
            FindClose(handle);
        }
        path = current + "/" + pattern;
        handle = FindFirstFileA(path.c_str(), &data);
        if (handle != INVALID_HANDLE_VALUE) {
            do {
                if (!(data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                    directories.push_back(false);
                    names.push_back(data.cFileName);
                }
            } while (FindNextFileA(handle, &data));
        }
        // The second search always closes its handle, even when no files match.
        FindClose(handle);
    } else {
        HANDLE handle = FindFirstFileA(pattern.c_str(), &data);
        // A failed flat search skips the label rebuild.
        if (handle == INVALID_HANDLE_VALUE) {
            return;
        }
        do {
            if (!(data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                names.push_back(data.cFileName);
            }
        } while (FindNextFileA(handle, &data));
        FindClose(handle);
    }
    BuildLabels();
}
