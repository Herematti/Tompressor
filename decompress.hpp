#pragma once
#include <string>

// Extracts every entry into `dir` (which must already exist, per the CLI
// contract). `archive` is the full path to the .tom file as passed on
// the CLI. Prints a summary line like the old code.
void decompress(const std::string &archive, const std::string &dir);
