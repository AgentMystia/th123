#include "script/script.h"
#include "io/text_resource.h"

// VC8 shares the checked tree increment between Clear and range erasure.
template __declspec(noinline) void CScript::Factories::const_iterator::_Inc();
// A single-node erase relinks the rightmost node through this VC8 helper.
template __declspec(noinline) CScript::Factories::_Nodeptr
    CScript::Factories::_Mybase::_Max(CScript::Factories::_Nodeptr);

CScript::CScript() {
    fallback = NULL;
}

CScript::~CScript() {
    Clear();
}

void CScript::Clear() {
    ClearCommands();
    Factories::iterator it;
    for (it = factories.begin(); it != factories.end(); ++it) {
        delete it->second;
    }
    factories.clear();
    if (fallback) {
        delete fallback;
        fallback = NULL;
    }
}

void CScript::ClearCommands() {
    while (!commands.empty()) {
        delete commands.back();
        commands.pop_back();
    }
}

void __stdcall CScript::ParseLine(char* line) {
    CCommandBase* command = NULL;
    char* colon = strchr(line, ':');
    if (colon) {
        // A space before the colon terminates the command name early.
        char* space = strchr(line, ' ');
        size_t length;
        if (space && space < colon) {
            length = space - line;
        } else {
            length = colon - line;
        }
        char* name = new char[length + 1];
        strncpy_s(name, length + 1, line, length);
        Factories::iterator it = factories.find(name);
        delete[] name;
        if (it != factories.end()) {
            command = it->second->Create();
            command->Read(colon + 1);
        }
    }
    // Unrecognized commands keep their full line, including the prefix.
    if (!command) {
        if (!fallback) {
            return;
        }
        command = fallback->Create();
        command->Read(line);
    }
    commands.push_back(command);
}

bool CScript::Load(const char* path, int) {
    // The resource alignment also determines the VC8 private ABI for find and push_back.
    __declspec(align(8)) TextResource file;
    if (!file.Load(path)) {
        return false;
    }
    ClearCommands();
    char delimiter[] = "\r\n";
    char* context;
    char* line = strtok_s(file.text, delimiter, &context);
    while (line) {
        if (line[0] != '#') {
            ParseLine(line);
        }
        line = strtok_s(NULL, delimiter, &context);
    }
    cursor = commands.begin();
    return true;
}

// VC8 keeps the checked deque dereference out of line here.
static __declspec(noinline) CCommandBase*& CurrentCommand(CScript::Commands::iterator& cursor) {
    return *cursor;
}

CCommandBase* CScript::Next() {
    if (cursor == commands.end()) {
        return NULL;
    }
    CCommandBase* command = CurrentCommand(cursor);
    ++cursor;
    return command;
}
