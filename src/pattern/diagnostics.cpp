#include "pattern/compiler.h"
#include "pattern/error.h"

using namespace pattern;

std::string CharacterTables::Message(int code) const {
    if (!messages.empty()) {
        long key = code;
        Messages::const_iterator found = messages.find(key);
        return found == messages.end() ? std::string(DefaultMessage(code)) : found->second;
    }
    return DefaultMessage(code);
}

std::string Traits::Message(int code) const {
    return tables->Message(code);
}

namespace pattern {

void Compiler::Fail(int code, unsigned position) {
    if (!program->status) {
        program->status = code;
    }
    current = last;
    std::string message = GetTraits().Message(code);
    if (!(program->flags & 0x40000)) {
        boost::regex_error error(message, code, position);
        error.Raise();
    }
}

}
