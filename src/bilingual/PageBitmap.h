#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>

namespace bilingual {

// A packet holds 1–128 literal bytes or a byte repeated 1–128 times. Runs
// of blank paper and solid ink keep a text page well below framebuffer size.
// Zero means the page did not fit and must be drawn normally.
inline size_t encodePageBitmap(std::span<const uint8_t> frame, std::span<uint8_t> packed) {
  const auto startsRun = [&](const size_t offset) {
    return frame.size() - offset >= 3 && frame[offset] == frame[offset + 1] && frame[offset] == frame[offset + 2];
  };
  size_t read = 0;
  size_t written = 0;
  while (read < frame.size()) {
    const size_t start = read;
    const size_t limit = read + std::min<size_t>(128, frame.size() - read);
    if (startsRun(read)) {
      read += 3;
      while (read < limit && frame[read] == frame[start]) ++read;
      if (packed.size() - written < 2) return 0;
      packed[written++] = static_cast<uint8_t>(0x80 | (read - start - 1));
      packed[written++] = frame[start];
    } else {
      do {
        ++read;
      } while (read < limit && !startsRun(read));
      const size_t count = read - start;
      if (packed.size() - written <= count) return 0;
      packed[written++] = static_cast<uint8_t>(count - 1);
      memcpy(packed.data() + written, frame.data() + start, count);
      written += count;
    }
  }
  return written;
}

// Decode into the live framebuffer. On failure the caller clears it before
// falling back to a full draw.
inline bool decodePageBitmap(std::span<const uint8_t> packed, std::span<uint8_t> frame) {
  size_t read = 0;
  size_t written = 0;
  while (read < packed.size()) {
    const uint8_t header = packed[read++];
    const size_t count = (header & 0x7f) + 1;
    const bool repeated = (header & 0x80) != 0;
    const size_t payload = repeated ? 1 : count;
    if (count > frame.size() - written || payload > packed.size() - read) return false;
    if (repeated) {
      memset(frame.data() + written, packed[read], count);
    } else {
      memcpy(frame.data() + written, packed.data() + read, count);
    }
    written += count;
    read += payload;
  }
  return written == frame.size();
}

}  // namespace bilingual
