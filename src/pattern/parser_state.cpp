#include "pattern/compiler.h"

namespace pattern {

// The lookup routine takes half-open ranges, including for the single-letter classes.
extern __declspec(selectany) const char word_class[]  = { 'w' };
extern __declspec(selectany) const char space_class[] = { 's' };
extern __declspec(selectany) const char lower_class[] = { 'l', 'o', 'w', 'e', 'r' };
extern __declspec(selectany) const char upper_class[] = { 'u', 'p', 'p', 'e', 'r' };
extern __declspec(selectany) const char alpha_class[] = { 'a', 'l', 'p', 'h', 'a' };

CompilerState::CompilerState(Program& output)
    : program(&output), traits(output.characters.object), previous(NULL),
      loop_count(0), has_back_reference(false), closed_groups(0), has_recursion(false) {
    output.states.position = output.states.data;
    program->status = 0;
    word_mask = traits->tables->LookupClass(word_class, word_class + sizeof(word_class));
    space_mask = traits->tables->LookupClass(space_class, space_class + sizeof(space_class));
    lower_mask = traits->tables->LookupClass(lower_class, lower_class + sizeof(lower_class));
    upper_mask = traits->tables->LookupClass(upper_class, upper_class + sizeof(upper_class));
    alpha_mask = traits->tables->LookupClass(alpha_class, alpha_class + sizeof(alpha_class));
    program->word_class = word_mask;
}

}
