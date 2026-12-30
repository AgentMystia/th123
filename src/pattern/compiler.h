#pragma once

#include "pattern/program.h"
#include "pattern/error.h"

#include <map>
#include <string>

namespace pattern {

std::string __fastcall MakeSortKey(unsigned long locale, const char* first, const char* last);

struct ByteTables {
    unsigned long locale;
    unsigned char syntax[256];
    char lower[256];
    unsigned short classes[256];

    ByteTables() {}
    explicit ByteTables(unsigned long locale) : locale(locale) { Initialize(); }
    void Initialize();
};

}

namespace boost {
namespace re_detail {

template <>
class w32_regex_traits_implementation<char> : public pattern::ByteTables {
public:
    w32_regex_traits_implementation() {}
    explicit w32_regex_traits_implementation(unsigned long locale);

    typedef std::map<long, std::string> Messages;
    Messages messages;
    std::map<std::string, unsigned> aliases;
    std::map<std::string, std::string> collating_names;
    enum SortFormat { kSimple, kFixed, kDelimited, kUnknown } sort_format;
    char sort_marker;

    std::string Transform(const char* first, const char* last) const;
    std::string Primary(const char* first, const char* last) const;

    unsigned LookupClassExact(const char* first, const char* last) const;
    unsigned LookupClass(const char* first, const char* last) const;
    std::string Message(int code) const;
    std::string LookupCollatingName(const char* first, const char* last) const;
};

}
}

namespace pattern {

struct SharedTables {
    const CharacterTables* tables;
    SharedCount count;

    SharedTables() : tables(NULL) {}
    explicit SharedTables(CharacterTables* t);
};

SharedTables LocaleTables(unsigned long locale);

}

namespace boost {

template <>
struct regex_traits_wrapper<pattern::NativeTraits> : pattern::SharedTables {
    regex_traits_wrapper() {}
    explicit regex_traits_wrapper(unsigned long locale) : SharedTables(pattern::LocaleTables(locale)) {}

    unsigned char EscapeSyntax(char ch) const {
        const pattern::CharacterTables* alphabet = tables;
        return alphabet->syntax[static_cast<unsigned char>(ch)];
    }
    char Translate(char ch, bool ignore_case) const {
        return ignore_case ? tables->lower[static_cast<unsigned char>(ch)] : ch;
    }
    std::string Message(int code) const;
    std::string LookupCollatingName(const char* first, const char* last) const;

    bool IsClass(char ch, unsigned mask) const {
        if ((mask & 0x3ff) && (tables->classes[static_cast<unsigned char>(ch)] & mask & 0x3ff)) {
            return true;
        }
        if ((mask & 0x400) && ch == '_') {
            return true;
        }
        if ((mask & 0x2000) && (ch == '\n' || ch == '\r' || ch == '\f' || ch == '\v')) {
            return true;
        }
        if ((mask & 0x1000) && IsClass(ch, 8) && !IsClass(ch, 0x2000)) {
            return true;
        }
        return false;
    }

    std::string Transform(const char* first, const char* last) const;
    std::string TransformPrimary(const char* first, const char* last) const;
    int Value(char ch, int radix) const;
    int Read(const char*& first, const char* last, int radix) const;
};

}

namespace pattern {

int ReadInteger(const char*& first, const char* last, int radix, const Traits& traits);

enum StateType {
    kStart = 0,
    kClose = 1,
    kLiteral = 2,
    kLineStart = 3,
    kLineEnd = 4,
    kDot = 5,
    kAccept = 6,
    kBoundary = 7,
    kInsideWord = 8,
    kWordStart = 9,
    kWordEnd = 10,
    kBufferStart = 11,
    kBufferEnd = 12,
    kBackReference = 13,
    kLongSet = 14,
    kSet = 15,
    kJump = 16,
    kAlternate = 17,
    kLoop = 18,
    kGrapheme = 19,
    kSoftEnd = 20,
    kRestart = 21,
    kRepeatDot = 22,
    kRepeatLiteral = 23,
    kRepeatSet = 24,
    kRepeatLongSet = 25,
    kBackstep = 26,
    kCondition = 27,
    kCase = 28,
    kRecurse = 29
};

enum Syntax {
    kOpenGroup = 1,
    kCloseGroup = 2,
    kDollar = 3,
    kCaret = 4,
    kPeriod = 5,
    kStar = 6,
    kPlus = 7,
    kQuestion = 8,
    kOpenSet = 9,
    kCloseSet = 10,
    kPipe = 11,
    kEscape = 12,
    kComment = 13,
    kMinus = 14,
    kOpenBrace = 15,
    kCloseBrace = 16,
    kDigit = 17,
    kBackspace = 18,
    kNotBoundary = 19,
    kOpenAngle = 20,
    kCloseAngle = 21,
    kClass = 22,
    kNotClass = 23,
    kBufferBegin = 24,
    kQuote = 25,
    kNewline = 26,
    kComma = 27,
    kBell = 28,
    kFormFeed = 29,
    kLineFeed = 30,
    kCarriageReturn = 31,
    kTab = 32,
    kVerticalTab = 33,
    kHex = 34,
    kControl = 35,
    kColon = 36,
    kEquals = 37,
    kEscapeChar = 38,
    kEndQuote = 47,
    kBeginQuote = 48,
    kCluster = 49,
    kByte = 50,
    kSoftBufferEnd = 51,
    kSearchStart = 52,
    kBang = 53,
    kProperty = 54,
    kNotProperty = 55,
    kNamedChar = 56,
    kGroupReference = 57,
    kResetStart = 58,
    kLineBreak = 59
};

struct State {
    StateType type;
    union {
        unsigned next;
        State* successor;
    };
};

struct Literal : State {
    unsigned length;
    char* Text() { return reinterpret_cast<char*>(this + 1); }
};

struct Dot : State {
    unsigned char mask;
};

struct BackReference : State {
    int index;
    bool ignore_case;
};

struct SmallSet : State {
    unsigned char members[256];
};

struct LongSet : State {
    unsigned singles;
    unsigned ranges;
    unsigned equivalents;
    unsigned classes;
    unsigned exclusions;
    bool negated;
    bool single_character;
};

template <class Iterator>
Iterator __fastcall TestLongSet(Iterator first, Iterator last, const LongSet* set,
                                 const Program* expression, bool ignore_case);

struct BackstepState : State {
    int count;
};

struct Recursion : State {
    union {
        int index;
        State* start;
    };
};

struct Jump : State {
    union {
        unsigned target;
        State* destination;
    };
};

struct Alternate : Jump {
    unsigned char map[256];
    unsigned nullable;
};

struct Loop : Alternate {
    unsigned minimum;
    unsigned maximum;
    unsigned id;
    bool leading;
    bool greedy;
};

struct Case : State {
    bool ignore_case;
};

struct CompilerState {
    explicit CompilerState(Program& output);

    Program* program;
    const Traits* traits;
    State* previous;
    bool ignore_case;
    unsigned loop_count;
    bool has_back_reference;
    unsigned closed_groups;
    unsigned unknown_1c;
    unsigned __int64 visited;
    bool has_recursion;
    unsigned word_mask;
    unsigned space_mask;
    unsigned lower_mask;
    unsigned upper_mask;
    unsigned alpha_mask;
};

struct Compiler : CompilerState {
    explicit Compiler(Program& output)
        : CompilerState(output), captures(0), capture_base(-1), max_captures(0),
          group_offset(0), branch(0), restore_case(false) {}

    bool (Compiler::*read_one)();
    const char* first;
    const char* last;
    const char* current;
    unsigned captures;
    int capture_base;
    unsigned max_captures;
    unsigned group_offset;
    unsigned branch;
    bool restore_case;
    std::vector<long> jumps;

    const Traits& GetTraits() const { return *program->characters.object; }
    void Fail(int code, unsigned position);
    State* Append(StateType type, unsigned size);
    State* Insert(unsigned offset, StateType type, unsigned size);
    void AppendLiteral(char ch);
    bool AddAlternate();
    bool CloseAlternates(long offset);
    bool ParseLiteral();
    bool ParseDot();
    bool ParseGroup();
    unsigned ParseOptions();
    bool ParseExtension();
    char EscapeChar();
    bool ParseQuoted();
    bool ParseBackReference();
    bool ParseEscape();
    bool ParseBasicEscape();
    bool ParseEmacsClass(bool negate);
    bool ParseSet();
    bool ParseSetGroup(CharacterSet& set);
    void ParseRange(CharacterSet& set);
    CharacterPair ReadSetCharacter(const CharacterSet& set);
    State* AppendSet(const CharacterSet& set);
    State* AppendSmallSet(const CharacterSet& set, SmallSet*);
    State* AppendLongSet(const CharacterSet& set, LongSet*);
    bool ParseInterval(bool escaped);
    bool Repeat(unsigned minimum, unsigned maximum);
    bool ParsePerl();
    bool ParseBasic();
    void Parse(const char* start, const char* end, unsigned flags);
    void ResolveOffsets(State* state);
    void ResolveRecursion(State* first);
    StateType ClassifyRepeat(const State* state) const;
    int FixedWidth(State* state);
    void Optimize(State* state);
    void FillMap(unsigned char* map, unsigned char mask) const;
    bool Seen(const State* state) const;
    void Visit(const State* state);
    void BuildStartMap(State* state, unsigned char* map, unsigned* nullable, unsigned char mask);
    unsigned Restart(const State* state) const;
    void MarkLeading(State* state);
    void Finalize(const char* start, const char* end);

    unsigned Flags() const { return program->flags; }

    void SetFlags(unsigned flags) {
        program->flags = flags;
        const bool original_case = (flags & 0x100000) != 0;
        if (ignore_case != original_case) {
            ignore_case = original_case;
        }
    }

    bool ParseSequence() {
        bool ok = true;
        while (current != last && (ok = (this->*read_one)())) {}
        return ok;
    }

    unsigned SyntaxOf(char ch) const {
        return traits->tables->syntax[static_cast<unsigned char>(ch)];
    }
    __forceinline void SkipSpaces() {
        while (current != last && traits->IsClass(*current, space_mask)) {
            ++current;
        }
    }

    __forceinline void InvalidProgram(int code) {
        if (!program->status) {
            program->status = code;
        }
        program->source = NULL;
        program->length = 0;
        if (!(program->flags & 0x40000)) {
            std::string message = GetTraits().Message(code);
            boost::regex_error error(message, code, 0);
            error.Raise();
        }
    }

    void Link() {
        program->states.Align();
        if (previous) {
            previous->next = program->states.data + program->states.Size()
                           - reinterpret_cast<char*>(previous);
        }
    }
};

TH123_SIZE(SharedTables, 8);
TH123_SIZE(Traits, 8);
TH123_OFFSET(CharacterTables, lower, 0x104);
TH123_OFFSET(CharacterTables, messages, 0x404);
TH123_OFFSET(CharacterTables, aliases, 0x410);
TH123_SIZE(State, 8);
TH123_SIZE(Literal, 12);
TH123_SIZE(BackReference, 16);
TH123_SIZE(Alternate, 0x110);
TH123_SIZE(Loop, 0x120);
TH123_SIZE(LongSet, 0x20);
TH123_SIZE(Case, 12);
TH123_OFFSET(CompilerState, visited, 0x20);
TH123_SIZE(CompilerState, 0x40);
TH123_OFFSET(CompilerState, has_back_reference, 0x14);
TH123_OFFSET(Compiler, read_one, 0x40);
TH123_OFFSET(Compiler, first, 0x44);
TH123_OFFSET(Compiler, jumps, 0x68);

}
