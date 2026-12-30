#pragma once

#include <deque>
#include <map>
#include <string>
#include "layout.h"

class CCommandBase {
public:
    virtual ~CCommandBase() {}
    virtual void Read(char* arguments) = 0;

    int id;
};

class CScript {
public:
    struct ICommandFactory {
        virtual ~ICommandFactory() {}
        virtual CCommandBase* Create() = 0;
    };

    template<class Command>
    class CCommandFactory : public ICommandFactory {
    public:
        explicit CCommandFactory(int command_id) : id(command_id) {}

        virtual CCommandBase* Create() {
            Command* command = new Command;
            command->id = id;
            return command;
        }

        int id;
    };

    typedef std::map<std::string, ICommandFactory*> Factories;
    typedef std::deque<CCommandBase*> Commands;

    CScript();
    ~CScript();

    // Named commands are registered once. The empty name replaces the
    // default handler for lines with no recognized command prefix.
    template<class Command>
    void Register(int id, std::string name) {
        if (name == "") {
            delete fallback;
            fallback = new CCommandFactory<Command>(id);
        } else {
            factories.insert(std::pair<std::string, ICommandFactory*>(
                name, new CCommandFactory<Command>(id)));
        }
    }

    // Load replaces commands on success and preserves the command registry.
    // Next returns a borrowed pointer valid until the next successful load or Clear.
    bool Load(const char* path, int = 0);
    CCommandBase* Next();
    void Clear();

    Factories factories;
    ICommandFactory* fallback;
    int unknown_10;
    Commands commands;
    Commands::iterator cursor;

private:
    static CCommandBase*& CurrentCommand(Commands::iterator& cursor);
    void __stdcall ParseLine(char* line);
    void ClearCommands();
    CScript(const CScript&);
    CScript& operator=(const CScript&);
};

TH123_SIZE(CCommandBase, 0x08);
TH123_SIZE(CScript, 0x34);
TH123_OFFSET(CScript, fallback, 0x0c);
TH123_OFFSET(CScript, commands, 0x14);
TH123_OFFSET(CScript, cursor, 0x28);
