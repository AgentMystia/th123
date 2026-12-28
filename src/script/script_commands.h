#pragma once

#include "script/script.h"

#include <stdlib.h>
#include <string.h>

// The script format requires all numeric fields. A missing string field
// instead supplies the empty string. Tokenization consumes the source line.
inline void ReadScriptField(int& value, char* text) {
    value = atoi(text);
}

inline void ReadScriptField(unsigned char& value, char* text) {
    value = static_cast<unsigned char>(atoi(text));
}

inline void ReadScriptField(bool& value, char* text) {
    value = atoi(text) != 0;
}

inline void ReadScriptField(float& value, char* text) {
    value = static_cast<float>(atof(text));
}

inline void ReadScriptField(std::string& value, char* text) {
    if (text) {
        value = text;
    } else {
        value = "";
    }
}

class CCommand0 : public CCommandBase {
public:
    virtual void Read(char*) {}
};

template<class A>
class TCommand1 : public CCommandBase {
public:
    virtual void Read(char* arguments) {
        char delimiter[] = ",";
        char* context;
        ReadScriptField(arg1, strtok_s(arguments, delimiter, &context));
    }

    A arg1;
};

template<class A, class B>
class TCommand2 : public CCommandBase {
public:
    virtual void Read(char* arguments) {
        char delimiter[] = ",";
        char* context;
        ReadScriptField(arg1, strtok_s(arguments, delimiter, &context));
        ReadScriptField(arg2, strtok_s(NULL, delimiter, &context));
    }

    A arg1;
    B arg2;
};

template<class A, class B, class C>
class TCommand3 : public CCommandBase {
public:
    virtual void Read(char* arguments) {
        char delimiter[] = ",";
        char* context;
        ReadScriptField(arg1, strtok_s(arguments, delimiter, &context));
        ReadScriptField(arg2, strtok_s(NULL, delimiter, &context));
        ReadScriptField(arg3, strtok_s(NULL, delimiter, &context));
    }

    A arg1;
    B arg2;
    C arg3;
};

template<class A, class B, class C, class D>
class TCommand4 : public CCommandBase {
public:
    virtual void Read(char* arguments) {
        char delimiter[] = ",";
        char* context;
        ReadScriptField(arg1, strtok_s(arguments, delimiter, &context));
        ReadScriptField(arg2, strtok_s(NULL, delimiter, &context));
        ReadScriptField(arg3, strtok_s(NULL, delimiter, &context));
        ReadScriptField(arg4, strtok_s(NULL, delimiter, &context));
    }

    A arg1;
    B arg2;
    C arg3;
    D arg4;
};

template<class A, class B, class C, class D, class E>
class TCommand5 : public CCommandBase {
public:
    virtual void Read(char* arguments) {
        char delimiter[] = ",";
        char* context;
        ReadScriptField(arg1, strtok_s(arguments, delimiter, &context));
        ReadScriptField(arg2, strtok_s(NULL, delimiter, &context));
        ReadScriptField(arg3, strtok_s(NULL, delimiter, &context));
        ReadScriptField(arg4, strtok_s(NULL, delimiter, &context));
        ReadScriptField(arg5, strtok_s(NULL, delimiter, &context));
    }

    A arg1;
    B arg2;
    C arg3;
    D arg4;
    E arg5;
};

template<class A, class B, class C, class D, class E, class F>
class TCommand6 : public CCommandBase {
public:
    virtual void Read(char* arguments) {
        char delimiter[] = ",";
        char* context;
        ReadScriptField(arg1, strtok_s(arguments, delimiter, &context));
        ReadScriptField(arg2, strtok_s(NULL, delimiter, &context));
        ReadScriptField(arg3, strtok_s(NULL, delimiter, &context));
        ReadScriptField(arg4, strtok_s(NULL, delimiter, &context));
        ReadScriptField(arg5, strtok_s(NULL, delimiter, &context));
        ReadScriptField(arg6, strtok_s(NULL, delimiter, &context));
    }

    A arg1;
    B arg2;
    C arg3;
    D arg4;
    E arg5;
    F arg6;
};
