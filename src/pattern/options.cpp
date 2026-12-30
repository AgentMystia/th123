#include "pattern/compiler.h"

namespace pattern {

unsigned Compiler::ParseOptions() {
    unsigned flags = program->flags;
    bool more = true;
    do {
        switch (*current) {
        case 's':
            flags &= ~0x2000u;
            flags |= 0x1000;
            break;
        case 'm':
            flags &= ~0x400u;
            break;
        case 'i':
            flags |= 0x100000;
            break;
        case 'x':
            flags |= 0x800;
            break;
        default:
            more = false;
            break;
        }
        if (more && ++current == last) {
            Fail(8, current - first);
            return 0;
        }
    } while (more);

    // The original reader consumes at most one switch after the minus.
    if (*current == '-') {
        if (++current == last) {
            Fail(8, current - first);
            return 0;
        }
        switch (*current) {
        case 's':
            flags &= ~0x1000u;
            flags |= 0x2000;
            break;
        case 'm':
            flags |= 0x400;
            break;
        case 'i':
            flags &= ~0x100000u;
            break;
        case 'x':
            flags &= ~0x800u;
            break;
        default:
            return flags;
        }
        if (++current == last) {
            Fail(8, current - first);
            return 0;
        }
    }
    return flags;
}

}
