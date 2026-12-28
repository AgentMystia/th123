#include "io/resource_reader.h"

ResourceReader::ResourceReader() : reader(0) {}

ResourceReader::~ResourceReader() {
    delete reader;
}
