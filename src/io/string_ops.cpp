#include <string>

// VC8 lays out the two catch blocks for string growth under whole-program
// optimization. Keep the ordinary constructors and accessors here so other
// modules can still call their public entry points.
extern template void std::string::_Copy(size_t, size_t);

template char* std::_Allocate(size_t, char*);
template std::basic_string<char>::basic_string();
template std::basic_string<char>::basic_string(const char*);
template std::basic_string<char>::~basic_string();
template const char* std::string::c_str() const;
template std::string& std::string::assign(const std::string&, size_t, size_t);
