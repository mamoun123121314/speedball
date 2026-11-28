#pragma once

#include <chrono>
#include <optional>

namespace speedball {

struct DoubleTap {
    using Clock = std::chrono::steady_clock;
    std::optional<Clock::time_point> first;

    bool press(Clock::time_point now)
    {
        if (first && now - *first <= std::chrono::milliseconds(250)) {
            first.reset();
            return true;
        }
        first = now;
        return false;
    }
};

}
