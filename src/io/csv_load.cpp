#include <new>
#include "io/csv.h"
#include "io/text_resource.h"

bool Csv::Load(const char* path) {
    TextResource file;
    if (!file.Open(path))
        return false;
    Parse(file.text);
    Reset();
    return true;
}

void Csv::Reset() {
    row = rows.begin();
    if (row != rows.end())
        field = row->begin();
}

// VC8 emits the checked iterator dereference separately only when
// advancing rows. Keep this boundary local to the table cursor.
static __declspec(noinline) Csv::Row& CurrentRow(Csv::Table::iterator& row) {
    return *row;
}

bool Csv::NextRow() {
    if (row == rows.end())
        return false;
    ++row;
    if (row == rows.end())
        return false;
    field = CurrentRow(row).begin();
    return true;
}
