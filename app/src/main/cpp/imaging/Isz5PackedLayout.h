#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
namespace rawrcam::imaging::isz5 {
inline constexpr uint32_t kWidth = 8192, kHeight = 6144, kLiveRows = 1536;
inline constexpr uint32_t kRowBytes = kWidth * 2;
// ModeCam packedSize: first physical quarter live, remaining rows zero.
// Extra middle/end live rows plus ModeCam's CFA test window.
inline constexpr auto kRows = [] {
    std::array<uint32_t, 52> rows{};
    size_t n = 0;
    rows[n++] = 8; rows[n++] = 768; rows[n++] = 1535;
    for (uint32_t y = kLiveRows; y < kHeight; y += 192) rows[n++] = y;
    rows[n++] = kHeight - 1;
    for (uint32_t y = 192; y < 216; ++y) rows[n++] = y;
    return rows;
}();
struct Evidence {
    uint16_t first = 0, middle = 0, last = 0, tail = 0, span = 0;
    uint64_t pair = 0, phase = 0;
    bool plausible = false, rejected = false;
    const char* cfa = "flat";
};
// row(i) returns the i-th sampled physical row, in little-endian RAW16.
// Caller verifies format, exact stride, allocation and synchronization.
template<class Row> Evidence inspect(Row row) {
    Evidence e;
    auto pixel = [](const uint8_t* p, uint32_t x) {
        return uint16_t(uint16_t(p[2*x]) | (uint16_t(p[2*x+1]) << 8));
    };
    auto rowMax = [&](size_t i) {
        const auto* p = row(i); uint16_t m = 0;
        for (uint32_t x = 0; x < kWidth; x += 128) {
            m = std::max(m, pixel(p, x)); m = std::max(m, pixel(p, x + 1));
        }
        return m;
    };
    e.first = rowMax(0); e.middle = rowMax(1); e.last = rowMax(2);
    for (size_t i = 3; i < 28; ++i) e.tail = std::max(e.tail, rowMax(i));
    e.rejected = e.tail > 2;
    e.plausible = !e.rejected && e.first >= 8 && e.middle >= 8 && e.last >= 8;
    uint16_t lo = 65535, hi = 0;
    for (size_t i = 28; i < kRows.size(); ++i) {
        const auto* p = row(i); // even logical y, first half of physical row
        for (uint32_t x = 2024; x < 2072; x += 2) {
            const auto a = pixel(p, x), b = pixel(p, x+1), c = pixel(p, x+2);
            lo = std::min({lo,a,b,c}); hi = std::max({hi,a,b,c});
            e.pair += std::abs(int(a)-int(b)); e.phase += std::abs(int(a)-int(c));
        }
    }
    e.span = hi - lo;
    if (e.plausible && e.span >= 40) {
        const auto ratio = e.phase * 100 / std::max<uint64_t>(1, e.pair);
        e.cfa = ratio >= 180 ? "quad2" : ratio <= 70 ? "bayer" : "mixed";
    }
    return e;
}
} // namespace rawrcam::imaging::isz5
