#pragma once

#include "layout.h"

#include <deque>
#include <string>

// Two independent cursors. Reading past the end of a row does not advance it.
struct Csv {
    typedef std::deque<std::string> Row;
    typedef std::deque<Row> Table;

    bool Load(const char* path);
    int ReadInt();
    void ReadString(std::string& result);
    bool NextRow();

    Table rows;
    Table::iterator row;
    Row::iterator field;
    bool comment;
    bool quoted;

private:
    static Row& CurrentRow(Table::iterator& row);
    void Parse(const char* text);
    void Reset();
};

TH123_SIZE(Csv, 0x30);
TH123_OFFSET(Csv, row, 0x14);
TH123_OFFSET(Csv, field, 0x20);
TH123_OFFSET(Csv, comment, 0x2c);
