#pragma once

#include "graphics/tile.h"
#include <deque>
#include <string>

class CFileList {
public:
    enum { kRowsPerPage = 16 };
    typedef std::deque<std::string> Names;

    CFileList();
    virtual ~CFileList();
    virtual void Refresh();
    virtual void BuildLabels();
    // Release label textures before destruction. Directory flags reset on Refresh.
    virtual void Clear();
    // Return the display length in bytes, excluding control tags.
    virtual size_t AppendLabel(std::string& text, Names::iterator item);

    // The configured suffix must fit. Finish an SJIS pair crossing the byte limit.
    void TrimName(std::string& name) const;
    unsigned Count() const;
    const std::string& CurrentDirectory() const;
    bool Contains(const std::string& name) const;
    int FindName(const std::string& name) const;
    // True if already at the root. Otherwise remove the last path component.
    bool BackToParent();
    std::string* Name(unsigned index);
    bool IsDirectory(unsigned index) const;
    // Requires a directory-aware list populated by Refresh.
    void EnterDirectory(unsigned index);
    void DrawName(float x, float y, unsigned index);

    Names names;
    std::deque<bool> directories;
    std::deque<TextureHandle> textures;
    std::deque<CTile> pages;
    std::string pattern;
    std::string root;
    std::string current;
    unsigned max_bytes;
    unsigned suffix_bytes;
    bool include_directories;
};

class CProfileList : public CFileList {
public:
    CProfileList();
    virtual void Refresh();
};

class CReplayList : public CFileList {
public:
    CReplayList();
    virtual size_t AppendLabel(std::string& text, Names::iterator item);
};

TH123_SIZE(CFileList, 0xb4);
TH123_OFFSET(CFileList, names, 0x04);
TH123_OFFSET(CFileList, directories, 0x18);
TH123_OFFSET(CFileList, textures, 0x2c);
TH123_OFFSET(CFileList, pages, 0x40);
TH123_OFFSET(CFileList, pattern, 0x54);
TH123_OFFSET(CFileList, root, 0x70);
TH123_OFFSET(CFileList, current, 0x8c);
TH123_OFFSET(CFileList, max_bytes, 0xa8);
TH123_OFFSET(CFileList, suffix_bytes, 0xac);
TH123_OFFSET(CFileList, include_directories, 0xb0);

extern CProfileList g_ProfileList;
