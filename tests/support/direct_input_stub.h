#pragma once

#include "input/direct_input.h"

// These isolated battle tests need controller state without starting DirectInput.
DirectInput g_DirectInput;
DirectInput::DirectInput() {}
DirectInput::~DirectInput() {}
