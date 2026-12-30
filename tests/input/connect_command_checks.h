#pragma once

#include "input/connection_steps.h"
#include "input/connection_unwind.h"
#include "input/menu_connect.h"
#include "io/system.h"

#include <new>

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
};

static TestControl test_control;
static Program program;
static int searches;
static bool exercise_search;
static CharacterTables tables;
static Traits alphabet;

static Step entry = { kStart, NULL };

const Matcher::StartMethod state_methods[30] = {
    &Matcher::StepOpen, NULL, &Matcher::StepLiteral
};

Cursor __fastcall TestLongSet(const Step* set, Cursor first, Cursor last,
                              const Program* expression, bool ignore_case) {
    assert(set && expression == &program && !ignore_case);
    return first != last && *first == 'x' ? first + 1 : first;
}

void Expression::Compile(const char* first, const char* last, unsigned flags) {
    assert(!flags && !storage.object && !storage.control);
    assert(std::string(first, last) ==
           "(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\:(\\d{1,5})");
    test_control.references = test_control.weak_references = 1;
    program.length = last - first;
    program.word_class = 24;
    program.capture_count = 4;
    program.restart = 0;
    program.first_state = &entry;
    program.nullable = 0;
    alphabet.tables = &tables;
    program.traits = &alphabet;
    memset(program.start_map, 0, sizeof program.start_map);
    program.start_map['h'] = program.start_map['n'] = 1;
    storage.object = &program;
    storage.control = &test_control;
}

// Supply only the entry state. The search and dispatch loops own the
// stack, choose candidates and handle failed attempts and exceptions.
bool Matcher::StepOpen() {
    ++searches;
    assert(stack && stack_top && *stack_top == 2 && blocks_left == 1024);
    assert(position == restart && (flags & 0x200) && steps >= 1 && !matched);
    assert(state == &entry);
    state = NULL;
    assert(active->names.object == &program && active->names.control == &test_control);
    assert(active->captures.size() == ((flags & 0x40000) ? 3 : 6));
    if (exercise_search) {
        if (position != last && *position == '!') {
            throw 7;
        }
        if (position != last && *position != 'x') {
            partial_match = true;
            return false;
        }
        matched = true;
        if (position != last) {
            ++position;
        }
        active->End(0, position, true, false);
        return true;
    }
    assert(first == base && position == first && flags == (kPerl | 0x200));
    assert(active == &output && !temporary.value && !partial);
    assert(!state && !saved_count);
    assert(repeat == &root && !root.previous && root.id == -1 && root.count == 0);
    assert(dot_mask == 3 && word_class == 24 && !ignore_case);
    Matches& result = *active;
    if (std::string(first, last) == "no address") {
        return false;
    }
    assert(std::string(first, last) == "host=192.0.2.1:12000!");
    result.Reset(4, first, last);
    assert(result.captures.size() == 6);
    assert(result.Length(-1) == std::distance(first, last));
    assert(result.Text(-1).empty() && !result.Length(-2));
    for (size_t i = 2; i < result.captures.size(); ++i) {
        assert(!result.captures[i].matched);
        assert(result.captures[i].first == last && result.captures[i].last == last);
    }
    result.last_closed = 3;
    result.captures[2].matched = true;
    result.Reset(2, first, last);
    assert(!result.last_closed && !result.captures[2].matched);
    assert(result.captures.size() == 4 && result.captures[1].first == first);
    result.captures[2].first = first;
    result.Reset(2, first, last);
    assert(result.captures[2].first == last);
    result.SetNames(Shared());
    assert(test_control.references == 1);
    {
        Shared owner = expression.Storage();
        owner = owner;
        assert(owner.object == &program && test_control.references == 2);
        result.SetNames(owner);
        assert(result.names.control == &test_control && test_control.references == 3);
    }
    assert(test_control.references == 2);
    result.SetNames(Shared());
    assert(test_control.references == 1 && !result.names.control);

    result.Start(first + 5);
    result.End(0, last - 1, true, false);
    assert(result.captures[0].matched && result.captures[0].Text() == "!");
    assert(result.unmatched.first == last - 1 && !result.unmatched.matched);
    assert(result.Text(-1) == "host=" && result.Text(-2).empty());
    assert(result.Length(-1) == 5 && result.Length() == 15);
    assert(!result.Length(1) && !result.Length(2));
    assert(result.Text(1).empty() && result.Text(2).empty());
    matched = true;
    return true;
}

static void CheckUnwind(Matcher& matcher) {
    SavedPosition alternative = { 4, NULL, matcher.first + 1 };
    matcher.stack_top = reinterpret_cast<unsigned*>(&alternative);
    assert(!matcher.UnwindAlternative(false));
    assert(matcher.position == matcher.first + 1);
    assert(matcher.stack_top == reinterpret_cast<unsigned*>(&alternative + 1));

    SavedCapture capture;
    capture.type = 1;
    capture.index = 1;
    capture.value.first = matcher.first;
    capture.value.last = matcher.first + 1;
    capture.value.matched = true;
    matcher.stack_top = reinterpret_cast<unsigned*>(&capture);
    assert(matcher.UnwindCapture(false));
    assert(matcher.output.Text(1) == "w");

    SavedAssertion assertion;
    assertion.type = 3;
    assertion.state = NULL;
    assertion.position = matcher.first;
    assertion.positive = false;
    matcher.stack_top = reinterpret_cast<unsigned*>(&assertion);
    assert(!matcher.UnwindAssertion(false) && matcher.unwinding);
    assert(matcher.position == matcher.first);
    matcher.stack_top = NULL;
}

static void CheckSearch(Expression& expression) {
    exercise_search = true;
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
    assert(Search(text, result, expression) && !result.Length());
    program.restart = 3;
    text = "x";
    assert(Search(text, result, expression, 0x40000));
    assert(!Search(text, result, expression, 4));
    program.restart = 5;
    assert(!Search(text, result, expression));
    assert(Search(text, result, expression, 0x1000));
    text = "p";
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
    exercise_search = false;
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
    ReturnBlock(m.stack);
    m.stack = NULL;

    union {
        void* align;
        char bytes[sizeof(SavedReturn)];
    } storage;
    SavedReturn* frame = new (storage.bytes) SavedReturn;
    frame->type = 14;
    frame->id = 7;
    frame->continuation = &entry;
    frame->matches.Reset(2, text.begin(), text.end());
    frame->matches.Start(text.begin());
    frame->matches.Finish(text.begin() + 2);
    m.stack_top = reinterpret_cast<unsigned*>(frame);
    assert(m.UnwindRestore(false) && m.saved_count == 1);
    assert(m.saved[0].id == 7 && m.saved[0].continuation == &entry);
    assert(m.saved[0].matches.Text() == "xx");

    RepeatStep loop;
    memset(loop.map, 0, sizeof loop.map);
    loop.next = &entry;
    loop.target = &entry;
    loop.nullable = 0;
    loop.minimum = 0;
    loop.maximum = 3;
    loop.leading = false;
    loop.map['z'] = 2;
    SavedRun run = { 9, 0, &loop, m.first };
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
    exercise_search = true;
    try {
        limited.Find();
        assert(false);
    } catch (const std::runtime_error& error) {
        assert(!strcmp(error.what(), "Memory exhausted"));
    }
    exercise_search = false;
    assert(!limited.stack && !limited.state);
}

static void TestMatcher() {
    Expression expression("(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\:(\\d{1,5})");
    Matches output;
    std::string text("input");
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
    CheckSearch(expression);
    CheckTextSteps(expression);
    CheckBacktracking(expression);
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
