#include "pattern/compiler.h"
#include "pattern/error.h"
#include "pattern/exception.h"
#include "pattern/stack_pool.h"

#include <assert.h>
#include <string.h>

using namespace pattern;

struct Fixture : Compiler {
    Program output;
    CharacterTables tables;
    Traits alphabet;

    explicit Fixture(const char* text = "") : output(SharedTraits()) {
        program = &output;
        program->flags = 0;
        program->status = 0;
        program->characters.object = &alphabet;
        traits = &alphabet;
        alphabet.tables = &tables;
        tables.lower['A'] = 'a';
        tables.lower[0xff] = 'z';
        previous = NULL;
        ignore_case = has_back_reference = restore_case = false;
        current = first = text;
        last = first + strlen(text);
        captures = max_captures = branch = 0;
        capture_base = -1;
    }
};

static void CheckDigits() {
    Traits traits;
    const char text[] = "17aF!9";
    const char* cursor = text;
    assert(traits.Read(cursor, text + 6, 8) == 15 && cursor == text + 2);
    assert(traits.Read(cursor, text + 6, 16) == 175 && cursor == text + 4);
    assert(traits.Read(cursor, text + 6, 10) == -1 && cursor == text + 4);
    cursor = text + 5;
    assert(traits.Read(cursor, text + 6, 8) == -1 && cursor == text + 5);
    assert(traits.Read(cursor, text + 6, 10) == 9 && cursor == text + 6);
    assert(traits.Read(cursor, text + 6, 10) == -1 && cursor == text + 6);
}

static void CheckLiterals() {
    Fixture compiler;
    StateBuffer& states = compiler.output.states;
    compiler.AppendLiteral('A');
    assert(states.Size() == sizeof(Literal) + 1 && states.end - states.data == 1024);
    compiler.AppendLiteral('B');
    Literal* pair = static_cast<Literal*>(compiler.previous);
    assert(pair->length == 2 && memcmp(pair->Text(), "AB", 2) == 0);
    assert(!compiler.has_back_reference);
    State* reference = compiler.Append(kBackReference, sizeof(BackReference));
    assert(compiler.has_back_reference && reference->next == 0 && pair->next == 16);

    compiler.ignore_case = true;
    compiler.AppendLiteral('A');
    assert(reference->next == sizeof(BackReference));
    for (unsigned i = 0; i < 1500; ++i) {
        compiler.AppendLiteral(static_cast<char>(0xff));
    }
    assert(states.end - states.data == 2048);
    Literal* run = static_cast<Literal*>(compiler.previous);
    assert(reinterpret_cast<char*>(run) == states.data + 32);
    assert(run->length == 1501 && run->Text()[0] == 'a');
    assert(run->Text()[1] == 'z' && run->Text()[1500] == 'z');
}

static void CheckAlternatives() {
    Fixture compiler("ab|c");
    compiler.AppendLiteral('a');
    compiler.AppendLiteral('b');
    compiler.current += 2;
    compiler.captures = 3;
    compiler.capture_base = 1;
    compiler.restore_case = compiler.ignore_case = true;
    assert(compiler.AddAlternate());
    assert(*compiler.current == 'c');
    assert(compiler.captures == 1 && compiler.max_captures == 3);
    char* data = compiler.output.states.data;
    Alternate* split = reinterpret_cast<Alternate*>(data);
    assert(split->type == kAlternate && split->next == sizeof(Alternate));
    Literal* left = reinterpret_cast<Literal*>(data + split->next);
    assert(left->type == kLiteral && left->next == 16);
    assert(memcmp(left->Text(), "ab", 2) == 0);
    assert(compiler.jumps.size() == 1 && compiler.jumps[0] == sizeof(Alternate) + 16);
    Jump* jump = reinterpret_cast<Jump*>(data + compiler.jumps[0]);
    assert(jump->type == kJump && jump->next == sizeof(Jump));
    assert(split->target == compiler.branch);
    assert(split->target == sizeof(Alternate) + 16 + sizeof(Jump));
    Case* change = reinterpret_cast<Case*>(data + compiler.branch);
    assert(compiler.previous == change && change->type == kCase && change->ignore_case);

    Fixture large("|");
    for (unsigned i = 0; i < 900; ++i) {
        large.AppendLiteral('a');
    }
    assert(large.AddAlternate());
    assert(large.output.states.end - large.output.states.data == 2048);
    assert(large.jumps.size() == 1 && large.jumps[0] == sizeof(Alternate) + 912);
    assert(reinterpret_cast<char*>(large.previous) == large.output.states.data + large.jumps[0]);
    assert(large.previous->type == kJump);
}

static void CheckMessages() {
    Fixture compiler;
    assert(compiler.alphabet.Message(0) == "Success");
    assert(compiler.alphabet.Message(20) == "Unknown error");
    assert(compiler.alphabet.Message(21) == "Unknown error");
    compiler.tables.messages[17] = "Missing alternative";
    assert(compiler.alphabet.Message(17) == "Missing alternative");
    assert(compiler.alphabet.Message(6) == "Invalid back reference");

    compiler.output.flags = 0x40000;
    compiler.Fail(6, 0);
    assert(compiler.output.status == 6);
    compiler.Fail(17, 1);
    assert(compiler.output.status == 6);
}

static void CheckEmptyBranch() {
    Fixture rejected("|");
    rejected.output.flags = 0x40001;
    assert(!rejected.AddAlternate() && rejected.output.status == 17);
    assert(rejected.current == rejected.last);
    assert(!rejected.previous && rejected.jumps.empty());

    Fixture compiler("(|");
    ++compiler.current;
    compiler.Append(kStart, sizeof(State));
    compiler.output.flags = 0x1000000;
    compiler.tables.messages[17] = "An empty alternative";
    try {
        compiler.AddAlternate();
        assert(false);
    } catch (const boost::regex_error& error) {
        assert(error.code == 17 && error.position == 1);
        assert(strcmp(error.what(), "An empty alternative") == 0);
    }
    assert(compiler.current == compiler.last && compiler.jumps.empty());
    assert(compiler.output.status == 17);

    Fixture accepted("(|");
    ++accepted.current;
    accepted.Append(kStart, sizeof(State));
    accepted.captures = 2;
    accepted.max_captures = 3;
    assert(accepted.AddAlternate() && accepted.current == accepted.last);
    assert(accepted.captures == 2 && accepted.max_captures == 3);
}

struct Context : boost::exception_detail::error_info_container {
    int references;
    Context() : references(1) {}
    virtual void Unknown00() { assert(false); }
    virtual void Unknown04() { assert(false); }
    virtual void Unknown08() { assert(false); }
    virtual void AddRef() { ++references; }
    virtual void Release() { --references; }
};

static void CheckContext() {
    using boost::exception_detail::clone_base;
    Context data;
    clone_base* copy = NULL;
    try {
        ThrowRuntime(std::runtime_error("Runtime error"));
    } catch (boost::exception& context) {
        context.info.value = &data;
        context.function = "Compile";
        context.file = "pattern.cpp";
        context.line = 9;
        copy = dynamic_cast<const clone_base&>(context).Clone();
        assert(data.references == 2);
    }
    assert(copy && data.references == 1);
    try {
        copy->Rethrow();
        assert(false);
    } catch (const boost::exception& context) {
        assert(context.info.value == &data && data.references == 2);
        assert(!strcmp(context.function, "Compile") && !strcmp(context.file, "pattern.cpp"));
        assert(context.line == 9);
    }
    assert(data.references == 1);
    delete copy;
    assert(data.references == 0);
}

static void CheckCloning() {
    using boost::exception_detail::clone_base;
    clone_base* copy = NULL;
    try {
        ThrowError(boost::regex_error("Invalid expression", 2, 15));
    } catch (const clone_base& error) {
        copy = error.Clone();
    }
    assert(copy);
    const boost::exception* context = dynamic_cast<const boost::exception*>(copy);
    assert(context && !context->info.value && context->line == -1);
    assert(!context->function && !context->file);
    try {
        copy->Rethrow();
        assert(false);
    } catch (const boost::regex_error& error) {
        assert(error.code == 2 && error.position == 15);
        assert(!strcmp(error.what(), "Invalid expression"));
    }
    delete copy;
}

static void CheckStandardErrors() {
    try {
        ThrowInvalid(std::invalid_argument("Invalid argument"));
    } catch (const std::invalid_argument& error) {
        assert(!strcmp(error.what(), "Invalid argument"));
        assert(dynamic_cast<const boost::exception*>(&error));
    }
    try {
        ThrowLogic(std::logic_error("Logic error"));
    } catch (const std::logic_error& error) {
        assert(!strcmp(error.what(), "Logic error"));
        assert(dynamic_cast<const boost::exception*>(&error));
    }
    try {
        ThrowRuntime(std::runtime_error("Runtime error"));
    } catch (const std::runtime_error& error) {
        assert(!strcmp(error.what(), "Runtime error"));
        assert(dynamic_cast<const boost::exception*>(&error));
    }
}

static void CheckPool() {
    volatile long lock = 0;
    {
        StackLock guard(lock, false);
        assert(lock == 0);
        guard.Acquire();
        assert(lock == 1);
        guard.Acquire();
        assert(lock == 1);
    }
    assert(lock == 0);

    assert(!stack_pool.head && !stack_pool.count && !stack_pool.lock);
    StackBlock* blocks[17];
    for (unsigned i = 0; i < 17; ++i) {
        blocks[i] = TakeBlock();
        assert(blocks[i] && !stack_pool.lock);
    }
    for (unsigned i = 0; i < 17; ++i) {
        ReturnBlock(blocks[i]);
        assert(!stack_pool.lock);
    }
    assert(stack_pool.count == 16 && stack_pool.head == blocks[15]);
    for (unsigned i = 16; i; --i) {
        StackBlock* block = TakeBlock();
        assert(block == blocks[i - 1] && stack_pool.count == i - 1);
    }
    assert(!stack_pool.head);
    for (unsigned i = 0; i < 16; ++i) {
        ReturnBlock(blocks[i]);
    }
}

static void CheckValidation() {
    Validate(0xa0000, 0);
    Validate(0, 0x20000);
    Validate(0, 0x80000);
    try {
        Validate(0, 0xa0000);
        assert(false);
    } catch (const std::logic_error& error) {
        assert(strstr(error.what(), "POSIX matching rules"));
    }
}

static void CheckGroupNames() {
    SharedTraits traits;
    Program output(traits);
    const char host[] = "host";
    const char port[] = "port";
    const char high[] = "\xff";
    assert(GroupHash(host, host + 4) == 0x4856a598);
    assert(GroupHash(high, high + 1) == 0x9e3779b8u);
    assert(!GroupHash(port, port));
    assert(output.Resolve(host, host + 4) == -1);
    NamedGroup entries[] = {
        { 1, 10000 }, { 2, 506972122 }, { 4, 1213648040 },
        { 7, 1213648040 }, { 3, 1240951393 }
    };
    output.groups.assign(entries, entries + 5);
    assert(output.Resolve(port, port) == 1);
    assert(output.Resolve(high, high + 1) == 2);
    assert(output.Resolve(host, host + 4) == 4);
    assert(output.Resolve(1213648040) == 4);
    assert(output.Resolve(port, port + 4) == 3);
    assert(output.Resolve(1213648039) == -1);
    assert(output.Resolve(-1) == -1);
}

int main() {
    CheckGroupNames();
    CheckDigits();
    CheckLiterals();
    CheckAlternatives();
    CheckMessages();
    CheckEmptyBranch();
    CheckCloning();
    CheckContext();
    CheckStandardErrors();
    CheckPool();
    CheckValidation();
    return 0;
}
