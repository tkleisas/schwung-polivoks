// Biquad.h — small second-order IIR low-pass used by the output decimator.
// Derived from the YAWN effects Biquad (MIT).
//
// SPDX-License-Identifier: MIT
// Copyright (C) 2026 bokontep

#pragma once

#include <algorithm>
#include <cmath>

namespace plv {

class Biquad
{
public:
    void reset() { z1_ = z2_ = 0.0f; }

    float process(float x)
    {
        const float y = b0_ * x + z1_;
        z1_ = b1_ * x - a1_ * y + z2_;
        z2_ = b2_ * x - a2_ * y;
        z1_ = std::clamp(z1_, -10.0f, 10.0f);
        z2_ = std::clamp(z2_, -10.0f, 10.0f);
        return y;
    }

    void lowPass(double sampleRate, double freq, double q)
    {
        const double w0 = 2.0 * 3.14159265358979323846 * freq / sampleRate;
        const double cosw0 = std::cos(w0);
        const double alpha = std::sin(w0) / (2.0 * q);
        const double a0 = 1.0 + alpha;
        const double inv = 1.0 / a0;

        b0_ = static_cast<float>(((1.0 - cosw0) * 0.5) * inv);
        b1_ = static_cast<float>((1.0 - cosw0) * inv);
        b2_ = b0_;
        a1_ = static_cast<float>((-2.0 * cosw0) * inv);
        a2_ = static_cast<float>((1.0 - alpha) * inv);
    }

private:
    float b0_ = 1.0f, b1_ = 0.0f, b2_ = 0.0f;
    float a1_ = 0.0f, a2_ = 0.0f;
    float z1_ = 0.0f, z2_ = 0.0f;
};

} // namespace plv
