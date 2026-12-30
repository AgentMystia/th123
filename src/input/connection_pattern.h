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
    ~Shared();

private:
    Shared(const Shared&);
    Shared& operator=(const Shared&);
};

class Expression {
public:
    Expression(const char* text, unsigned flags = 0);
    ~Expression();

private:
    Shared storage;
    void Compile(const char* first, const char* last, unsigned flags);
};

struct Capture {
    std::string::const_iterator first;
    std::string::const_iterator last;
    bool matched;

    Capture() : matched(false) {}
    std::string Text() const;
};

class Matches {
public:
    typedef std::allocator<Capture> Allocator;
    explicit Matches(const Allocator& allocator = Allocator());
    ~Matches();
    std::string Text(int index = 0) const;

private:
    friend bool SearchRange(std::string::const_iterator first, std::string::const_iterator last,
                            Matches& result, const Expression& expression, unsigned flags,
                            std::string::const_iterator base);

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
