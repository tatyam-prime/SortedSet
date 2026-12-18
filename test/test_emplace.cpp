#include "../cpp/SortedSet.hpp"
#include <cassert>
#include <concepts>
#include <memory>
#include <utility>

void check_hints() {
    int calls = 0;
    auto less = [&](int x, int y) { ++calls; return x < y; };
    SortedSet<int, decltype(less)> s(less);
    for (int i = 0; i < 1024; ++i) {
        calls = 0;
        auto it = s.emplace_hint(s.end(), 2*i);
        assert(calls <= 1 && it == s.end() - 1 && *it == 2*i);
    }

    auto pos = s.lower_bound(64);
    calls = 0;
    auto it = s.insert(pos, 63);
    assert(calls <= 2 && *it == 63 && it[1] == 64);
    calls = 0;
    auto same = s.insert(it, 63);
    assert(calls <= 2 && same == it);
    calls = 0;
    same = s.emplace_hint(it + 1, 63);
    assert(calls <= 3 && same == it && s.size() == 1025);

    // ヒントが挿入位置より前でも後でも順序を保つ。
    it = s.insert(s.begin(), 101);
    assert(it[-1] == 100 && *it == 101 && it[1] == 102);
    it = s.insert(s.end(), -1);
    assert(it == s.begin() && *it == -1);
}

int main() {
    check_hints();
    using Entry = std::pair<int, std::unique_ptr<int>>;
    auto cmp = [](const Entry& x, const Entry& y) { return x.first < y.first; };
    using Set = SortedSet<Entry, decltype(cmp)>;
    Set s(cmp);

    auto [first, inserted] = s.emplace(2, std::make_unique<int>(20));
    assert(inserted && first == s.begin());
    auto it = s.emplace_hint(s.end(), 1, std::make_unique<int>(10));
    static_assert(std::same_as<decltype(it), Set::iterator>);
    assert(it == s.begin() && *it->second == 10);

    auto existing = s.emplace_hint(s.begin(), 2, std::make_unique<int>(99));
    assert(s.size() == 2 && existing == s.begin() + 1 && *existing->second == 20);
    existing = s.emplace_hint(s.end(), 2, std::make_unique<int>(99));
    assert(s.size() == 2 && existing == s.end() - 1 && *existing->second == 20);
}
