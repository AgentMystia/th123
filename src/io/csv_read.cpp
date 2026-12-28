#include "io/csv.h"

#include <stdlib.h>

int Csv::ReadInt() {
    if (row == rows.end()) {
        return 0;
    }
    if (field == row->end()) {
        return 0;
    }

    Row::iterator current = field;
    ++field;
    return atoi(current->c_str());
}

void Csv::ReadString(std::string& result) {
    if (row == rows.end()) {
        result = "";
    } else if (field == row->end()) {
        result = "";
    } else {
        Row::iterator current = field;
        ++field;
        result = *current;
    }
}
