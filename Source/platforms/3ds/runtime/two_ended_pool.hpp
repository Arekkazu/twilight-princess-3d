#pragma once
// The linear heap of the Old 3DS test (linear_heap_ctru.cpp). libctru takes the
// first hole that fits, so small models that stay settle in the holes rooms
// leave: with 8,288 KB free, Ordon Spring's ground found no 3,344 KB in one
// piece and was not drawn (2026-12-30). Here blocks of `large` bytes and more
// go to the highest hole, at its end, and the others to the tightest one.
// No lock, no allocation: a table of all blocks by address.
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace dusk::native {
template<unsigned Capacity> class TwoEndedPool {
    struct Block { std::uint32_t at, bytes; bool used; }; // They follow each other without a gap.
    Block blocks[Capacity]{};
    unsigned count{};
    static constexpr std::uint32_t grain = 16;
    void insert(unsigned n, Block b) {
        std::memmove(blocks + n + 1, blocks + n, (count - n) * sizeof(Block));
        blocks[n] = b; ++count;
    }
    void erase(unsigned n) { std::memmove(blocks + n, blocks + n + 1, (--count - n) * sizeof(Block)); }
    unsigned find(std::uint32_t at) const { // The block that starts there, or count.
        unsigned low = 0, high = count;
        while (low < high) { const auto middle = (low + high) / 2; if (blocks[middle].at < at) low = middle + 1; else high = middle; }
        return low < count && blocks[low].at == at && blocks[low].used ? low : count;
    }
public:
    static constexpr std::uint32_t none = ~0u, large = 1024 * 1024; // 512 KiB: half as often room for 5.4 MB in one piece.
    bool ready() const { return count; }
    // `base`: the heap's address, for the alignment. Offsets go in and out.
    void start(std::uint32_t bytes) { blocks[0] = {0, bytes & ~(grain - 1), false}; count = 1; }
    std::uint32_t take(std::uint32_t base, std::uint32_t bytes, std::uint32_t alignment) {
        if (!bytes || alignment & (alignment - 1) || bytes > none - grain || count + 2 > Capacity) return none;
        if (alignment < grain) alignment = grain;
        bytes = (bytes + grain - 1) & ~(grain - 1);
        unsigned best = count; std::uint32_t place = 0;
        for (unsigned n = 0; n < count; ++n) {
            const auto& b = blocks[n];
            if (b.used || b.bytes < bytes) continue;
            const auto at = bytes >= large ? ((base + b.at + b.bytes - bytes) & ~(alignment - 1)) - base
                                           : ((base + b.at + alignment - 1) & ~(alignment - 1)) - base;
            if (at < b.at || at - b.at > b.bytes - bytes) continue;
            if (best == count || bytes >= large || b.bytes < blocks[best].bytes) { best = n; place = at; }
        }
        if (best == count) return none;
        const auto hole = blocks[best];
        blocks[best] = {place, bytes, true};
        if (const auto after = hole.at + hole.bytes - place - bytes) insert(best + 1, {place + bytes, after, false});
        if (place != hole.at) insert(best, {hole.at, place - hole.at, false});
        return place;
    }
    bool give(std::uint32_t at) {
        auto n = find(at);
        if (n == count) return false;
        blocks[n].used = false;
        if (n + 1 < count && !blocks[n + 1].used) { blocks[n].bytes += blocks[n + 1].bytes; erase(n + 1); }
        if (n && !blocks[n - 1].used) { blocks[n - 1].bytes += blocks[n].bytes; erase(n); }
        return true;
    }
    std::uint32_t size(std::uint32_t at) const { const auto n = find(at); return n == count ? 0 : blocks[n].bytes; }
    std::uint32_t free() const { std::uint32_t sum = 0; for (unsigned n = 0; n < count; ++n) if (!blocks[n].used) sum += blocks[n].bytes; return sum; }
    std::uint32_t largest() const { std::uint32_t most = 0; for (unsigned n = 0; n < count; ++n) if (!blocks[n].used && blocks[n].bytes > most) most = blocks[n].bytes; return most; }
};
}
