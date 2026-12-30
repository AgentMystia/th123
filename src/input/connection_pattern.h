#pragma once

#include "layout.h"

#include <string>
#include <vector>

namespace pattern {

// The connection dialog only needs the match interface and captured ranges.
// The pattern compiler and the range matcher are separate library calls.
struct ControlBlock {
    virtual ~ControlBlock() {}
    virtual void Dispose() = 0;
    virtual void Destroy() = 0;

    long references;
    long weak_references;

    void Release();
};

struct Shared {
    void* object;
    ControlBlock* control;
    Shared() : object(NULL), control(NULL) {}
    Shared(const Shared&);
    Shared& operator=(const Shared&);
    ~Shared();
};

struct Program;

class Expression {
public:
    Expression(const char* text, unsigned flags = 0);
    ~Expression();
    // Copies the two pointers and increments the existing control block.
    Shared Storage() const;
    const Program* Data() const { return static_cast<const Program*>(storage.object); }

private:
    Shared storage;
    void Compile(const char* first, const char* last, unsigned flags);
};

struct Capture {
    std::string::const_iterator first;
    std::string::const_iterator last;
    bool matched;

    Capture() : matched(false) {}
    explicit Capture(std::string::const_iterator end)
        : first(end), last(end), matched(false) {}
    // Copy the range and flag individually. The last three bytes are padding.
    Capture(const Capture& other)
        : first(other.first), last(other.last), matched(other.matched) {}
    Capture& operator=(const Capture& other) {
        first = other.first;
        last = other.last;
        matched = other.matched;
        return *this;
    }
    std::string Text() const;
};

class Matches {
public:
    typedef std::allocator<Capture> Allocator;
    explicit Matches(const Allocator& allocator = Allocator());
    ~Matches();
    unsigned Size() const;
    int LastClosed() const { return last_closed; }
    const Capture& operator[](int index) const { return At(index); }
    std::string Text(int index = 0) const;
    int Length(int index = 0) const;
    void __fastcall Reset(unsigned count, std::string::const_iterator first,
                          std::string::const_iterator last);
    void SetNames(Shared names);
    void Start(std::string::const_iterator position);
    void Finish(std::string::const_iterator position);
    void __fastcall Start(unsigned index, std::string::const_iterator position, bool restore);
    void __fastcall End(unsigned index, std::string::const_iterator position,
                        bool matched, bool restore);

private:
    friend struct Matcher;
    friend struct SavedReturn;
    Matches(const Matches& other) : captures(other.captures), begin(other.begin) {}
    void SetBase(std::string::const_iterator start) { begin = start; }
    typedef std::vector<Capture>::iterator Iterator;
    Iterator Begin();
    void __fastcall KeepBest(Matches& other);
    __forceinline void Start(unsigned index, std::string::const_iterator position) {
        if (!index) {
            Start(position);
        } else {
            captures[index + 2].first = position;
        }
    }
    void Restore(const Matches& other) {
        captures = other.captures;
        begin = other.begin;
    }

    const Capture& At(int index) const {
        index += 2;
        return index < int(captures.size()) && index >= 0 ? captures[index] : unmatched;
    }

    // The suffix and prefix precede the full match and its numbered groups.
    std::vector<Capture> captures;
    std::string::const_iterator begin;
    Capture unmatched;
    Shared names;
    int last_closed;
};

bool SearchRange(std::string::const_iterator first, std::string::const_iterator last,
                 Matches& result, const Expression& expression, unsigned flags,
                 std::string::const_iterator base);

bool Search(const std::string& text, Matches& result, const Expression& expression, unsigned flags = 0);

TH123_SIZE(Expression, 8);
TH123_SIZE(Capture, 20);
TH123_SIZE(Matches, 56);

}
