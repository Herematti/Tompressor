#include <cstdint>
#include <string>

// Single progress bar with hidden state.
//   progressbar_start(label, total_bytes)  - begin a bar, renders at 0%
//   progressbar_update(done_bytes)         - throttled re-render (~100 ms)
//   progressbar_finish()                  - render 100% and move to a new line
void progressbar_start(const std::string &label, uint64_t total_bytes);
void progressbar_update(uint64_t done_bytes);
void progressbar_finish();
