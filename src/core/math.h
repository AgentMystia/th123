#pragma once

// Look up angles in degrees. Fractional angles round to tenths of a degree.
float Sin(float degrees);
float Cos(float degrees);
float Tan(float degrees);
float Sin(int degrees);
float Cos(int degrees);
float Tan(int degrees);

// Return the angle from the positive x axis, in degrees.
float Atan2(float y, float x);

float Abs(float value);
float Square(float value);
int Square(int value);
