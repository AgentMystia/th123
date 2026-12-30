#pragma once

// The library RTTI identifies the narrow-character Win32 instantiations.
// Only these specializations are used by the connection dialog.
namespace boost {

namespace detail {
class sp_counted_base;
}

template <class Char> class w32_regex_traits;
template <class Char, class Implementation> struct regex_traits;
template <class Traits> struct regex_traits_wrapper;

namespace re_detail {
template <class Char> class w32_regex_traits_implementation;
template <class Char> class named_subexpressions_base;
template <class Char> class named_subexpressions;
template <class Char, class Traits> struct regex_data;
template <class Char, class Traits> class basic_regex_implementation;
}

}

namespace pattern {

typedef boost::detail::sp_counted_base ControlBlock;
typedef boost::regex_traits<char, boost::w32_regex_traits<char> > NativeTraits;
typedef boost::regex_traits_wrapper<NativeTraits> Traits;
typedef boost::re_detail::w32_regex_traits_implementation<char> CharacterTables;
typedef boost::re_detail::named_subexpressions_base<char> NamedGroupsBase;
typedef boost::re_detail::named_subexpressions<char> NamedGroups;
typedef boost::re_detail::regex_data<char, NativeTraits> Program;
typedef boost::re_detail::basic_regex_implementation<char, NativeTraits> CompiledProgram;

}
