#pragma once
#include <stdint.h>
bool requestOtaUpdate(const char* url, const char* version, const char* title, uint32_t expectedSize);