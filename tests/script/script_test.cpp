#include "input/opening_script.h"
#include "script/script_commands.h"
#include "io/text_resource.h"
#include <assert.h>

// Provide a writable copy because both splitting stages use strtok_s.
static const char* source;

bool __fastcall TextResource::Load(const char* path) {
    assert(!strcmp(path, "fixture"));
    if (!source) {
        return false;
    }
    size = static_cast<unsigned>(strlen(source));
    text = new char[size + 1];
    memcpy(text, source, size + 1);
    return true;
}

static int alive;

struct Message : CCommandBase {
    Message() { ++alive; }
    virtual ~Message() { --alive; }
    virtual void Read(char* line) { value = line; }

    std::string value;
};

template<class Command>
static Command* Next(CScript& script, int id) {
    CCommandBase* raw = script.Next();
    assert(raw && raw->id == id);
    Command* command = dynamic_cast<Command*>(raw);
    assert(command);
    return command;
}

static void TestRegistry() {
    CScript script;
    script.Register<Message>(1, "show");
    source = "ignored:line\nunknown\r\nshow:initial";
    assert(script.Load("fixture") && alive == 1);
    assert(Next<Message>(script, 1)->value == "initial");
    assert(!script.Next());

    script.Register<CCommand0>(2, "");
    script.Register<Message>(3, "");
    source = "# comment\n\rshow :leading space\r\n\r\nplain\runknown:a,b\nshow:x:y";
    assert(script.Load("fixture") && alive == 4);
    assert(Next<Message>(script, 1)->value == "leading space");
    source = NULL;
    assert(!script.Load("fixture") && alive == 4);
    assert(Next<Message>(script, 3)->value == "plain");
    assert(Next<Message>(script, 3)->value == "unknown:a,b");
    assert(Next<Message>(script, 1)->value == "x:y");
    assert(!script.Next() && !script.Next());

    // A space terminates the name early. A tab remains part of the name.
    // Exercise empty arguments and a prefix longer than the string's inline buffer.
    source = "show ignored:value\nshow:\nshow\t:x\n:no-name\nvery-long-unregistered-name:rest";
    assert(script.Load("fixture") && alive == 5);
    assert(Next<Message>(script, 1)->value == "value");
    assert(Next<Message>(script, 1)->value.empty());
    assert(Next<Message>(script, 3)->value == "show\t:x");
    assert(Next<Message>(script, 3)->value == ":no-name");
    assert(Next<Message>(script, 3)->value == "very-long-unregistered-name:rest");
    assert(!script.Next());

    source = "show:replacement";
    assert(script.Load("fixture") && alive == 1);
    script.Clear();
    assert(!alive && !script.fallback && script.factories.empty() && script.commands.empty());
    assert(script.Load("fixture") && !script.Next());
    script.Register<Message>(4, "");
    assert(script.Load("fixture") && alive == 1);
}

static void TestLongSequence() {
    CScript script;
    script.Register<Message>(1, "long-registered-name");
    script.Register<Message>(2, "alpha");
    script.Register<Message>(3, "zeta");
    script.Register<Message>(4, "");

    // Force several deque map expansions while looking up both ends of the tree.
    std::string lines;
    for (int i = 0; i < 32; ++i) {
        lines += "zeta:z\nlong-registered-name :text:more\r\nalpha:a\nother:x\n";
    }
    source = lines.c_str();
    assert(script.Load("fixture") && alive == 128);
    for (int i = 0; i < 32; ++i) {
        assert(Next<Message>(script, 3)->value == "z");
        assert(Next<Message>(script, 1)->value == "text:more");
        assert(Next<Message>(script, 2)->value == "a");
        assert(Next<Message>(script, 4)->value == "other:x");
    }
    assert(!script.Next());
    source = "alpha:after";
    assert(script.Load("fixture") && alive == 1);
    assert(Next<Message>(script, 2)->value == "after");
    assert(!script.Next());
}

// The script registry is independent of the layer renderer.
OpeningScript::OpeningScript() {}
OpeningScript::~OpeningScript() {}
OpeningLayer::~OpeningLayer() { assert(textures.empty()); }

static void TestCommands() {
    typedef TCommand1<std::string> Text;
    typedef TCommand2<int, int> Pair;
    typedef TCommand5<int, std::string, int, int, int> Image;
    typedef TCommand6<int, int, int, int, int, int> Rectangle;
    typedef TCommand5<int, float, float, float, int> Motion;
    typedef TCommand5<int, float, float, int, int> Color;

    OpeningScript opening;
    opening.Initialize();
    CScript& script = opening.script;
    assert(script.factories.size() == 19 && !script.fallback);
    source = "bpm:120,4\npic:7,panel,5,6,1\nrect:7,1,2,3,4,5\nx:7,-0.5,1,0.25,3\r\n"
             "unrecognized\nalpha:7,1.5,-2.25,4,5\nbgm:\nnotify:8\nend:9";
    assert(script.Load("fixture"));
    Pair* pair = Next<Pair>(script, 0);
    assert(pair->arg1 == 120 && pair->arg2 == 4);
    Image* image = Next<Image>(script, 1);
    assert(image->arg1 == 7 && image->arg2 == "panel");
    assert(image->arg3 == 5 && image->arg4 == 6 && image->arg5 == 1);
    Rectangle* rectangle = Next<Rectangle>(script, 2);
    assert(rectangle->arg1 == 7 && rectangle->arg2 == 1 && rectangle->arg3 == 2);
    assert(rectangle->arg4 == 3 && rectangle->arg5 == 4 && rectangle->arg6 == 5);
    Motion* motion = Next<Motion>(script, 5);
    assert(motion->arg1 == 7 && motion->arg2 == -0.5f && motion->arg3 == 1.0f);
    assert(motion->arg4 == 0.25f && motion->arg5 == 3);
    Color* color = Next<Color>(script, 12);
    assert(color->arg1 == 7 && color->arg2 == 1.5f && color->arg3 == -2.25f);
    assert(color->arg4 == 4 && color->arg5 == 5);
    assert(Next<Text>(script, 3)->arg1.empty());
    assert(Next<TCommand1<int> >(script, 17)->arg1 == 8);
    assert(Next<TCommand1<int> >(script, 18)->arg1 == 9);
    assert(!script.Next());
}

int main() {
    TestRegistry();
    assert(!alive);
    TestLongSequence();
    assert(!alive);
    TestCommands();
    return 0;
}
