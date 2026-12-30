#pragma once

// The application entry point passes the path on the stack. The resource
// manager receives the same pointer through its register parameter.
bool MountArchive(const char* path);
bool __fastcall RegisterArchive(const char* path);
