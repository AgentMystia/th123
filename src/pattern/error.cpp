// VC8 folds identical functions within a code subsection. Keep the pattern
// exceptions together so regex_error can share its destructors with
// runtime_error while logic_error::what stays in the main code section.
#pragma code_seg(push, ".text$p")

#include "pattern/error.h"
#include "pattern/exception.h"

namespace boost {

regex_error::regex_error(const std::string& message, int code, unsigned position)
    : std::runtime_error(message), code(code), position(position) {}

regex_error::~regex_error() throw() {}

void regex_error::Raise() const {
    pattern::ThrowError(*this);
}

}

namespace pattern {

extern const char* const messages[] = {
    "Success",
    "No match",
    "Invalid regular expression",
    "Invalid collation character",
    "Invalid character class name",
    "Invalid or trailing backslash",
    "Invalid back reference",
    "Unmatched [ or [^",
    "Unmatched ( or \\(",
    "Unmatched { or \\{",
    "Invalid content of repeat range",
    "Invalid range end",
    "Memory exhausted",
    "Invalid preceding regular expression",
    "Premature end of regular expression",
    "Regular expression too big",
    "Unmatched ) or \\)",
    "Empty expression",
    "Complexity requirements exceeded",
    "Out of stack space",
    "Unknown error"
};

const char* __fastcall DefaultMessage(int code) {
    const char* message = "Unknown error";
    if (code <= 20) {
        message = messages[code];
    }
    return message;
}

void __fastcall RaiseRuntime(const std::runtime_error& error) {
    ThrowRuntime(error);
}

void ThrowError(const boost::regex_error& error) {
    using namespace boost::exception_detail;
    throw WithClone(WithInfo(error));
}

}

#pragma code_seg(pop)
