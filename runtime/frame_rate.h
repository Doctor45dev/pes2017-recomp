#pragma once
// PES17_FPS_LIMIT: how many frames a second the title draws at most.
//
// Unset or 60 is the console's pacing: D3D retires a frame at the display's
// blank and the title's own limiter (com_maxfps) is at its 60. Any other
// number takes the title off the blank the way the console's D3D offers it
// (d3d_hooks.cpp), with that number as com_maxfps; 0 is no limit. The title's
// limiter counts whole milliseconds a frame, so the rate it keeps is 1000
// over a whole number: 120 gives 125, 144 gives 166.
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <thread>
#include "env.h"

namespace frame_rate
{
    constexpr uint32_t kConsole = 60;

    // com_maxfps: 0 is no limit, and 1000 is the most the title takes.
    inline uint32_t Limit()
    {
        static const uint32_t limit = uint32_t(std::min<uint64_t>(env::Number("PES17_FPS_LIMIT", kConsole), 1000));
        return limit;
    }

    // PES17_DISPLAY_FPS: how many frames a second reach the screen, separate
    // from how many the title runs. 0 or unset is the display's own rate and
    // keeps the console coupling: the swap waits for the window to take the
    // frame, so the screen paces the title. Any other number takes the title
    // off that coupling: the swap is paced by Limit() alone and the renderer
    // presents only when this rate is due, dropping the draws of the frames in
    // between (the "24 on screen with the game at 30" mode). Frame generation
    // already builds frames between real ones, so the two are not combined:
    // with PES17_FRAMEGEN on this switch does nothing.
    inline uint32_t Display()
    {
        static const uint32_t display = [] {
            if (env::Flag("PES17_FRAMEGEN")) return uint32_t(0);
            return uint32_t(std::min<uint64_t>(env::Number("PES17_DISPLAY_FPS", 0), 240));
        }();
        return display;
    }

    inline bool DisplayActive() { return Display() > 0; }

    // Under the console's 60 there is no present hook to take the title off the
    // blank (T_D3D_Present is not located for this title), so the limit is kept
    // where the title submits a frame: VdSwap waits until a frame's length has
    // passed since the last one. Called from the thread that swaps.
    inline void PaceSwap()
    {
        const uint32_t limit = Limit();
        if (limit == 0) return;
        // At the console's 60 the display's blank is the pacing clock: the swap
        // waits for the window to take the frame (renderer_resolve.cpp). With a
        // display rate of its own the window no longer paces the title -- it
        // shows one frame in N -- so the clock paces it at the title's rate, or
        // the match would slow down to the screen's.
        if (limit >= kConsole && !DisplayActive()) return;
        const uint32_t rate = limit;
        using clock = std::chrono::steady_clock;
        static clock::time_point next{};
        const auto now = clock::now();
        const auto period = std::chrono::microseconds(1000000 / rate);
        if (now < next) std::this_thread::sleep_until(next);
        // A frame that ran long does not owe the ones it missed.
        next = (now > next + period) ? now + period : next + period;
    }

    // Frames are retired at the blank, one a blank, as on the console.
    inline bool Console() { return Limit() == kConsole; }
}
