// Byte-pattern signature scanner.
#pragma once

#include <cstdint>

uintptr_t PatternScan(const char* module, const char* pattern, short offset);
