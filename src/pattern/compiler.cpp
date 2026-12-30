#include "pattern/compiler.h"

namespace pattern {

State* Compiler::Append(StateType type, unsigned size) {
    if (type == kBackReference) {
        has_back_reference = true;
    }
    Link();
    previous = reinterpret_cast<State*>(program->states.Append(size));
    previous->next = 0;
    previous->type = type;
    return previous;
}

State* Compiler::Insert(unsigned offset, StateType type, unsigned size) {
    Link();
    unsigned moved = reinterpret_cast<char*>(previous) - program->states.data + size;
    State* result = reinterpret_cast<State*>(program->states.Insert(offset, size));
    result->next = size;
    result->type = type;
    previous = reinterpret_cast<State*>(program->states.data + moved);
    return result;
}

void Compiler::AppendLiteral(char ch) {
    if (previous && previous->type == kLiteral) {
        long offset = reinterpret_cast<char*>(previous) - program->states.data;
        program->states.Append(1);
        Literal* literal = reinterpret_cast<Literal*>(program->states.data + offset);
        previous = literal;
        char* text = literal->Text();
        text[literal->length] = traits->Translate(ch, ignore_case);
        ++literal->length;
    } else {
        Literal* literal = static_cast<Literal*>(Append(kLiteral, sizeof(Literal) + 1));
        literal->length = 1;
        literal->Text()[0] = traits->Translate(ch, ignore_case);
    }
}

bool Compiler::AddAlternate() {
    if ((!previous || previous->type == kStart) &&
            ((program->flags & 3) || (program->flags & 0x1000000))) {
        Fail(17, current - first);
        return false;
    }
    if (max_captures < captures) {
        max_captures = captures;
    }
    if (capture_base >= 0) {
        captures = capture_base;
    }
    ++current;
    // Inserting the split may reallocate the buffer. Save both addresses first.
    unsigned jump = reinterpret_cast<unsigned>(Append(kJump, sizeof(Jump)));
    unsigned original = reinterpret_cast<unsigned>(program->states.data);
    Alternate* split = static_cast<Alternate*>(Insert(branch, kAlternate, sizeof(Alternate)));
    unsigned offset = jump - original + sizeof(Alternate);
    program->states.Align();
    split->target = program->states.data + program->states.Size()
                  - reinterpret_cast<char*>(split);
    branch = program->states.Size();
    if (restore_case) {
        static_cast<Case*>(Append(kCase, sizeof(Case)))->ignore_case = ignore_case;
    }
    jumps.push_back(offset);
    return true;
}

int Traits::Value(char ch, int radix) const {
    int value = ch > 'f' ? -1 : ch >= 'a' ? ch - 'a' + 10 :
                ch > 'F' ? -1 : ch >= 'A' ? ch - 'A' + 10 :
                ch > '9' ? -1 : ch >= '0' ? ch - '0' : -1;
    return value < radix ? value : -1;
}

int ReadInteger(const char*& first, const char* last, int radix, const Traits& traits) {
    // The caller supplies a readable sentinel at last.
    int digit = traits.Value(*first, radix);
    if (first == last || digit < 0 || digit >= radix) {
        return -1;
    }
    int value = 0;
    while (first != last) {
        digit = traits.Value(*first, radix);
        if (digit < 0) {
            break;
        }
        value *= radix;
        value += digit;
        ++first;
    }
    return value;
}

int Traits::Read(const char*& first, const char* last, int radix) const {
    return ReadInteger(first, last, radix, *this);
}

}
