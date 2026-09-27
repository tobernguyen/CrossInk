#pragma once

#include <Utf8.h>

#include <cstdint>
#include <cstring>

namespace epub_source_text {

inline bool excludesElement(const char* name) {
  return strcmp(name, "head") == 0 || strcmp(name, "style") == 0 || strcmp(name, "script") == 0 ||
         strcmp(name, "title") == 0 || strcmp(name, "rp") == 0;
}

inline uint32_t countCharacters(const char* bytes, const int length) {
  uint32_t count = 0;
  const auto* ptr = reinterpret_cast<const unsigned char*>(bytes);
  const auto* const end = ptr + length;
  while (ptr < end) {
    utf8NextCodepoint(&ptr);
    ++count;
  }
  return count;
}

}  // namespace epub_source_text
