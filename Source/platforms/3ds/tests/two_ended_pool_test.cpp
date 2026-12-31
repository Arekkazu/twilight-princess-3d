#include "../runtime/two_ended_pool.hpp"
#include <cassert>
#include <cstdio>
#include <map>
#include <random>
using Pool = dusk::native::TwoEndedPool<512>;
int main() {
    constexpr std::uint32_t base = 0x30000010, bytes = 18u << 20, none = Pool::none;
    static Pool pool; pool.start(bytes);
    // Rooms come and go between small models that stay: the next still fits.
    std::uint32_t room = none;
    for (unsigned n = 0; n < 60; ++n) {
        if (room != none) assert(pool.give(room));
        assert(pool.take(base, 60 * 1024, 128) != none);
        room = pool.take(base, (3u << 20) + (n % 7) * 300 * 1024, 128);
        assert(room != none && pool.take(base, 90 * 1024, 128) != none);
    }
    assert(pool.largest() + (1u << 20) > pool.free());
    // Any order: aligned, inside, apart from all others, and all of it comes back.
    pool.start(bytes);
    std::mt19937 random(1); std::map<std::uint32_t, std::uint32_t> live; unsigned refused = 0;
    for (unsigned n = 0; n < 200000; ++n) {
        if (live.empty() || random() % 5 < 3) {
            const std::uint32_t want = random() % 9 ? 1 + random() % 70000 : 1 + random() % (4u << 20), alignment = 1u << random() % 13;
            const auto at = pool.take(base, want, alignment);
            if (at == none) { ++refused; continue; }
            assert((base + at) % alignment == 0 && at + want <= bytes && pool.size(at) >= want);
            const auto next = live.lower_bound(at);
            assert(next == live.end() || at + want <= next->first);
            assert(next == live.begin() || std::prev(next)->first + std::prev(next)->second <= at);
            live[at] = want;
        } else {
            const auto one = std::next(live.begin(), random() % live.size());
            assert(pool.give(one->first) && !pool.give(one->first)); live.erase(one);
        }
    }
    for (const auto& [at, want] : live) assert(pool.give(at));
    assert(refused && pool.free() == bytes && pool.largest() == bytes);
    assert(pool.take(base, bytes + 1, 16) == none && pool.take(base, 0, 16) == none);
    std::puts("two-ended pool: pass");
}
