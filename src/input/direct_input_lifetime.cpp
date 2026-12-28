#include "input/direct_input.h"

// VC8 calls the range erase helper from clear() during startup and shutdown.
typedef std::vector<IDirectInputDevice8A*> Pads;
template __declspec(noinline) Pads::iterator Pads::erase(Pads::iterator, Pads::iterator);

DirectInput g_DirectInput;

DirectInput::DirectInput() {
    input = NULL;
    keyboard = NULL;
    mouse = NULL;
    pads.clear();
    pad_states.clear();
    button_counts.clear();
}

DirectInput::~DirectInput() {
    ShutdownDirectInput();
}

void ShutdownDirectInput() {
    if (g_DirectInput.mouse) {
        g_DirectInput.mouse->Unacquire();
        g_DirectInput.mouse->Release();
        g_DirectInput.mouse = NULL;
    }
    if (g_DirectInput.keyboard) {
        g_DirectInput.keyboard->Unacquire();
        g_DirectInput.keyboard->Release();
        g_DirectInput.keyboard = NULL;
    }

    for (size_t i = 0; i < g_DirectInput.pads.size(); ++i) {
        if (g_DirectInput.pads[i]) {
            g_DirectInput.pads[i]->Unacquire();
            g_DirectInput.pads[i]->Release();
            g_DirectInput.pads[i] = NULL;
        }
    }
    g_DirectInput.pads.clear();
    g_DirectInput.pad_states.clear();
    g_DirectInput.button_counts.clear();
    if (g_DirectInput.input) {
        g_DirectInput.input->Release();
        g_DirectInput.input = NULL;
    }
}
