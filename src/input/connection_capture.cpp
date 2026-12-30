#include "input/connection_pattern.h"
#include <iterator>

template __declspec(noinline) const pattern::Capture&
    std::vector<pattern::Capture>::operator[](size_t) const;

namespace pattern {

std::string Capture::Text() const {
    std::string text;
    text.reserve(std::distance(first, last));
    for (std::string::const_iterator i = first; i != last; ++i) {
        text += *i;
    }
    return text;
}

int Matches::Length(int index) const {
    index += 2;
    if (index < int(captures.size()) && index > 0) {
        const Capture& capture = captures[index];
        return std::distance(capture.first, capture.last);
    }
    return 0;
}

std::string Matches::Text(int index) const {
    // The full match is capture zero. Index -1 denotes the prefix.
    index += 2;
    std::string text;
    if (index < int(captures.size()) && index > 0) {
        const Capture& capture = captures[index];
        if (capture.matched) {
            text = capture.Text();
        }
    }
    return text;
}

}

typedef std::vector<pattern::Capture> Captures;
template Captures::size_type Captures::size() const;
template bool Captures::_Buy(Captures::size_type);
template pattern::Capture& Captures::iterator::operator*() const;
