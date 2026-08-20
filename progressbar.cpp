#include "progressbar.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <iostream>

namespace
{
    constexpr int kBarWidth = 20;

    std::string format_size(uint64_t bytes)
    {
        static const char *units[] = {"B", "KiB", "MiB", "GiB"};
        double v = static_cast<double>(bytes);
        size_t u = 0;
        while (u + 1 < 4 && v >= 1024.0)
        {
            v /= 1024.0;
            u++;
        }
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.1f %s", v, units[u]);
        return buf;
    }

    struct Bar
    {
        std::string label;
        uint64_t total = 0;
        uint64_t last_done = 0;
        std::chrono::steady_clock::time_point start;
        std::chrono::steady_clock::time_point last_render;
        bool active = false;
    };

    Bar bar;

    void render()
    {
        const uint64_t done = std::min(bar.last_done, bar.total);
        const double frac = bar.total ? static_cast<double>(done) / bar.total : 1.0;
        const int fill = static_cast<int>(std::lround(frac * kBarWidth));

        const auto now = std::chrono::steady_clock::now();
        const double elapsed = std::chrono::duration<double>(now - bar.start).count();
        const double rate = elapsed > 0.0 ? static_cast<double>(done) / elapsed : 0.0;
        const double eta = (rate > 0.0 && done < bar.total)
                               ? static_cast<double>(bar.total - done) / rate
                               : 0.0;

        char line[256];
        std::snprintf(line, sizeof(line), "%s  [%s%s]  %5.1f%%  %s / %s  %s/s  ETA %d s",
                      bar.label.c_str(),
                      std::string(fill, '#').c_str(),
                      std::string(kBarWidth - fill, '-').c_str(),
                      frac * 100.0,
                      format_size(done).c_str(),
                      format_size(bar.total).c_str(),
                      format_size(static_cast<uint64_t>(rate)).c_str(),
                      static_cast<int>(std::ceil(eta)));

        // \r returns to column 0, \033[K erases from the cursor to the
        // end of the line, so a shorter new line can't leave stale
        // characters from a longer previous render.
        std::cout << '\r' << line << "\033[K" << std::flush;
        bar.last_render = now;
    }
} // namespace

void progressbar_start(const std::string &label, uint64_t total_bytes)
{
    bar = {};
    bar.label = label;
    bar.total = total_bytes;
    bar.start = std::chrono::steady_clock::now();
    bar.last_render = bar.start;
    bar.active = true;
    render();
}

void progressbar_update(uint64_t done_bytes)
{
    if (!bar.active)
        return;
    bar.last_done = done_bytes;
    const auto now = std::chrono::steady_clock::now();
    if (now - bar.last_render >= std::chrono::milliseconds(100))
        render();
}

void progressbar_finish()
{
    if (!bar.active)
        return;
    bar.last_done = bar.total;
    render();
    std::cout << "\n";
    bar.active = false;
}