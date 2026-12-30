#pragma once

#include "input/connection_steps.h"
#include "input/connection_compiled.h"
#include "input/connection_unwind.h"
#include "input/menu_connect.h"
#include "io/system.h"
#include "pattern/owner.h"

// The real reader is exercised separately by file_test. Menu tests never
// open the system clipboard.
static const char* clipboard_text;

void CSystem::ReadClipboardText(char* buffer, size_t capacity) const {
    assert(clipboard_text && capacity == 1024);
    assert(strcpy_s(buffer, capacity, clipboard_text) == 0);
}

namespace pattern {

struct TestControl : ControlBlock {
    int released;
    int destroyed;

    virtual void Dispose() { ++released; }
    virtual void Destroy() { ++destroyed; }
    virtual void* Deleter(const std::type_info&) { return NULL; }
};

static TestControl test_control;
static Program* active_program;
static int searches;
static CharacterTables tables;
// Replace the system's character tables with a counted local fixture.
SharedTables LocaleTables(unsigned long locale) {
    test_control.references = test_control.weak_references = 1;
    SharedTables result;
    result.tables = &tables;
    result.count.block = &test_control;
    return result;
}

static Step entry = { kStart, NULL };
static Step accept = { kAccept, NULL };
static Step single = { kLongSet, &accept };
static struct {
    TextStep step;
    char text[16];
} endpoint;

// Inject an exception at a known point in the search to check stack cleanup.
template <>
Cursor __fastcall TestLongSet(Cursor first, Cursor last, const LongSet* set,
                              const Program* expression, bool ignore_case) {
    assert(set && expression == active_program && !ignore_case);
    ++searches;
    if (first != last && *first == '!') {
        throw 7;
    }
    return first != last && *first == 'x' ? first + 1 : first;
}

void Compiler::Parse(const char* first, const char* last, unsigned flags) {
    assert(!flags && !program->length && !program->source);
    assert(!program->states.data && !program->states.position && !program->states.end);
    assert(traits->tables == &tables && program->word_class == 0x504);
    if (first != last && *first == '!') {
        throw 9;
    }
    assert(std::string(first, last) ==
           "(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\:(\\d{1,5})");
    active_program = program;
    program->flags = flags;
    program->length = last - first;
    program->capture_count = 4;
    program->restart = 0;
    // Feed a synthetic compiled literal to the real search and dispatch
    // loops. The menu still consumes the resulting prefix and match.
    endpoint.step.type = kLiteral;
    endpoint.step.length = 15;
    endpoint.step.next = &accept;
    strcpy_s(endpoint.text, "192.0.2.1:12000");
    program->first_state = &endpoint.step;
    program->nullable = 0;
    memset(program->start_map, 0, sizeof program->start_map);
    program->start_map['1'] = 1;
}

static void CheckRanges(Expression& expression) {
    std::string text("host=192.0.2.1:12000!");
    Cursor first = text.begin();
    Cursor last = text.end();
    Matches result;
    result.Reset(4, first, last);
    assert(result.Size() == 4);
    assert(result.Length(-1) == std::distance(first, last));
    assert(result.Text(-1).empty() && !result.Length(-2));
    for (unsigned i = 0; i < result.Size(); ++i) {
        assert(!result[i].matched);
        assert(result[i].first == last && result[i].last == last);
    }
    result.End(3, first, true, false);
    result.End(0, first, true, false);
    assert(result.LastClosed() == 3 && result[0].matched);
    result.Reset(2, first, last);
    assert(!result.LastClosed() && !result[0].matched);
    assert(result.Size() == 2 && result[-1].first == first);
    result.Start(first);
    result.Reset(2, first, last);
    assert(result[0].first == last);
    result.SetNames(Shared());
    // The matcher sees the name table through the base of the compiled program.
    const NamedGroupsBase* names = expression.Data();
    assert(dynamic_cast<const NamedGroups*>(names) == active_program);
    assert(dynamic_cast<const CompiledProgram*>(names) == active_program);

    typedef boost::detail::sp_counted_impl_p<CompiledProgram> ProgramOwner;
    typedef boost::detail::sp_counted_impl_p<Traits> TraitsOwner;
    ControlBlock& control = *expression.Storage().count.block;
    ProgramOwner* program = dynamic_cast<ProgramOwner*>(&control);
    TraitsOwner* traits = dynamic_cast<TraitsOwner*>(active_program->characters.count.block);
    assert(program && program->object == active_program && control.references == 1);
    assert(traits && traits->object == active_program->characters.object);
    assert(!dynamic_cast<TraitsOwner*>(&control));
    {
        Shared owner = expression.Storage();
        owner = owner;
        assert(owner.object == active_program && control.references == 2);
        result.SetNames(owner);
        assert(control.references == 3);
    }
    assert(control.references == 2);
    result.SetNames(Shared());
    assert(control.references == 1);

    result.Start(first + 5);
    result.End(0, last - 1, true, false);
    assert(result[-2].matched && result[-2].Text() == "!");
    assert(result[10].first == last - 1 && !result[10].matched);
    assert(result.Text(-1) == "host=" && result.Text(-2).empty());
    assert(result.Length(-1) == 5 && result.Length() == 15);
    assert(!result.Length(1) && !result.Length(2));
    assert(result.Text(1).empty() && result.Text(2).empty());
}

static void CheckUnwind(Matcher& matcher) {
    SavedPosition alternative(4, NULL, matcher.first + 1);
    matcher.stack_top = reinterpret_cast<unsigned*>(&alternative);
    assert(!matcher.UnwindAlternative(false));
    assert(matcher.position == matcher.first + 1);
    assert(matcher.stack_top == reinterpret_cast<unsigned*>(&alternative + 1));

    Capture value;
    value.first = matcher.first;
    value.last = matcher.first + 1;
    value.matched = true;
    SavedCapture capture(1, value);
    matcher.stack_top = reinterpret_cast<unsigned*>(&capture);
    assert(matcher.UnwindCapture(false));
    assert(matcher.output.Text(1) == "w");

    SavedAssertion assertion(NULL, matcher.first, false);
    matcher.stack_top = reinterpret_cast<unsigned*>(&assertion);
    assert(!matcher.UnwindAssertion(false) && matcher.unwinding);
    assert(matcher.position == matcher.first);
    matcher.stack_top = NULL;
}

static void CheckSearch(Expression& expression) {
    Program& program = *active_program;
    const Traits& alphabet = *program.characters.object;
    program.first_state = &single;
    std::string text("w xx");
    Matches result;
    int before = searches;
    program.start_map['x'] = 2;
    program.word_class = 16;
    tables.classes['x'] = tables.classes['w'] = program.word_class;
    tables.classes[' '] = tables.classes['\n'] = 8;
    assert(alphabet.IsClass('_', 0x400) && alphabet.IsClass('\v', 0x2000));
    assert(alphabet.IsClass(' ', 0x1000) && !alphabet.IsClass('\n', 0x1000));
    {
        Matcher matcher(text.begin(), text.end(), result, expression, 0, text.begin());
        assert(matcher.Find() && result.Text() == "x" && result.Text(-1) == "w ");
        assert(!matcher.stack && searches == before + 1);
        assert(matcher.blocks_left == 1024 && matcher.steps == 2);
        assert(matcher.active == &result && result.Size() == 4 && matcher.matched);
        assert(!matcher.independent && !matcher.saved_count && matcher.repeat == &matcher.root);
        assert(!matcher.root.previous && matcher.root.id == -1 && !matcher.root.count);
        assert(matcher.Find() && result.Text() == "x" && result.Text(-1).empty());
        assert(!matcher.Find() && !matcher.stack && searches == before + 2);
        CheckUnwind(matcher);
    }
    program.restart = 1;
    assert(Search(text, result, expression) && result.Text() == "x");
    program.restart = 2;
    assert(!Search(text, result, expression));
    text = "w\nx";
    assert(Search(text, result, expression) && result.Text(-1) == "w\n");
    text = "w\n";
    program.nullable = 1;
    program.first_state = &accept;
    assert(Search(text, result, expression) && !result.Length());
    program.restart = 3;
    program.first_state = &single;
    text = "x";
    assert(Search(text, result, expression, 0x40000));
    assert(!Search(text, result, expression, 4));
    program.restart = 5;
    assert(!Search(text, result, expression));
    assert(Search(text, result, expression, 0x1000));
    text = "p";
    struct {
        TextStep step;
        char text[2];
    } partial;
    partial.step.type = kLiteral;
    partial.step.next = &accept;
    partial.step.length = 2;
    partial.text[0] = 'p';
    partial.text[1] = 'x';
    program.first_state = &partial.step;
    assert(Search(text, result, expression, 0x3000));
    assert(result.Length() == 1 && result.Text().empty());
    {
        Matcher matcher(text.begin(), text.end(), result, expression, 0x1000, text.begin());
        assert(!matcher.Find() && matcher.position == text.begin());
        matcher.position = text.end();
        result.Start(text.end());
        result.End(0, text.end(), true, false);
        before = searches;
        assert(!matcher.Find() && !matcher.stack && searches == before);
    }
    {
        program.first_state = &single;
        text = "!";
        Matcher matcher(text.begin(), text.end(), result, expression, kPosix | 0x1000, text.begin());
        before = searches;
        try {
            matcher.Find();
            assert(false);
        } catch (int code) {
            assert(code == 7 && matcher.unwinding && !matcher.state);
        }
        assert(!matcher.stack && searches == before + 1);
    }
}

static void CheckTextSteps(Expression& expression) {
    std::string text("Ab\r\nAb");
    Matches result;
    Matcher m(text.begin(), text.end(), result, expression, 0, text.begin());
    result.Reset(2, text.begin(), text.end());
    result.Start(text.begin());

    Step end = { kStart, NULL };
    Step advance = { kStart, &end };
    m.state = &advance;
    assert(m.StepBegin() && m.state == &end);
    m.flags |= kNotBufferStart;
    m.state = &advance;
    assert(!m.StepBegin() && m.state == &advance);
    assert(m.StepLineStart());
    m.prefix = m.position;
    m.state = &advance;
    assert(m.StepRestart());

    tables.classes['A'] = tables.classes['b'] = m.word_class;
    m.state = &advance;
    assert(m.StepBoundary());
    m.state = &advance;
    assert(m.StepWordStart());
    ++m.position;
    m.state = &advance;
    assert(m.StepInside());
    m.state = &advance;
    assert(!m.StepBoundary());
    ++m.position;
    m.state = &advance;
    assert(m.StepWordEnd());

    m.state = &advance;
    assert(m.StepLineEnd());
    ++m.position;
    m.state = &advance;
    assert(!m.StepLineStart() && !m.StepLineEnd());
    ++m.position;
    assert(m.StepLineStart());
    m.flags |= kSingleLine;
    m.state = &advance;
    assert(!m.StepLineStart());

    GroupStep group;
    group.index = 1;
    group.next = &end;
    result.Start(1, text.begin(), false);
    result.End(1, text.begin() + 2, true, false);
    m.state = &group;
    assert(m.StepBackRef() && m.position == m.last && m.state == &end);
    m.state = &advance;
    assert(m.StepEnd());
    result.Finish(m.position);
    assert(result.Text() == text && result.Text(1) == "Ab");

    Backstep back;
    back.next = &end;
    back.count = 7;
    m.state = &back;
    assert(!m.StepBackstep() && m.position == m.last);
    back.count = 2;
    assert(m.StepBackstep() && m.position == m.last - 2);
    m.state = &advance;
    assert(m.StepGrapheme() && m.position == m.last - 1);
    m.state = &advance;
    assert(!m.StepSoftEnd());

    CaseStep mode;
    mode.next = &end;
    mode.ignore_case = true;
    m.state = &mode;
    assert(m.StepCase() && m.ignore_case);
    tables.lower['A'] = 'a';
    tables.lower['b'] = 'b';
    struct {
        TextStep step;
        char bytes[2];
    } literal;
    literal.step.next = &end;
    literal.step.length = 2;
    literal.bytes[0] = 'a';
    literal.bytes[1] = 'b';
    m.position = m.first;
    m.state = &literal.step;
    assert(m.StepLiteral() && m.position == m.first + 2 && m.state == &end);
    SetStep set;
    memset(set.members, 0, sizeof set.members);
    set.members['a'] = 1;
    set.next = &end;
    m.position = m.first;
    m.state = &set;
    assert(m.StepSet() && m.position == m.first + 1);
    m.state = &set;
    assert(!m.StepSet() && m.state == &set);
    DotStep dot;
    dot.next = &end;
    dot.mask = 0;
    m.state = &dot;
    assert(m.StepDot());
    m.state = &dot;
    assert(!m.StepDot());
    dot.mask = m.dot_mask;
    assert(m.StepDot() && m.position == m.first + 3);
    BranchStep branch;
    branch.target = &end;
    m.state = &branch;
    assert(m.StepJump() && m.state == &end);
    m.ignore_case = false;
    m.position = text.begin() + 2;
    m.last = text.begin() + 4;
    m.state = &advance;
    assert(m.StepSoftEnd() && m.position == text.begin() + 2);
}

static void CheckBacktracking(Expression& expression) {
    Program& program = *active_program;
    std::string text("xxz");
    Matches result;
    Matcher m(text.begin(), text.end(), result, expression, 0, text.begin());
    result.Reset(2, text.begin(), text.end());
    result.Start(text.begin());
    result.Finish(text.begin() + 2);
    m.prefix = m.first;
    m.steps = 0;
    m.blocks_left = 1;
    m.stack = TakeBlock();
    StackBlock* first_block = m.stack;
    m.stack_top = reinterpret_cast<unsigned*>(first_block);
    m.ExtendStack();
    assert(!m.blocks_left && first_block != m.stack && *m.stack_top == 6);
    assert(m.UnwindBlock(false) && m.stack == first_block);
    assert(m.stack_top == reinterpret_cast<unsigned*>(first_block));
    try {
        m.ExtendStack();
        assert(false);
    } catch (const std::runtime_error& error) {
        assert(!strcmp(error.what(), "Regular expression too big"));
    }
    unsigned* top = reinterpret_cast<unsigned*>(m.stack + 1) - 1;
    m.stack_top = top;
    *top = 0;
    m.PushReturn(7, &entry, result);
    assert(*m.stack_top == 14 && m.UnwindRestore(false) && m.saved_count == 1);
    assert(m.saved[0].id == 7 && m.saved[0].continuation == &entry);
    assert(m.saved[0].matches.Text() == "xx" && m.stack_top == top);
    m.saved_count = 0;

    Step end = { kJump, NULL };
    Capture value;
    value.first = m.first;
    value.last = m.first + 1;
    value.matched = true;
    m.PushCapture(1, value);
    assert(*m.stack_top == 1 && m.UnwindCapture(false));
    assert(result.Text(1) == "x" && m.stack_top == top);
    m.PushAssertion(&end, true);
    assert(*m.stack_top == 3 && !m.UnwindAssertion(true));
    assert(m.state == &end && m.stack_top == top);

    SplitStep split;
    split.next = &entry;
    split.target = &end;
    split.map['x'] = 3;
    split.nullable = 2;
    m.state = &split;
    assert(m.StepFork() && m.state == &entry && *m.stack_top == 4);
    ++m.position;
    assert(m.Unwind(false) && m.position == m.first && m.state == &end);
    m.position = m.last;
    m.state = &split;
    assert(m.StepFork() && m.state == &end && m.stack_top == top);
    split.nullable = 0;
    m.state = &split;
    assert(!m.StepFork() && m.stack_top == top);

    GroupStep group;
    group.index = 2;
    BranchStep call;
    call.next = &end;
    call.target = &group;
    m.state = &call;
    assert(m.StepRecurse() && m.saved_count == 1 && *m.stack_top == 15);
    assert(m.state == &group && m.saved[0].continuation == &end);
    assert(m.saved[0].id == 2 && m.saved[0].matches.Text(1) == "x");
    assert(m.UnwindSave(false) && !m.saved_count && m.stack_top == top);
    m.saved_count = 50;
    m.state = &call;
    assert(!m.StepRecurse() && m.saved_count == 50 && *m.stack_top == 15);
    assert(m.UnwindSave(true) && m.stack_top == top);
    m.saved_count = 0;
    m.position = m.first;

    RepeatStep loop;
    memset(loop.map, 0, sizeof loop.map);
    loop.next = &entry;
    loop.target = &entry;
    loop.nullable = 0;
    loop.minimum = 0;
    loop.maximum = 3;
    loop.leading = false;
    loop.map['z'] = 2;
    loop.id = 1;
    loop.greedy = true;
    loop.map['x'] = 3;
    loop.target = &end;
    m.state = &loop;
    assert(m.StepLoop() && m.state == &entry && *m.stack_top == 4);
    assert(m.repeat->id == 1 && m.repeat->count == 1);
    assert(m.Unwind(false) && m.state == &end && *m.stack_top == 5);
    m.state = &loop;
    assert(m.StepLoop() && m.state == &end && m.repeat->count == 3);
    assert(m.UnwindRepeat(true) && m.repeat == &m.root && m.stack_top == top);

    loop.greedy = false;
    m.state = &loop;
    assert(m.StepLoop() && m.state == &end && *m.stack_top == 13);
    assert(!m.repeat->count && m.Unwind(false) && m.state == &entry);
    assert(m.repeat->count == 1 && *m.stack_top == 5);
    m.PushRepeat(2, m.repeat);
    ++m.position;
    m.PushRepeat(1, m.repeat);
    assert(m.repeat->count == 1 && m.repeat->position == m.first);
    for (unsigned i = 0; i < 3; ++i) {
        assert(m.UnwindRepeat(false));
    }
    assert(m.repeat == &m.root && m.stack_top == top);
    m.PushRun(2, &loop, m.position, 7);
    assert(*m.stack_top == 7 && m.UnwindGreedy(true) && m.stack_top == top);
    ReturnBlock(m.stack);
    m.stack = NULL;

    loop.target = &entry;
    loop.map['x'] = 0;
    SavedRun run(9, 0, &loop, m.first);
    m.stack_top = reinterpret_cast<unsigned*>(&run);
    assert(!m.UnwindAny(false) && run.count == 2 && m.position == m.first + 2);
    assert(m.state == &entry && m.steps == 2);
    run.type = 7;
    loop.map['x'] = 2;
    assert(!m.UnwindGreedy(false) && run.count == 1 && run.position == m.first + 1);
    loop.map['x'] = 0;
    run.type = 12;
    assert(!m.UnwindLongSet(false) && run.count == 2 && run.position == m.first + 2);
    assert(m.UnwindLongSet(false));
    assert(m.stack_top == reinterpret_cast<unsigned*>(&run + 1));

    m.position = m.first;
    m.state = &entry;
    assert(m.StepLongSet() && m.position == m.first + 1 && !m.state);
    m.state = &entry;
    m.position = m.last - 1;
    assert(!m.StepLongSet() && m.position == m.last - 1);

    // The branch after a dot may be taken at the end only if its
    // nullable mask includes the second branch.
    DotStep dot;
    dot.next = &entry;
    dot.mask = 3;
    loop.next = &dot;
    loop.map['z'] = 0;
    run.type = 8;
    run.position = m.first;
    run.count = 0;
    m.flags |= kAllowPartial;
    m.partial_match = false;
    m.stack_top = reinterpret_cast<unsigned*>(&run);
    assert(m.UnwindDot(false) && m.position == m.last && m.partial_match);
    assert(m.stack_top == reinterpret_cast<unsigned*>(&run + 1));
    loop.nullable = 2;
    m.stack_top = reinterpret_cast<unsigned*>(&run);
    assert(!m.UnwindDot(false) && m.position == m.last && m.state == &entry);
    assert(m.stack_top == reinterpret_cast<unsigned*>(&run + 1));

    struct {
        TextStep step;
        char byte;
    } literal;
    literal.step.length = 1;
    literal.byte = 'x';
    loop.next = &literal.step;
    loop.leading = true;
    loop.map['z'] = 2;
    run.type = 10;
    m.stack_top = reinterpret_cast<unsigned*>(&run);
    assert(!m.UnwindLiteral(false) && run.count == 2);
    assert(m.restart == m.first + 2 && m.position == m.restart);
    assert(m.UnwindLiteral(false) && m.stack_top == reinterpret_cast<unsigned*>(&run + 1));

    SetStep set;
    memset(set.members, 0, sizeof set.members);
    set.members['x'] = 1;
    loop.next = &set;
    loop.maximum = 2;
    run.type = 11;
    run.position = m.first;
    run.count = 0;
    m.stack_top = reinterpret_cast<unsigned*>(&run);
    assert(!m.UnwindSet(false) && m.position == m.first + 2);
    assert(m.stack_top == reinterpret_cast<unsigned*>(&run + 1));
    loop.map['z'] = 0;
    m.stack_top = reinterpret_cast<unsigned*>(&run);
    assert(m.UnwindSet(false) && m.position == m.first + 2);
    m.stack_top = NULL;

    std::string mismatch("z");
    Matches failed;
    Matcher limited(mismatch.begin(), mismatch.end(), failed, expression,
                    kContinuous, mismatch.begin());
    limited.max_steps = 0;
    program.first_state = &single;
    try {
        limited.Find();
        assert(false);
    } catch (const std::runtime_error& error) {
        assert(!strcmp(error.what(), "Memory exhausted"));
    }
    assert(!limited.stack && !limited.state);
}

static void CheckGroups(Expression& expression) {
    Program& program = *active_program;
    std::string text("xx");
    Matches result;
    Matcher m(text.begin(), text.end(), result, expression, 0, text.begin());
    result.Reset(2, m.first, m.last);
    result.Start(m.first);
    m.prefix = m.first;
    m.steps = 0;
    m.stack = TakeBlock();
    unsigned* top = reinterpret_cast<unsigned*>(m.stack + 1) - 1;
    *top = 0;
    m.stack_top = top;

    GroupStep open;
    open.index = 1;
    open.next = &entry;
    open.ignore_case = true;
    GroupStep close;
    close.index = 1;
    close.next = &accept;
    close.ignore_case = false;
    m.state = &open;
    assert(m.StepOpen() && m.state == &entry && m.ignore_case);
    assert(*m.stack_top == 1 && result[1].first == m.first);
    m.state = &close;
    ++m.position;
    assert(m.StepClose() && !m.ignore_case && m.state == &accept);
    assert(result.Text(1) == "x" && result.LastClosed() == 1);

    NamedGroup named = { 1, 10000 };
    program.groups.push_back(named);
    GroupStep condition;
    condition.type = kCondition;
    condition.index = 10000;
    condition.next = &accept;
    m.state = &condition;
    assert(m.StepCondition() && m.state == &accept);
    condition.index = 9999;
    m.state = &condition;
    assert(!m.StepCondition() && m.state == &condition);
    condition.index = -10001;
    m.saved_count = 1;
    m.saved[0].id = 1;
    assert(m.StepCondition() && m.state == &accept);
    m.saved_count = 0;
    program.groups.clear();

    assert(m.UnwindCapture(false) && m.stack_top == top && !result[1].matched);
    BranchStep branch;
    branch.next = &condition;
    branch.target = &entry;
    condition.index = 1;
    open.index = -4;
    open.next = &branch;
    open.ignore_case = false;
    m.state = &open;
    assert(m.StepOpen() && m.state == &entry);

    close.index = -1;
    branch.next = &close;
    branch.target = &close;
    open.index = -1;
    m.state = &open;
    assert(m.StepOpen() && m.state == &close && *m.stack_top == 3);
    assert(m.StepClose() && !m.state && !m.UnwindAssertion(true));
    assert(m.stack_top == top && m.state == &accept);
    open.index = -3;
    close.index = -3;
    close.type = kClose;
    m.state = &open;
    assert(m.StepOpen() && m.state == &accept && !m.independent && m.stack_top == top);

    m.position = m.first;
    m.flags = kPerl | kNotEmpty;
    assert(!m.StepAccept());
    m.flags = kPerl | kNotInitialEmpty;
    assert(!m.StepAccept());
    m.flags = kPerl | kWholeBuffer;
    ++m.position;
    assert(!m.StepAccept());
    ++m.position;
    assert(m.StepAccept() && result.Text() == text && !m.state);
    ReturnBlock(m.stack);
    m.stack = NULL;
    m.stack_top = NULL;

    // A complete POSIX search must compare both alternatives. The
    // any-match mode accepts the first one instead.
    struct {
        TextStep step;
        char bytes[2];
    } short_text, long_text;
    short_text.step.type = kLiteral;
    short_text.step.length = 1;
    short_text.step.next = &accept;
    short_text.bytes[0] = 'x';
    long_text.step = short_text.step;
    long_text.step.length = 2;
    long_text.bytes[0] = long_text.bytes[1] = 'x';
    SplitStep split;
    split.type = kAlternate;
    split.next = &short_text.step;
    split.target = &long_text.step;
    split.map['x'] = 3;
    program.first_state = &split;
    assert(Search(text, result, expression, kPosix | kContinuous));
    assert(result.Text() == "xx");
    assert(Search(text, result, expression, kPosix | kContinuous | kAnyMatch));
    assert(result.Text() == "x");
    assert(Search(text, result, expression, kPerl | kContinuous | kWholeBuffer));
    assert(result.Text() == "xx");
    program.first_state = &single;
}

static void CheckBest(Expression& expression) {
    std::string text("abcd");
    Matches best;
    Matcher m(text.begin(), text.end(), best, expression, kPosix | kAnyMatch, text.begin());
    Matches& candidate = *m.active;
    best.Reset(3, m.first, m.last);
    candidate.Reset(3, m.first, m.last);

    // Leftmost takes priority over longest. A later candidate loses even
    // when its end is further to the right.
    candidate.Start(m.first + 1);
    m.position = m.last;
    assert(m.StepAccept() && best.Text() == "bcd" && best.Text(-1) == "a");
    candidate.Start(m.first);
    m.position = m.first + 1;
    assert(m.StepAccept() && best.Text() == "a" && best[-2].Text() == "bcd");
    candidate.Start(m.first + 1);
    m.position = m.last;
    assert(m.StepAccept() && best.Text() == "a");

    // With equal starts the longer match wins. Numbered groups only
    // decide the order once the full match is tied.
    candidate.Start(m.first);
    assert(m.StepAccept() && best.Text() == text);
    m.position = m.first + 3;
    assert(m.StepAccept() && best.Text() == text);
    m.position = m.last;
    candidate.Start(1, m.first + 1, false);
    candidate.End(1, m.last, true, false);
    assert(m.StepAccept() && best.Text(1) == "bcd");
    candidate.Start(1, m.first, false);
    candidate.End(1, m.first + 1, true, false);
    assert(m.StepAccept() && best.Text(1) == "a");
    candidate.End(1, m.first + 2, true, false);
    assert(m.StepAccept() && best.Text(1) == "ab");

    candidate.End(1, m.first + 2, false, false);
    assert(m.StepAccept() && best[1].matched);
    candidate.End(1, m.first + 2, true, false);
    assert(candidate.LastClosed() == 1 && !best.LastClosed());

    // An empty participating group at the end beats a missing group,
    // even though both ranges are [last, last).
    candidate.End(2, m.last, true, false);
    assert(m.StepAccept() && best[2].matched && best.Text(2).empty());
    candidate.End(2, m.last, false, false);
    assert(m.StepAccept() && best[2].matched);
    candidate.End(2, m.last, true, false);
    assert(m.StepAccept() && best[2].matched && best.Text(1) == "ab");

    // Group 2 cannot improve the result if group 1 loses on participation.
    candidate.End(1, m.first + 2, false, false);
    candidate.Start(2, m.first, false);
    candidate.End(2, m.last, true, false);
    assert(m.StepAccept() && best[1].matched && best.Text(2).empty());
    candidate.End(1, m.first + 2, true, false);
    assert(m.StepAccept() && best.Text(2) == text);
}

static void CheckRepeatStates(Expression& expression) {
    std::string text("xxz");
    Matches result;
    Matcher m(text.begin(), text.end(), result, expression, kPerl, text.begin());
    m.prefix = m.first;
    m.stack = TakeBlock();
    unsigned* top = reinterpret_cast<unsigned*>(m.stack + 1) - 1;
    m.stack_top = top;
    *top = 0;
    m.steps = 0;
    RepeatStep loop;
    loop.target = &accept;
    loop.leading = true;
    loop.greedy = true;
    loop.minimum = 1;
    loop.maximum = 4;
    loop.nullable = 0;
    memset(loop.map, 0, sizeof loop.map);
    loop.map['z'] = 2;

    DotStep dot;
    dot.next = &accept;
    dot.mask = 3;
    loop.type = kRepeatDot;
    loop.next = &dot;
    m.state = &loop;
    assert(m.StepRepeatDot() && m.position == m.last && m.restart == m.last);
    assert(*m.stack_top == 7 && m.state == &accept && m.UnwindGreedy(true));
    loop.minimum = 4;
    m.state = &loop;
    m.position = m.first;
    assert(!m.StepRepeatDot() && m.stack_top == top && m.position == m.last);

    m.flags |= kNoNullDot;
    loop.minimum = 1;
    m.state = &loop;
    m.position = m.first;
    assert(m.StepRepeatDot() && m.position == m.last && *m.stack_top == 7);
    assert(m.UnwindGreedy(true) && m.stack_top == top);
    m.flags &= ~kNoNullDot;
    loop.greedy = false;
    loop.minimum = 3;
    m.state = &loop;
    m.position = m.first;
    assert(!m.StepRepeatDot() && m.position == m.last && *m.stack_top == 9);
    assert(m.UnwindAny(true) && m.stack_top == top);
    loop.nullable = 2;
    m.state = &loop;
    m.position = m.first;
    assert(m.StepRepeatDot() && m.position == m.last && m.state == &accept);
    assert(m.UnwindAny(true) && m.stack_top == top);

    struct {
        TextStep step;
        char byte;
    } literal;
    literal.step.length = 1;
    literal.byte = 'x';
    loop.next = &literal.step;
    loop.minimum = 1;
    loop.type = kRepeatLiteral;
    m.state = &loop;
    m.position = m.first;
    assert(!m.StepRepeatLiteral() && m.position == m.first + 1 && *m.stack_top == 10);
    assert(m.Unwind(false) && m.state == &accept && m.position == m.first + 2);
    assert(m.UnwindLiteral(true) && m.stack_top == top);

    SetStep set;
    memset(set.members, 0, sizeof set.members);
    set.members['x'] = 1;
    loop.type = kRepeatSet;
    loop.next = &set;
    loop.greedy = true;
    m.flags |= kAnyMatch;
    m.state = &loop;
    m.position = m.first;
    assert(!m.StepRepeatSet() && m.position == m.first + 1 && *m.stack_top == 11);
    assert(m.UnwindSet(true) && m.stack_top == top);
    m.independent = true;
    m.state = &loop;
    m.position = m.first;
    assert(m.StepRepeatSet() && m.position == m.first + 2 && *m.stack_top == 7);
    assert(m.restart == m.position && m.UnwindGreedy(true));

    loop.type = kRepeatLongSet;
    loop.next = &single;
    m.state = &loop;
    m.position = m.first;
    assert(m.StepRepeatLongSet() && m.position == m.first + 2 && *m.stack_top == 7);
    assert(m.UnwindGreedy(true) && m.stack_top == top);
    loop.minimum = 3;
    m.state = &loop;
    m.position = m.first;
    assert(!m.StepRepeatLongSet() && m.position == m.first + 2 && m.stack_top == top);

    ReturnBlock(m.stack);
    m.stack = NULL;
    m.stack_top = NULL;
}

static void TestMatcher() {
    Expression expression("(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\:(\\d{1,5})");
    Matches output;
    std::string text("input");
    Program& program = *active_program;
    program.flags = kFailed;
    int before = searches;
    assert(!Search(text, output, expression));
    assert(searches == before);

    program.flags = 0;
    program.status = 1;
    bool rejected = false;
    try {
        Search(text, output, expression);
    } catch (const std::invalid_argument& error) {
        rejected = true;
        assert(!strcmp(error.what(), "Invalid regular expression object"));
    }
    assert(rejected && searches == before);
    program.status = 0;

    program.flags = kIgnoreCase | 1;
    program.length = 4;
    {
        Matcher m(text.begin(), text.end(), output, expression, 0x40, text.begin());
        assert(m.flags == (kPosix | 0x40) && m.ignore_case && m.dot_mask == 2);
        assert(m.temporary.value && m.active == m.temporary.value);
        assert(m.max_steps == 100080);
        {
            Repeat nested(m.repeat);
            nested.previous = m.repeat;
            m.repeat = &nested;
        }
        assert(m.repeat == &m.root);
    }
    {
        Matcher m(text.begin(), text.end(), output, expression, kPerl, text.begin());
        assert(m.flags == kPerl && m.active == &output);
    }

    program.flags = 0x1001;
    program.length = 0;
    {
        Matcher m(text.begin(), text.end(), output, expression, 0, text.begin());
        assert(m.flags == kPerl && m.max_steps == 100025);
    }
    {
        Matcher m(text.end(), text.end(), output, expression, 0, text.begin());
        assert(m.max_steps == 100001);
    }
    {
        std::string long_input(20000, 'x');
        Matcher m(long_input.begin(), long_input.end(), output, expression, 0, long_input.begin());
        assert(m.max_steps == 100000000);
    }
    program.length = ~0u;
    {
        Matcher m(text.begin(), text.end(), output, expression, 0, text.begin());
        assert(m.max_steps == ~static_cast<unsigned __int64>(0) - 2);
    }
    program.flags = 0;
    CheckRanges(expression);
    CheckSearch(expression);
    CheckTextSteps(expression);
    CheckBacktracking(expression);
    CheckGroups(expression);
    CheckBest(expression);
    CheckRepeatStates(expression);
}

}

static void TestConnectCommands(CMenuConnect& menu) {
    InputCounters& held = g_MenuController->held;
    menu.config->host_port = 10990;
    menu.config->client_port = 10991;
    menu.config->address[0] = 192;
    menu.config->address[1] = 0;
    menu.config->address[2] = 2;
    menu.config->address[3] = 1;
    held.buttons[0] = 1;
    assert(menu.Update() && menu.state == CMenuConnect::kHost && !menu.step);
    assert(menu.port == 10990 && menu.guides[0].visible);
    menu.OnResume();

    held.vertical = 1;
    assert(menu.Update() && menu.state == CMenuConnect::kAddress && !menu.step);
    assert(menu.port == 10991 && menu.address[0] == 192 && menu.address[3] == 1);
    held.vertical = 0;
    menu.OnResume();

    menu.command_cursor.index = CMenuConnect::kFromFavorites;
    assert(menu.Update() && menu.state == CMenuConnect::kCommands);
    menu.command_cursor.index = CMenuConnect::kFromHistory;
    menu.config->history.clear();
    assert(menu.Update() && menu.state == CMenuConnect::kCommands);
    menu.config->history.push_back("first");
    assert(menu.Update() && menu.state == CMenuConnect::kHistory && g_DialogBox->visible);
    menu.OnResume();

    menu.command_cursor.index = CMenuConnect::kFromClipboard;
    clipboard_text = "no address";
    assert(menu.Update() && menu.state == CMenuConnect::kCommands);
    clipboard_text = "host=192.0.2.1:12000!";
    assert(menu.Update() && menu.state == CMenuConnect::kClipboard);
    assert(menu.endpoint == "192.0.2.1" && menu.port == 12000);
    assert(g_YesSelected->visible && pattern::test_control.released == 2);
    assert(pattern::test_control.destroyed == 2);
    pattern::TestMatcher();
    assert(pattern::test_control.released == 3 && pattern::test_control.destroyed == 3);
    bool rejected = false;
    try {
        pattern::Expression invalid("!");
    } catch (int error) {
        rejected = error == 9;
    }
    assert(rejected && pattern::test_control.released == 4);
    assert(pattern::test_control.destroyed == 4);
    clipboard_text = NULL;
    menu.OnResume();

    menu.command_cursor.index = CMenuConnect::kChooseProfile;
    assert(menu.Update() && menu.state == CMenuConnect::kProfiles);
    menu.OnResume();
    menu.command_cursor.index = CMenuConnect::kBack;
    assert(!menu.Update());
    g_MenuController->Clear();
    held.buttons[1] = 1;
    assert(!menu.Update());
    g_MenuController->Clear();
    SetKeyHeld(DIK_ESCAPE, 1);
    assert(!menu.Update());
    SetKeyHeld(DIK_ESCAPE, 0);
}
