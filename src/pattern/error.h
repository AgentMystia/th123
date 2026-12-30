#pragma once

#include "layout.h"
#include <stdexcept>

namespace boost {

class regex_error : public std::runtime_error {
public:
    regex_error(const std::string& message, int code, unsigned position);
    virtual ~regex_error() throw();
    void Raise() const;

    int code;
    unsigned position;
};

TH123_SIZE(regex_error, 0x30);

}

namespace pattern {

const char* __fastcall DefaultMessage(int code);
void __fastcall RaiseRuntime(const std::runtime_error& error);
void __fastcall Validate(unsigned options, unsigned flags);
__declspec(noreturn) void ThrowInvalid(const std::invalid_argument& error);
__declspec(noreturn) void ThrowLogic(const std::logic_error& error);
__declspec(noreturn) void ThrowRuntime(const std::runtime_error& error);
__declspec(noreturn) void ThrowError(const boost::regex_error& error);

}
