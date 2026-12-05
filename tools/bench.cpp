// CPU benchmark for the Polivoks engine. Build/run on the development host;
// the same source can be cross-compiled and run on the Move.

#include "dsp/PolivoksEngine.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <vector>

int main()
{
    constexpr int sr = 44100;
    constexpr int frames = 128;
    constexpr double seconds = 5.0;

    for (int voices : {1, 2, 4, 8, 16})
    {
        plv::PolivoksEngine engine;
        engine.init(sr);
        engine.setParameter(plv::PolivoksEngine::kPoly, voices > 1 ? 1.0f : 0.0f);
        int idx = 0;
        while ((1 << idx) < voices && idx < 3) ++idx;
        engine.setParameter(plv::PolivoksEngine::kPolyVoices, float(idx));

        float mono[frames];
        engine.beginBlock();
        for (int n = 0; n < voices; ++n)
            engine.noteOn(48 + n, 100);
        engine.renderBlock(mono, frames);

        const int blocks = int((seconds * sr) / frames);
        const auto t0 = std::chrono::steady_clock::now();
        for (int b = 0; b < blocks; ++b)
        {
            engine.beginBlock();
            engine.renderBlock(mono, frames);
        }
        const auto t1 = std::chrono::steady_clock::now();
        const double sec = std::chrono::duration<double>(t1 - t0).count();
        std::printf("%2d voice(s): %6.2f%% of one core (%.2fx realtime)\n",
                    voices, 100.0 * sec / seconds, seconds / sec);
    }
    return 0;
}
