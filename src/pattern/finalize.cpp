#include "pattern/compiler.h"

#include <algorithm>
#include <string.h>

namespace pattern {

void Compiler::Finalize(const char* start, const char* end) {
    Append(kAccept, sizeof(State));
    program->length = end - start;
    char* text = program->states.Append(end - start + 1);
    program->source = text;
    std::copy(start, end, text);
    text[end - start] = 0;
    program->status = 0;
    program->root = reinterpret_cast<State*>(program->states.data);
    ResolveOffsets(program->root);
    if (has_recursion) {
        program->has_recursion = true;
        ResolveRecursion(program->root);
    } else {
        program->has_recursion = false;
    }
    Optimize(program->root);
    memset(program->start_map, 0, sizeof(program->start_map));
    program->nullable = 0;
    visited = 0;
    BuildStartMap(program->root, program->start_map, &program->nullable, 3);
    Program& output = *program;
    output.restart = Restart(output.root);
    MarkLeading(program->root);
}

}
