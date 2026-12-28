#include "input/profile_menu.h"
#include <mbstring.h>

// Treat separators as Shift-JIS characters. A trail byte may itself be a backslash.
bool CProfileMenu::CreateProfile() {
    std::string notice;
    if (_mbschr(reinterpret_cast<const unsigned char*>(new_name.c_str()), '/') ||
        _mbschr(reinterpret_cast<const unsigned char*>(new_name.c_str()), '\\')) {
        notice = new_name + " の作成に失敗しました";
        ShowMessage(notice.c_str());
        return false;
    }

    PlayerProfile fresh;
    fresh.ResetDefaults();
    if (fresh.Save(new_file.c_str())) {
        notice = new_name + " を作成しました";
        ShowMessage(notice.c_str());
        OpenProfileList();
        return true;
    }
    notice = new_name + " の作成に失敗しました";
    ShowMessage(notice.c_str());
    return false;
}

bool CProfileMenu::CopyProfile() {
    std::string source;
    std::string destination;
    std::string stem;
    source = "profile/" + file_name;
    stem = "profile/" + display_name + "_";
    destination = stem + ".pf";
    while (!CopyFileA(source.c_str(), destination.c_str(), TRUE)) {
        // The game retries every error, extending the suffix until the path limit.
        if (destination.size() >= MAX_PATH) {
            message = "コピーに失敗しました";
            ShowMessage(message.c_str());
            return false;
        }
        stem += "_";
        destination = stem + ".pf";
    }
    message = "コピーしました";
    ShowMessage(message.c_str());
    OpenProfileList();
    return true;
}

bool CProfileMenu::DeleteProfile() {
    std::string path;
    path = "profile/" + file_name;
    if (DeleteFileA(path.c_str())) {
        message = "削除しました";
        ShowMessage(message.c_str());
        OpenProfileList();
        return true;
    }
    message = "削除に失敗しました";
    ShowMessage(message.c_str());
    return false;
}

bool CProfileMenu::RenameProfile() {
    if (!_mbschr(reinterpret_cast<const unsigned char*>(new_name.c_str()), '/') &&
        !_mbschr(reinterpret_cast<const unsigned char*>(new_name.c_str()), '\\')) {
        std::string destination = "profile/" + new_file;
        std::string source = "profile/" + file_name;
        // The original deletes the bare source name in the working directory.
        DeleteFileA(file_name.c_str());
        if (MoveFileA(source.c_str(), destination.c_str())) {
            message = "名前を変更しました";
            ShowMessage(message.c_str());
            OpenProfileList();
            return true;
        }
        message = "名前の変更に失敗しました";
        ShowMessage(message.c_str());
        return false;
    }
    message = "名前の変更に失敗しました";
    ShowMessage(message.c_str());
    return false;
}
