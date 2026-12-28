#include "framework/application.h"

Application g_Application;

Application::Application() {
    current = 0;
    pending = 0;
    running = true;
}
