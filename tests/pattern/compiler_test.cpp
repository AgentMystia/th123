#include "pattern/compiler.h"
#include "pattern/error.h"
#include "pattern/exception.h"
#include "pattern/stack_pool.h"

#include <assert.h>
#include <string.h>

using namespace pattern;

struct ParserInput {
    Program output;
    CharacterTables tables;
    Traits alphabet;

    ParserInput() : output(SharedTraits()) {
        output.flags = 0;
        output.characters.object = &alphabet;
        alphabet.tables = &tables;
        tables.locale = 0x0409;
        tables.sort_format = CharacterTables::kSimple;
        tables.sort_marker = 0;
        memset(tables.syntax, 0, sizeof tables.syntax);
        memset(tables.classes, 0, sizeof tables.classes);
        for (unsigned i = 0; i != 256; ++i) {
            tables.lower[i] = static_cast<char>(i);
        }
        tables.classes[' '] = 8;
        tables.classes['x'] = 0x100;
        tables.classes['7'] = 4;
        tables.syntax['('] = kOpenGroup;
        tables.syntax[')'] = kCloseGroup;
        tables.syntax['$'] = kDollar;
        tables.syntax['^'] = kCaret;
        tables.syntax['.'] = kPeriod;
        tables.syntax['*'] = kStar;
        tables.syntax['+'] = kPlus;
        tables.syntax['?'] = kQuestion;
        tables.syntax['['] = kOpenSet;
        tables.syntax[']'] = kCloseSet;
        tables.syntax['d'] = kClass;
        tables.syntax['D'] = kNotClass;
        tables.syntax['|'] = kPipe;
        tables.syntax['\\'] = kEscape;
        tables.syntax['#'] = kComment;
        tables.syntax['{'] = kOpenBrace;
        tables.syntax['}'] = kCloseBrace;
        tables.syntax['\n'] = kNewline;
        tables.syntax[','] = kComma;
        tables.syntax['-'] = kMinus;
        tables.syntax['<'] = kOpenAngle;
        tables.syntax['>'] = kCloseAngle;
        tables.syntax['\''] = kQuote;
        tables.syntax[':'] = kColon;
        tables.syntax['='] = kEquals;
        tables.syntax['!'] = kBang;
        tables.syntax['a'] = kBell;
        tables.syntax['b'] = kBackspace;
        tables.syntax['c'] = kControl;
        tables.syntax['e'] = kEscapeChar;
        tables.syntax['f'] = kFormFeed;
        tables.syntax['n'] = kLineFeed;
        tables.syntax['r'] = kCarriageReturn;
        tables.syntax['t'] = kTab;
        tables.syntax['v'] = kVerticalTab;
        tables.syntax['x'] = kHex;
        tables.syntax['E'] = kEndQuote;
        tables.syntax['B'] = kNotBoundary;
        tables.syntax['`'] = kBufferBegin;
        tables.syntax['Q'] = kBeginQuote;
        tables.syntax['X'] = kCluster;
        tables.syntax['C'] = kByte;
        tables.syntax['Z'] = kSoftBufferEnd;
        tables.syntax['G'] = kSearchStart;
        tables.syntax['p'] = kProperty;
        tables.syntax['P'] = kNotProperty;
        tables.syntax['g'] = kGroupReference;
        tables.syntax['K'] = kResetStart;
        tables.syntax['R'] = kLineBreak;
        tables.syntax['s'] = kClass;
        tables.syntax['S'] = kNotClass;
        tables.syntax['w'] = kClass;
        tables.syntax['W'] = kNotClass;
        tables.syntax['N'] = kNamedChar;
        for (char digit = '0'; digit <= '9'; ++digit) {
            tables.syntax[digit] = kDigit;
        }
        tables.lower['A'] = 'a';
        tables.lower['D'] = 'd';
        tables.lower['W'] = 'w';
        tables.lower['S'] = 's';
        tables.lower[0xff] = 'z';
    }
};

struct Fixture : ParserInput, Compiler {
    explicit Fixture(const char* text = "") : Compiler(output) {
        ignore_case = false;
        current = first = text;
        last = first + strlen(text);
    }
};

static void CheckCharacterClasses() {
    CharacterTables tables;
    for (unsigned i = 0; i != 256; ++i) {
        tables.lower[i] = static_cast<char>(i >= 'A' && i <= 'Z' ? i + 32 : i);
    }
    const struct {
        const char* name;
        unsigned mask;
    } cases[] = {
        { "alnum", 0x104 }, { "alpha", 0x100 }, { "blank", 0x40 },
        { "cntrl", 0x20 }, { "d", 4 }, { "digit", 4 }, { "graph", 0x597 },
        { "h", 0x1000 }, { "l", 2 }, { "lower", 2 }, { "print", 0x5df },
        { "punct", 0x10 }, { "s", 8 }, { "space", 8 }, { "u", 1 },
        { "unicode", 0x800 }, { "upper", 1 }, { "v", 0x2000 },
        { "w", 0x504 }, { "word", 0x504 }, { "xdigit", 0x80 },
        { "WORD", 0x504 }, { "XDigit", 0x80 }, { "unknown", 0 },
        { "a", 0 }, { "z", 0 }, { "wor", 0 }, { "wordx", 0 }
    };
    for (unsigned i = 0; i != sizeof(cases) / sizeof(cases[0]); ++i) {
        const char* first = cases[i].name;
        assert(tables.LookupClass(first, first + strlen(first)) == cases[i].mask);
    }

    const char word[] = "WORD";
    tables.aliases["word"] = 9;
    assert(tables.LookupClass(word, word + 4) == 9);
    tables.aliases["WORD"] = 42;
    assert(tables.LookupClass(word, word + 4) == 42);
    const char extended[] = { static_cast<char>(0xff) };
    tables.lower[0xff] = 's';
    assert(tables.LookupClass(extended, extended + 1) == 8);

    // Exercise the heap-backed string path as well as small names.
    const char custom[] = "LocalCharacterClass";
    tables.aliases["localcharacterclass"] = 123;
    assert(tables.LookupClass(custom, custom + strlen(custom)) == 123);
}

static void CheckParser() {
    Fixture literal("AA");
    assert(literal.word_mask == 0x504 && literal.output.word_class == 0x504);
    assert(literal.space_mask == 8 && literal.lower_mask == 2);
    assert(literal.upper_mask == 1 && literal.alpha_mask == 0x100);
    literal.Parse(literal.first, literal.last, 0x100002);
    assert(!literal.output.status && literal.output.capture_count == 1);
    assert(literal.output.source != literal.first && literal.output.length == 2);
    assert(!strcmp(literal.output.source, literal.first));
    Literal* text = static_cast<Literal*>(literal.output.root);
    assert(text->length == 2 && memcmp(text->Text(), "aa", 2) == 0);

    Fixture space(" A");
    space.output.flags = 0x800;
    assert(space.ParseLiteral() && !space.previous);
    assert(space.ParseLiteral() && space.previous->type == kLiteral);

    Fixture perl("(A)");
    perl.Parse(perl.first, perl.last, 0x100000);
    assert(perl.output.flags == 0x100000 && perl.output.capture_count == 2);
    BackReference* open = reinterpret_cast<BackReference*>(perl.output.states.data);
    assert(open->type == kStart && !open->index && open->ignore_case);

    Fixture basic("\\)");
    basic.Parse(basic.first, basic.last, 0x40001);
    assert(basic.output.flags == 0x40001 && basic.output.status == 8);
    assert(!basic.output.source && !basic.ignore_case);

    Fixture empty;
    empty.Parse(empty.first, empty.last, 0x1040000);
    assert(empty.output.status == 17 && !empty.output.source);
    assert(!empty.previous);
}

static State* Next(State* state) {
    return state->successor;
}

static void CheckGroups() {
    Fixture nested("a((b)c|d)e");
    nested.Parse(nested.first, nested.last, 0x800000);
    assert(!nested.output.status && nested.output.capture_count == 3);
    assert(nested.captures == 2 && nested.closed_groups == 3);
    assert(nested.output.capture_offsets.size() == 2);
    assert(nested.output.capture_offsets[0] == CaptureOffsets(1, 8));
    assert(nested.output.capture_offsets[1] == CaptureOffsets(2, 4));
    assert(nested.jumps.empty() && !nested.branch && nested.capture_base == -1);

    Fixture repeated("(a|b)+");
    repeated.Parse(repeated.first, repeated.last, 0);
    State* start = reinterpret_cast<State*>(repeated.output.states.data);
    assert(Next(start)->type == kLoop);
    BackReference* open = static_cast<BackReference*>(Next(Next(start)));
    assert(open->type == kStart && open->index == 1);
    assert(Next(open)->type == kAlternate && repeated.output.capture_offsets.empty());

    Fixture suppressed("(x)");
    suppressed.Parse(suppressed.first, suppressed.last, 0xc00000);
    assert(!suppressed.captures && !suppressed.closed_groups);
    assert(suppressed.output.capture_count == 1 && suppressed.output.capture_offsets.empty());

    std::string many;
    for (int i = 0; i != 32; ++i) {
        many += "()";
    }
    Fixture groups(many.c_str());
    groups.Parse(groups.first, groups.last, 0);
    assert(groups.captures == 32 && groups.closed_groups == 0x7fffffff);

    const char* errors[] = { "(", "(x", "((x)", ")" };
    for (unsigned i = 0; i != sizeof(errors) / sizeof(errors[0]); ++i) {
        Fixture missing(errors[i]);
        missing.Parse(missing.first, missing.last, 0x40000);
        assert(missing.output.status == 8 && !missing.output.source);
    }
}

static State* FindState(Fixture& compiler, StateType type) {
    State* state = compiler.output.root;
    while (state && state->type != type) {
        state = state->successor;
    }
    assert(state);
    return state;
}

static void CheckCollatingNames() {
    Fixture f;
    const struct {
        const char* name;
        int code;
    } names[] = {
        { "NUL", 0 }, { "SOH", 1 }, { "alert", 7 }, { "tab", 9 }, { "IS1", 31 },
        { "space", 32 }, { "five", '5' }, { "left-square-bracket", '[' },
        { "backslash", '\\' }, { "A", 'A' }, { "z", 'z' }, { "DEL", 127 }, { "?", '?' }
    };
    for (unsigned i = 0; i != sizeof(names) / sizeof(names[0]); ++i) {
        const char* start = names[i].name;
        std::string result = f.alphabet.LookupCollatingName(start, start + strlen(start));
        assert(result.size() == 1 && result[0] == names[i].code);
    }
    const char* digraphs[] = { "ae", "Ch", "LL", "Ss", "nj", "Dz", "LJ" };
    for (unsigned i = 0; i != sizeof(digraphs) / sizeof(digraphs[0]); ++i) {
        const char* start = digraphs[i];
        assert(f.alphabet.LookupCollatingName(start, start + 2) == start);
    }

    const char key[] = "space";
    const char upper[] = "SPACE";
    assert(f.alphabet.LookupCollatingName(upper, upper + 5).empty());
    assert(f.alphabet.LookupCollatingName(key, key).empty());
    f.tables.collating_names[key] = "custom";
    assert(f.alphabet.LookupCollatingName(key, key + 5) == "custom");
    assert(f.alphabet.LookupCollatingName(key, key + 1) == "s");
}

static void CheckSortKeys() {
    Fixture f;
    const char text[] = "ABC";
    const char folded[] = "aBC";
    std::string key = f.alphabet.Transform(text, text + 3);
    assert(!key.empty() && key[key.size() - 1]);
    assert(f.tables.Transform(text, text + 3) == key);
    assert(f.alphabet.Transform(text, text).empty());
    assert(f.alphabet.TransformPrimary(text, text + 3) == f.tables.Transform(folded, folded + 3));
    f.tables.sort_format = CharacterTables::kUnknown;
    assert(f.alphabet.TransformPrimary(text, text + 3) == f.tables.Transform(folded, folded + 3));
    f.tables.sort_format = CharacterTables::kFixed;
    f.tables.sort_marker = 1;
    assert(f.alphabet.TransformPrimary(text, text + 3) == key.substr(0, 1));
    f.tables.sort_marker = 0;
    assert(f.alphabet.TransformPrimary(text, text + 3) == std::string(1, '\0'));
    f.tables.sort_format = CharacterTables::kDelimited;
    f.tables.sort_marker = key[0];
    assert(f.alphabet.TransformPrimary(text, text + 3) == std::string(1, '\0'));
    f.tables.sort_marker = 0;
    assert(f.alphabet.TransformPrimary(text, text + 3) == key);
    if (key.size() > 1 && key[0] != key[1]) {
        f.tables.sort_marker = key[1];
        assert(f.alphabet.TransformPrimary(text, text + 3) == key.substr(0, 1));
    }
}

static bool Contains(const Compiler& compiler, unsigned char ch) {
    assert(compiler.previous && compiler.previous->type == kSet);
    return static_cast<SmallSet*>(compiler.previous)->members[ch] != 0;
}

static void CheckSetSyntax() {
    Fixture range("[a-c-]z");
    assert(range.ParseSet() && *range.current == 'z');
    for (unsigned i = 0; i < 256; ++i) {
        assert(Contains(range, static_cast<unsigned char>(i)) ==
               ((i >= 'a' && i <= 'c') || i == '-'));
    }
    Fixture leading("[^]r^]");
    assert(leading.ParseSet() && leading.current == leading.last);
    assert(!Contains(leading, ']') && !Contains(leading, 'r') && !Contains(leading, '^'));
    assert(Contains(leading, '[') && Contains(leading, 0xff));

    Fixture classes("[[:digit:][:^word:]]");
    assert(classes.ParseSet() && classes.current == classes.last);
    assert(Contains(classes, '7') && Contains(classes, '!'));
    assert(!Contains(classes, '_') && !Contains(classes, 'x'));
    Fixture masks("[\\d\\D\\x41]");
    assert(masks.ParseSet());
    for (unsigned i = 0; i < 256; ++i) {
        assert(Contains(masks, static_cast<unsigned char>(i)));
    }
    Fixture folded("[A[:upper:]]");
    folded.ignore_case = true;
    folded.output.flags = 0x100000;
    assert(folded.ParseSet());
    assert(Contains(folded, 'a') && Contains(folded, 'A') && Contains(folded, 'x'));
    assert(!Contains(folded, '7'));

    Fixture elements("[[.ll.][=ch=]]");
    assert(elements.ParseSet() && elements.previous->type == kLongSet);
    LongSet* set = static_cast<LongSet*>(elements.previous);
    assert(!set->single_character && !set->negated);
    assert(set->singles == 2 && set->ranges == 0 && set->equivalents == 1);
    const char* members = reinterpret_cast<const char*>(set + 1);
    assert(!memcmp(members, "ll\0ch\0", 6));
    const char name[] = "ch";
    std::string key = elements.alphabet.TransformPrimary(name, name + 2);
    assert(!memcmp(members + 6, key.c_str(), key.size() + 1));

    // Check the actual packed payload with both matcher instantiations.
    const std::string selected("llama");
    assert(TestLongSet(selected.begin(), selected.end(), set, &elements.output, false) ==
           selected.begin() + 2);
    const char* text = selected.c_str();
    assert(TestLongSet(text, text + 1, set, &elements.output, false) == text);
    assert(TestLongSet(text, text + 2, set, &elements.output, false) == text + 2);

    Fixture one("[[=space=]]");
    assert(one.ParseSet() && Contains(one, ' ') && !Contains(one, 'x'));
    Fixture collate("[a-b]");
    collate.output.flags = 0x200000;
    assert(collate.ParseSet() && Contains(collate, 'a') && Contains(collate, 'b'));

    Fixture pairs;
    CharacterSet source;
    source.AddRange(CharacterPair('a'), CharacterPair('b', 'c'));
    source.AddRange(CharacterPair('d', 'e'), CharacterPair('f'));
    source.classes = pairs.lower_mask;
    source.excluded = pairs.upper_mask;
    source.negated = true;
    pairs.output.flags = 0x100000;
    set = static_cast<LongSet*>(pairs.AppendSet(source));
    assert(set && set == pairs.previous && set->negated && !set->single_character);
    assert(set->classes == (pairs.lower_mask | pairs.alpha_mask));
    assert(set->exclusions == (pairs.upper_mask | pairs.alpha_mask));
    assert(set->ranges == 2 && set->singles == 2);
    assert(!memcmp(set + 1, "bc\0de\0a\0bc\0de\0f", 16));

    Fixture sorted;
    CharacterSet sorted_range;
    sorted_range.AddRange(CharacterPair('a'), CharacterPair('b', 'c'));
    sorted_range.AddEquivalent(CharacterPair('x'));
    sorted.output.flags = 0x200000;
    set = static_cast<LongSet*>(sorted.AppendSet(sorted_range));
    assert(set && set->singles == 1 && set->ranges == 1 && set->equivalents == 1);
    members = reinterpret_cast<const char*>(set + 1);
    const char sample[] = "abcx";
    std::string lower = sorted.alphabet.Transform(sample, sample + 1);
    std::string upper = sorted.alphabet.Transform(sample + 1, sample + 3);
    key = sorted.alphabet.TransformPrimary(sample + 3, sample + 4);
    assert(!memcmp(members, "bc", 3));
    members += 3;
    assert(!memcmp(members, lower.c_str(), lower.size() + 1));
    members += lower.size() + 1;
    assert(!memcmp(members, upper.c_str(), upper.size() + 1));
    members += upper.size() + 1;
    assert(!memcmp(members, key.c_str(), key.size() + 1));

    Fixture growing;
    CharacterSet many;
    for (int i = 0; i < 500; ++i) {
        many.Add(CharacterPair('A', 'B'));
    }
    growing.ignore_case = true;
    set = static_cast<LongSet*>(growing.AppendSet(many));
    assert(set && set == growing.previous && set->singles == 500);
    assert(reinterpret_cast<char*>(set) == growing.output.states.data);
    members = reinterpret_cast<const char*>(set + 1);
    assert(!memcmp(members, "aB", 3) && !memcmp(members + 499 * 3, "aB", 3));

    Fixture reverse;
    CharacterSet invalid_range;
    invalid_range.AddRange(CharacterPair('z', 'z'), CharacterPair('a'));
    assert(!reverse.AppendSet(invalid_range));

    Fixture word_begin("[[:<:]]");
    assert(word_begin.ParseSet() && word_begin.previous->type == kWordStart);
    Fixture word_end("[[:>:]]");
    assert(word_end.ParseSet() && word_end.previous->type == kWordEnd);

    const struct {
        const char* pattern;
        unsigned error;
    } invalid[] = {
        { "[", 7 }, { "[a", 7 }, { "[a-", 7 }, { "[a-b-c]", 11 }, { "[z-a]", 11 },
        { "[[:absent:]]", 4 }, { "[[.missing.]]", 3 }, { "[[=missing=]]", 3 }
    };
    for (unsigned i = 0; i != sizeof(invalid) / sizeof(invalid[0]); ++i) {
        Fixture f(invalid[i].pattern);
        f.output.flags = 0x40000;
        f.ParseSet();
        assert(f.output.status == invalid[i].error && f.current == f.last);
    }
}

static void CheckEscapeSyntax() {
    const struct {
        const char* text;
        StateType type;
    } states[] = {
        { "\\<", kWordStart }, { "\\>", kWordEnd }, { "\\b", kBoundary },
        { "\\B", kInsideWord }, { "\\'", kBufferEnd }, { "\\Z", kSoftEnd },
        { "\\G", kRestart }, { "\\C", kDot }, { "\\X", kGrapheme }
    };
    for (unsigned i = 0; i != sizeof(states) / sizeof(states[0]); ++i) {
        Fixture f(states[i].text);
        assert(f.ParsePerl() && f.current == f.last && f.previous->type == states[i].type);
    }

    Fixture basic("\\b");
    assert(basic.ParseBasic() && basic.previous->type == kLiteral);
    assert(static_cast<Literal*>(basic.previous)->Text()[0] == 'b');
    Fixture boundary("\\b");
    boundary.output.flags = 0x1001;
    assert(boundary.ParseBasic() && boundary.previous->type == kBoundary);
    Fixture word("\\W");
    word.output.flags = 0x1001;
    assert(word.ParseBasic() && !Contains(word, 'x') && !Contains(word, '_') && Contains(word, '!'));
    Fixture group("\\(x\\)\\+");
    group.Parse(group.first, group.last, 0x401);
    assert(group.current == group.last && group.output.capture_count == 2);

    Fixture parens("\\s(");
    parens.output.flags = 0x1001;
    assert(parens.ParseBasic() && parens.current == parens.last);
    assert(Contains(parens, '(') && Contains(parens, '[') && Contains(parens, '{'));
    Fixture symbol("\\S_");
    symbol.output.flags = 0x1001;
    assert(symbol.ParseBasic() && !Contains(symbol, '_') && !Contains(symbol, '$'));
    assert(Contains(symbol, 'x'));
    Fixture unknown("\\s?");
    unknown.output.flags = 0x41001;
    assert(!unknown.ParseBasic() && unknown.output.status == 4);

    Fixture digits("\\D");
    assert(digits.ParsePerl() && Contains(digits, 'x') && !Contains(digits, '7'));
    Fixture prop("\\p{alpha}!");
    assert(prop.ParsePerl() && *prop.current == '!');
    assert(Contains(prop, 'x') && !Contains(prop, '7'));
    Fixture short_prop("\\Pd!");
    assert(short_prop.ParsePerl() && *short_prop.current == '!');
    assert(Contains(short_prop, 'x') && !Contains(short_prop, '7'));
    Fixture reset("\\K");
    reset.output.flags = 0x100000;
    assert(reset.ParsePerl() && reset.previous->type == kStart);
    BackReference* open = static_cast<BackReference*>(reset.previous);
    assert(open->index == -5 && open->ignore_case);

    Fixture relative("\\g{-2}!");
    relative.captures = 3;
    relative.closed_groups = 2;
    assert(relative.ParsePerl() && *relative.current == '!');
    assert(static_cast<BackReference*>(relative.previous)->index == 2);
    Fixture named("\\g{test}");
    named.output.Register(named.first + 3, named.first + 7, 1);
    named.closed_groups = 1;
    assert(named.ParsePerl() && named.current == named.last);
    assert(static_cast<BackReference*>(named.previous)->index == 1);

    Fixture line("\\R!");
    line.read_one = &Compiler::ParsePerl;
    const char* original = line.first;
    assert(line.ParsePerl() && line.previous->type == kClose);
    assert(line.first == original && line.current == original + 2 && line.last == original + 3);

    const struct {
        const char* text;
        int error;
    } invalid[] = {
        { "\\p", 5 }, { "\\p{alpha", 5 }, { "\\P{missing}", 4 },
        { "\\g", 5 }, { "\\g{-", 5 }, { "\\g{2}", 6 }, { "\\g{1", 5 }
    };
    for (unsigned i = 0; i != sizeof(invalid) / sizeof(invalid[0]); ++i) {
        Fixture f(invalid[i].text);
        f.closed_groups = 1;
        f.output.flags = 0x40000;
        assert(!f.ParsePerl() && f.output.status == invalid[i].error && f.current == f.last);
    }
}

static void CheckEscapedCharacters() {
    const struct {
        const char* text;
        char expected;
        unsigned consumed;
    } valid[] = {
        { "a", '\a', 1 }, { "b", '\b', 1 }, { "e", 27, 1 }, { "f", '\f', 1 },
        { "n", '\n', 1 }, { "r", '\r', 1 }, { "t", '\t', 1 }, { "v", '\v', 1 },
        { "cA", 1, 2 }, { "c?", 31, 2 }, { "xF!", 15, 2 }, { "x414", 'A', 3 },
        { "xff", static_cast<char>(255), 3 }, { "x{7f}?", 127, 5 }, { "0!", 0, 1 },
        { "01012", 'A', 4 }, { "N{space}x", ' ', 8 }, { "*", '*', 1 }
    };
    for (unsigned i = 0; i != sizeof(valid) / sizeof(valid[0]); ++i) {
        Fixture f(valid[i].text);
        assert(f.EscapeChar() == valid[i].expected);
        assert(f.current == f.first + valid[i].consumed);
    }

    const struct {
        const char* text;
        int error;
    } invalid[] = {
        { "", 5 }, { "c", 5 }, { "x", 5 }, { "x{", 5 }, { "x?", 5 }, { "x{}", 10 },
        { "x{80}", 10 }, { "x{2", 10 }, { "1", 5 }, { "N", 5 }, { "N?", 5 },
        { "N{", 5 }, { "N{missing}", 3 }, { "N{ll}", 5 }
    };
    for (unsigned i = 0; i != sizeof(invalid) / sizeof(invalid[0]); ++i) {
        Fixture f(invalid[i].text);
        f.output.flags = 0x40000;
        assert(!f.EscapeChar() && f.output.status == invalid[i].error && f.current == f.last);
    }

    Fixture quoted("Qx.*\\E!");
    assert(quoted.ParseQuoted() && *quoted.current == '!');
    Literal* text = static_cast<Literal*>(quoted.previous);
    assert(text->length == 3 && !memcmp(text->Text(), "x.*", 3));
    Fixture rest("Qyz");
    assert(rest.ParseQuoted() && rest.current == rest.last);
    assert(static_cast<Literal*>(rest.previous)->length == 2);
    Fixture incomplete("Qx\\");
    incomplete.output.flags = 0x40000;
    assert(!incomplete.ParseQuoted() && incomplete.output.status == 5);

    Fixture reference("23");
    reference.closed_groups = 2;
    reference.output.flags = 0x100000;
    assert(reference.ParseBackReference() && *reference.current == '3');
    BackReference* group = static_cast<BackReference*>(reference.previous);
    assert(group->type == kBackReference && group->index == 2 && group->ignore_case);
    Fixture open("2");
    open.output.flags = 0x40000;
    assert(!open.ParseBackReference() && open.output.status == 6);
    Fixture octal("0101");
    assert(octal.ParseBackReference());
    assert(static_cast<Literal*>(octal.previous)->Text()[0] == 'A');
}

static void CheckExtensions() {
    Fixture names("(?<abc>x)(?'second'y)");
    names.Parse(names.first, names.last, 0x800000);
    assert(names.captures == 2 && names.closed_groups == 3);
    assert(names.output.Resolve(names.first + 3, names.first + 6) == 1);
    assert(names.output.Resolve(names.first + 12, names.first + 18) == 2);
    assert(names.output.capture_offsets[0] == CaptureOffsets(0, 8));
    assert(names.output.capture_offsets[1] == CaptureOffsets(9, 20));

    Fixture shared("(?|(a)|(b)(c))(d)");
    shared.Parse(shared.first, shared.last, 0);
    assert(shared.captures == 3 && shared.closed_groups == 7 && shared.capture_base == -1);

    Fixture look("(?<=ab)c");
    look.Parse(look.first, look.last, 0);
    assert(!look.captures);
    assert(static_cast<BackstepState*>(FindState(look, kBackstep))->count == 2);
    assert(static_cast<BackReference*>(Next(look.output.root))->index == -1);

    Fixture change("(?i:A)A");
    change.Parse(change.first, change.last, 0);
    Case* enable = static_cast<Case*>(FindState(change, kCase));
    assert(enable->ignore_case && static_cast<Literal*>(Next(enable))->Text()[0] == 'a');
    Case* restore = static_cast<Case*>(Next(Next(enable)));
    assert(restore->type == kCase && !restore->ignore_case && !change.ignore_case);

    Fixture modifier("(?i)A");
    modifier.Parse(modifier.first, modifier.last, 0);
    assert(static_cast<Literal*>(FindState(modifier, kLiteral))->Text()[0] == 'a');
    assert(!modifier.ignore_case && modifier.output.flags == 0);

    Fixture assertion("(?(?=a)a|b)");
    assertion.Parse(assertion.first, assertion.last, 0);
    Alternate* branch = static_cast<Alternate*>(FindState(assertion, kAlternate));
    assert(Next(branch)->type == kStart && branch->destination->type == kLiteral);
    assert(static_cast<BackReference*>(Next(branch))->index == -1);

    Fixture tagged("(?<abc>x)(?(<abc>)y|z)");
    tagged.Parse(tagged.first, tagged.last, 0);
    BackReference* check = static_cast<BackReference*>(FindState(tagged, kCondition));
    assert(tagged.output.Resolve(check->index) == 1);

    Fixture comment("(?#note)(?:a)");
    comment.Parse(comment.first, comment.last, 0);
    assert(!comment.captures && static_cast<Literal*>(FindState(comment, kLiteral))->Text()[0] == 'a');

    const char* calls[] = { "(?<tag>x)(?&tag)", "(?<tag>x)(?P>tag)", "(x)(?1)",
                            "(x)(?-1)", "(?+1)(x)", "(?R)" };
    for (unsigned i = 0; i != sizeof(calls) / sizeof(calls[0]); ++i) {
        Fixture recursive(calls[i]);
        recursive.Parse(recursive.first, recursive.last, 0);
        assert(recursive.output.has_recursion);
        Recursion* call = static_cast<Recursion*>(FindState(recursive, kRecurse));
        assert(call->start->type == kStart);
        assert(static_cast<BackReference*>(call->start)->index == (i == 5 ? 0 : 1));
    }

    const char* conditions[] = { "(x)(?(1)a|b)", "(?(R)a)", "(?(R1)a|b)", "(?(DEFINE)(x))" };
    int indices[] = { 1, 0, -2, 9999 };
    for (unsigned i = 0; i != sizeof(conditions) / sizeof(conditions[0]); ++i) {
        Fixture branch(conditions[i]);
        branch.Parse(branch.first, branch.last, 0);
        assert(static_cast<BackReference*>(FindState(branch, kCondition))->index == indices[i]);
    }

    const char* errors[] = { "(?", "(?)", "(?=)", "(?<=a+)b", "(?+0)", "(?<abc",
                             "(?(1)a|b|c)", "(?(DEFINE)a|b)" };
    int codes[] = { 13, 13, 17, 2, 6, 8, 2, 2 };
    for (unsigned i = 0; i != sizeof(errors) / sizeof(errors[0]); ++i) {
        Fixture invalid(errors[i]);
        invalid.Parse(invalid.first, invalid.last, 0x40000);
        assert(invalid.output.status == codes[i]);
    }
}

static void CheckOptions() {
    Fixture enable("smix:");
    enable.output.flags = 0x2400;
    unsigned flags = enable.ParseOptions();
    assert(flags == 0x101800 && *enable.current == ':');
    enable.SetFlags(flags);
    assert(enable.ignore_case && enable.output.flags == flags);

    Fixture disable("-ix)");
    disable.output.flags = flags;
    disable.SetFlags(disable.ParseOptions());
    assert(!disable.ignore_case && disable.output.flags == 0x1800);
    assert(*disable.current == 'x');

    Fixture broken("i-");
    broken.output.flags = 0x40000;
    assert(!broken.ParseOptions() && broken.output.status == 8);
}

static void CheckSyntax() {
    Fixture anchors("^.$");
    anchors.Parse(anchors.first, anchors.last, 0x400);
    State* start = reinterpret_cast<State*>(anchors.output.states.data);
    assert(start->type == kStart && Next(start)->type == kBufferStart);
    Dot* dot = static_cast<Dot*>(Next(Next(start)));
    assert(dot->type == kDot && dot->mask == 1 && Next(dot)->type == kBufferEnd);

    Fixture basic("^*+$");
    basic.Parse(basic.first, basic.last, 1);
    State* line = reinterpret_cast<State*>(basic.output.states.data);
    assert(line->type == kLineStart);
    Literal* pair = static_cast<Literal*>(Next(line));
    assert(pair->type == kLiteral && pair->length == 2 && !memcmp(pair->Text(), "*+", 2));
    assert(Next(pair)->type == kLineEnd);

    Fixture mixed("x # skip\ny# end");
    mixed.Parse(mixed.first, mixed.last, 0x800);
    Literal* words = static_cast<Literal*>(Next(mixed.output.root));
    assert(words->length == 2 && !memcmp(words->Text(), "xy", 2));
    Fixture alternate("a\nb");
    alternate.Parse(alternate.first, alternate.last, 0x20001);
    assert(reinterpret_cast<State*>(alternate.output.states.data)->type == kAlternate);
    assert(alternate.jumps.empty());

    Fixture masks("..");
    masks.output.flags = 0x1000;
    assert(masks.ParseDot() && static_cast<Dot*>(masks.previous)->mask == 2);
    masks.output.flags = 0x3000;
    assert(masks.ParseDot() && !static_cast<Dot*>(masks.previous)->mask);
}

static void CheckQuantifiers() {
    Fixture letters("ab{ 2 , 4 }?");
    letters.Parse(letters.first, letters.last, 0);
    Literal* prefix = static_cast<Literal*>(Next(reinterpret_cast<State*>(letters.output.states.data)));
    assert(prefix->length == 1 && *prefix->Text() == 'a');
    Loop* range = static_cast<Loop*>(Next(prefix));
    assert(range->type == kRepeatLiteral && range->minimum == 2 && range->maximum == 4);
    assert(!range->leading && !range->greedy);
    Literal* body = static_cast<Literal*>(Next(range));
    assert(body->length == 1 && *body->Text() == 'b');
    Jump* back = static_cast<Jump*>(Next(body));
    assert(back->type == kJump && back->destination == range);
    assert(range->destination->type == kAccept && !Next(range->destination));

    Fixture open("x{3,}");
    open.Parse(open.first, open.last, 0);
    Loop* unbounded = static_cast<Loop*>(Next(reinterpret_cast<State*>(open.output.states.data)));
    assert(unbounded->minimum == 3 && unbounded->maximum == ~0u && unbounded->greedy);

    Fixture basic("7\\}");
    basic.AppendLiteral('x');
    assert(basic.ParseInterval(true));
    Loop* exact = reinterpret_cast<Loop*>(basic.output.states.data);
    assert(exact->minimum == 7 && exact->maximum == 7 && basic.current == basic.last);

    Fixture possessive("x++");
    possessive.Parse(possessive.first, possessive.last, 0);
    BackReference* group = static_cast<BackReference*>(
        Next(reinterpret_cast<State*>(possessive.output.states.data)));
    assert(group->type == kStart && group->index == -3);
    assert(Next(group)->type == kJump && Next(Next(group))->type == kRepeatLiteral);
    State* close = static_cast<Jump*>(Next(group))->destination;
    assert(close->type == kClose && static_cast<BackReference*>(close)->index == -3);
    assert(Next(close)->type == kAccept);

    const struct { const char* text; int status; } errors[] = {
        { "*", 13 }, { "?x", 13 }, { "^+", 13 }, { "x{", 9 }, { "x{1", 9 },
        { "x{3,", 9 }, { "x{}", 10 }, { "x{2,1}", 10 }, { "x{2x}", 10 }, { "}", 9 }
    };
    for (unsigned i = 0; i != sizeof(errors) / sizeof(errors[0]); ++i) {
        Fixture invalid(errors[i].text);
        invalid.Parse(invalid.first, invalid.last, 0x40000);
        assert(invalid.output.status == errors[i].status);
        assert(invalid.current == invalid.last && !invalid.output.source);
    }
}

static void CheckFinalization() {
    Fixture prefix("x?y");
    prefix.Parse(prefix.first, prefix.last, 0);
    Loop* loop = static_cast<Loop*>(Next(prefix.output.root));
    assert(loop->type == kRepeatLiteral && loop->leading && loop->id == 0);
    assert(prefix.loop_count == 1 && !prefix.output.has_recursion);
    assert((loop->map['x'] & 3) == 1 && (loop->map['y'] & 3) == 2);
    assert((prefix.output.start_map['x'] & 3) == 3);
    assert((prefix.output.start_map['y'] & 3) == 3);
    assert(!prefix.output.start_map['z'] && !prefix.output.nullable);

    Fixture optional("a|");
    optional.Parse(optional.first, optional.last, 0);
    assert(optional.output.nullable == 3 && !optional.output.restart);

    Fixture line("^x");
    line.Parse(line.first, line.last, 0);
    assert(line.output.restart == 2 && line.output.start_map['x'] == 3);

    Fixture buffer("^x");
    buffer.Parse(buffer.first, buffer.last, 0x400);
    assert(buffer.output.restart == 3 && buffer.output.start_map['x'] == 3);

    std::string large(800, 'q');
    Fixture expanded(large.c_str());
    expanded.Parse(expanded.first, expanded.last, 0);
    assert(expanded.output.length == 800 && !strcmp(expanded.output.source, large.c_str()));
    assert(expanded.output.root == reinterpret_cast<State*>(expanded.output.states.data));
    assert(expanded.output.states.end - expanded.output.states.data == 2048);
}

struct PackedSet {
    LongSet set;
    char members[256];
};

static void CheckConsumption(const Fixture& compiler, const PackedSet& record,
                             const std::string& text, unsigned count, bool fold = false) {
    const char* first = text.c_str();
    assert(TestLongSet(first, first + text.size(), &record.set,
                       &compiler.output, fold) == first + count);
    assert(TestLongSet(text.begin(), text.end(), &record.set,
                       &compiler.output, fold) == text.begin() + count);
}

static void CheckLongSets() {
    Fixture compiler;
    PackedSet record = {};
    LongSet& set = record.set;
    set.type = kLongSet;
    set.singles = 2;
    memcpy(record.members, "ab\0d", 5);
    CheckConsumption(compiler, record, "", 0);
    CheckConsumption(compiler, record, "abc", 2);
    CheckConsumption(compiler, record, "a", 0);
    CheckConsumption(compiler, record, "dx", 1);
    CheckConsumption(compiler, record, "Ab", 0);
    CheckConsumption(compiler, record, "Ab", 2, true);
    set.negated = true;
    CheckConsumption(compiler, record, "ab", 0);
    CheckConsumption(compiler, record, "q", 1);
    set.negated = false;
    memcpy(record.members, "\0\0d", 4);
    CheckConsumption(compiler, record, std::string(1, '\0'), 1);
    CheckConsumption(compiler, record, "d", 1);

    set.singles = 0;
    set.ranges = 2;
    memcpy(record.members, "a\0c\0g\0i", 8);
    CheckConsumption(compiler, record, "a", 1);
    CheckConsumption(compiler, record, "c", 1);
    CheckConsumption(compiler, record, "e", 0);
    CheckConsumption(compiler, record, "h", 1);
    CheckConsumption(compiler, record, "j", 0);

    set.ranges = 1;
    compiler.output.flags = 0x200000;
    const char lower[] = "a";
    const char upper[] = "c";
    std::string keys = compiler.alphabet.Transform(lower, lower + 1);
    keys += '\0';
    keys += compiler.alphabet.Transform(upper, upper + 1);
    assert(keys.size() < sizeof record.members);
    memcpy(record.members, keys.c_str(), keys.size() + 1);
    CheckConsumption(compiler, record, "b", 1);
    CheckConsumption(compiler, record, "z", 0);

    set.ranges = 0;
    set.equivalents = 1;
    keys = compiler.alphabet.TransformPrimary(lower, lower + 1);
    assert(keys.size() < sizeof record.members);
    memcpy(record.members, keys.c_str(), keys.size() + 1);
    CheckConsumption(compiler, record, "A", 1);
    CheckConsumption(compiler, record, "z", 0);

    set.equivalents = 0;
    set.classes = 0x100;
    CheckConsumption(compiler, record, "x", 1);
    CheckConsumption(compiler, record, "q", 0);
    set.classes = 0;
    set.exclusions = 0x100;
    CheckConsumption(compiler, record, "x", 0);
    CheckConsumption(compiler, record, "q", 1);
}

static void CheckMaps() {
    Fixture compiler;
    unsigned char map[256] = {};
    unsigned nullable = 0;
    PackedSet record = {};
    LongSet& set = record.set;
    set.type = kLongSet;
    set.singles = 1;
    record.members[0] = 'q';
    set.single_character = true;
    compiler.BuildStartMap(&set, map, &nullable, 1);
    assert(map[0] == 4 && map['q'] == 1 && !map['p'] && !nullable);
    compiler.FillMap(map, 2);
    assert(map[0] == 6 && map['q'] == 3 && map['p'] == 2);

    State word;
    word.type = kWordStart;
    State accept;
    accept.type = kAccept;
    accept.successor = NULL;
    word.successor = &accept;
    memset(map, 0, sizeof map);
    compiler.BuildStartMap(&word, map, &nullable, 1);
    assert(map['x'] == 1 && map['_'] == 1 && !map[' '] && nullable == 1);

    Loop loop;
    loop.type = kLoop;
    loop.id = 63;
    compiler.visited = 0;
    assert(!compiler.Seen(&loop));
    compiler.Visit(&loop);
    assert(compiler.Seen(&loop));
    // VC8's 64-bit left shift helper returns zero at the word width.
    loop.id = 64;
    compiler.Visit(&loop);
    assert(!compiler.Seen(&loop));
    loop.id = 65;
    assert(compiler.Seen(&loop));

    memset(map, 0, sizeof map);
    nullable = 0;
    word.type = kWordEnd;
    compiler.BuildStartMap(&word, map, &nullable, 2);
    assert(!map['x'] && !map['_'] && map[' '] == 2 && nullable == 2);

    memset(map, 0, sizeof map);
    nullable = 0;
    word.type = kLineEnd;
    compiler.BuildStartMap(&word, map, &nullable, 1);
    assert(map['\n'] && map['\r'] && map['\f'] && map[0x85] && !map['x']);
    assert(nullable == 1);

    SmallSet small;
    memset(small.members, 0, sizeof small.members);
    small.type = kSet;
    small.members['a'] = 1;
    Case change;
    change.type = kCase;
    change.ignore_case = true;
    change.successor = &small;
    memset(map, 0, sizeof map);
    compiler.BuildStartMap(&change, map, NULL, 3);
    assert(map['A'] == 3 && map['a'] == 3 && !map['b'] && !compiler.ignore_case);
}

static void CheckLookbehindWidth() {
    Fixture compiler;
    BackReference close;
    close.type = kClose;
    close.index = -1;
    close.successor = NULL;
    Jump repeat;
    repeat.type = kJump;
    repeat.successor = &close;
    State atom;
    atom.type = kDot;
    atom.successor = &repeat;
    Loop loop;
    loop.type = kLoop;
    loop.successor = &atom;
    loop.destination = &close;
    loop.minimum = loop.maximum = 3;
    repeat.destination = &loop;
    assert(compiler.FixedWidth(&loop) == 3 && loop.type == kRepeatDot);
    loop.minimum = 2;
    assert(compiler.FixedWidth(&loop) == -1);

    LongSet set;
    set.type = kLongSet;
    set.successor = &close;
    set.single_character = true;
    assert(compiler.FixedWidth(&set) == 1);
    set.single_character = false;
    assert(compiler.FixedWidth(&set) == -1);
}

static void CheckRecursion() {
    Fixture compiler;
    BackReference open;
    Recursion call;
    open.type = kStart;
    open.index = 1;
    open.successor = &call;
    call.type = kRecurse;
    call.index = 1;
    call.successor = NULL;
    compiler.ResolveRecursion(&open);
    assert(call.start == &open);

    NamedGroup group = { 1, 10001 };
    compiler.output.groups.push_back(group);
    call.index = 10001;
    compiler.ResolveRecursion(&open);
    assert(call.start == &open);

    call.index = 7;
    compiler.output.flags = 0x40000;
    compiler.output.source = "x";
    compiler.output.length = 1;
    compiler.ResolveRecursion(&open);
    assert(compiler.output.status == 2 && !compiler.output.source && !compiler.output.length);

    BackReference condition;
    condition.type = kCondition;
    condition.index = -10003;
    condition.successor = NULL;
    compiler.output.status = compiler.output.flags = 0;
    try {
        compiler.ResolveRecursion(&condition);
        assert(false);
    } catch (const boost::regex_error& error) {
        assert(error.code == 2 && !error.position && compiler.output.status == 2);
    }
}

static void CheckClosingAlternates() {
    Fixture compiler("a|b|c");
    compiler.AppendLiteral(*compiler.current++);
    assert(compiler.AddAlternate());
    long outer = compiler.jumps.back();
    compiler.AppendLiteral(*compiler.current++);
    assert(compiler.AddAlternate());
    long inner = compiler.jumps.back();
    compiler.AppendLiteral(*compiler.current++);
    assert(compiler.CloseAlternates(outer));
    assert(compiler.jumps.size() == 1 && compiler.jumps.back() == outer);

    StateBuffer& states = compiler.output.states;
    assert(!(states.Size() & 3));
    assert(reinterpret_cast<Jump*>(states.data + inner)->target == states.Size() - inner);
    assert(compiler.CloseAlternates(-1) && compiler.jumps.empty());
    assert(reinterpret_cast<Jump*>(states.data + outer)->target == states.Size() - outer);

    Fixture missing("a|");
    missing.output.flags = 0x40001;
    missing.AppendLiteral(*missing.current++);
    assert(missing.AddAlternate());
    assert(!missing.CloseAlternates(-1));
    assert(missing.output.status == 17 && missing.jumps.size() == 1);
}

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
    output.Register(port, port + 4, 3);
    output.Register(host, host + 4, 7);
    output.Register(port, port, 1);
    output.Register(high, high + 1, 2);
    assert(output.Resolve(host, host + 4) == 7);
    output.Register(host, host + 4, 4);
    assert(output.groups.size() == 5);
    for (unsigned i = 0; i != 5; ++i) {
        assert(output.groups[i].index == entries[i].index);
        assert(output.groups[i].key == entries[i].key);
    }
    assert(output.Resolve(port, port) == 1);
    assert(output.Resolve(high, high + 1) == 2);
    assert(GroupKey(host, host + 4) == 1213648040);
    assert(output.Resolve(host, host + 4) == 4);
    assert(output.Resolve(1213648040) == 4);
    assert(output.Resolve(port, port + 4) == 3);
    assert(output.Resolve(1213648039) == -1);
    assert(output.Resolve(-1) == -1);
}

int main() {
    CheckCharacterClasses();
    CheckParser();
    CheckGroups();
    CheckOptions();
    CheckCollatingNames();
    CheckSortKeys();
    CheckSetSyntax();
    CheckEscapedCharacters();
    CheckEscapeSyntax();
    CheckExtensions();
    CheckSyntax();
    CheckQuantifiers();
    CheckFinalization();
    CheckLongSets();
    CheckMaps();
    CheckLookbehindWidth();
    CheckRecursion();
    CheckClosingAlternates();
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
