#include "pattern/compiler.h"

namespace pattern {

bool Compiler::Repeat(unsigned minimum, unsigned maximum) {
    bool greedy = true;
    bool possessive = false;
    if (current != last && (!(program->flags & 0x203) ||
            (program->flags & 0x1003) == 0x1001)) {
        if (SyntaxOf(*current) == kQuestion) {
            greedy = false;
            ++current;
        }
        // The terminating zero remains readable after a lazy suffix.
        if (0 == (program->flags & 3) && SyntaxOf(*current) == kPlus) {
            possessive = true;
            ++current;
        }
    }

    unsigned offset;
    if (!previous) {
        Fail(13, current - first);
        return false;
    }
    if (previous->type == kClose) {
        offset = group_offset;
    } else if (previous->type == kLiteral && static_cast<Literal*>(previous)->length > 1) {
        // A quantifier applies only to the last character of a literal run.
        Literal* text = static_cast<Literal*>(previous);
        char final = text->Text()[text->length - 1];
        --text->length;
        Literal* atom = static_cast<Literal*>(Append(kLiteral, sizeof(Literal) + 1));
        atom->length = 1;
        atom->Text()[0] = final;
        offset = reinterpret_cast<char*>(previous) - program->states.data;
    } else {
        switch (previous->type) {
        case kStart:
        case kLineStart:
        case kLineEnd:
        case kBoundary:
        case kInsideWord:
        case kWordStart:
        case kWordEnd:
        case kBufferStart:
        case kBufferEnd:
        case kJump:
        case kAlternate:
        case kSoftEnd:
        case kRestart:
        case kBackstep:
            Fail(13, current - first);
            return false;
        default:
            offset = reinterpret_cast<char*>(previous) - program->states.data;
        }
    }

    Loop* loop = static_cast<Loop*>(Insert(offset, kLoop, sizeof(Loop)));
    loop->minimum = minimum;
    loop->maximum = maximum;
    loop->greedy = greedy;
    loop->leading = false;
    unsigned pos = reinterpret_cast<char*>(loop) - program->states.data;
    Jump* back = static_cast<Jump*>(Append(kJump, sizeof(Jump)));
    back->target = program->states.data - reinterpret_cast<char*>(back) + pos;
    program->states.Align();
    reinterpret_cast<Loop*>(program->states.data + pos)->target = program->states.Size() - pos;

    if (possessive) {
        // Group -3 makes the matcher run this loop independently.
        BackReference* open = static_cast<BackReference*>(Insert(offset, kStart, sizeof(BackReference)));
        open->index = -3;
        open->ignore_case = (program->flags & 0x100000) != 0;
        offset += sizeof(BackReference);
        Jump* end = static_cast<Jump*>(Insert(offset, kJump, sizeof(Jump)));
        program->states.Align();
        end->target = program->states.data + program->states.Size()
                    - reinterpret_cast<char*>(end);
        BackReference* close = static_cast<BackReference*>(Append(kClose, sizeof(BackReference)));
        close->index = -3;
        close->ignore_case = (program->flags & 0x100000) != 0;
    }
    return true;
}

}

using namespace pattern;

int Traits::Read(const char*& first, const char* last, int radix) const {
    return ReadInteger(first, last, radix, *this);
}

namespace pattern {

bool Compiler::ParseInterval(bool escaped) {
    SkipSpaces();
    if (current == last) {
        Fail(9, current - first);
        return false;
    }
    int count = traits->Read(current, last, 10);
    SkipSpaces();
    if (count < 0) {
        Fail(10, current - first);
        return false;
    }
    if (current == last) {
        Fail(9, current - first);
        return false;
    }
    unsigned minimum = count;
    unsigned maximum;
    if (SyntaxOf(*current) == kComma) {
        ++current;
        SkipSpaces();
        if (current == last) {
            Fail(9, current - first);
            return false;
        }
        count = traits->Read(current, last, 10);
        maximum = count < 0 ? ~0u : count;
    } else {
        maximum = minimum;
    }
    SkipSpaces();
    if (current == last) {
        Fail(9, current - first);
        return false;
    }
    if (escaped) {
        if (SyntaxOf(*current) != kEscape) {
            Fail(10, current - first);
            return false;
        }
        ++current;
        if (current == last) {
            Fail(9, current - first);
            return false;
        }
    }
    if (SyntaxOf(*current) != kCloseBrace) {
        Fail(10, current - first);
        return false;
    }
    ++current;
    if (minimum <= maximum) {
        return Repeat(minimum, maximum);
    }
    Fail(10, current - first);
    return false;
}

}
