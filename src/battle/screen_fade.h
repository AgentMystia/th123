#pragma once

struct ScreenFade {
    float alpha;
    float speed;
    unsigned long color;
};

extern ScreenFade g_ScreenFade;

// Positive frame counts set the rate without changing the current alpha.
// Zero and negative durations jump to the requested endpoint.
void FadeIn(unsigned long color, int frames);
void FadeOut(unsigned long color, int frames);
bool IsFadingOut();
