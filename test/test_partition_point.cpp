#include "../cpp/SortedMultiset.hpp"
#include "../cpp/SortedSet.hpp"
#include <cassert>
#include <ranges>

struct Order {
    bool descending;
    bool operator()(int x, int y) const { return descending ? x > y : x < y; }
};

template<class Set> void check() {
    Set s(Order{false}), t({3, 2, 1}, Order{true});
    assert(s.partition_point([](int) { return true; }) == s.end());
    s.swap(t);
    assert(t.empty() && s.size() == 3 && s.key_comp().descending && !t.key_comp().descending);
    assert(s.partition_point([](int x) { return x > 2; }) == s.begin() + 1);
    assert(s.lower_bound(2) == s.begin() + 1 && s.upper_bound(2) == s.begin() + 2);

    const Set values(std::views::iota(0, 4096), Order{false});
    for (int k = 0; k <= 4096; ++k) {
        int calls = 0;
        auto it = values.partition_point([&](int x) { ++calls; return x < k; });
        assert(it == values.begin() + k && calls <= 14);
    }
}

int main() {
    check<SortedSet<int, Order>>();
    check<SortedMultiset<int, Order>>();

    SortedMultiset<int> s;
    for (int i = 0; i < 100; ++i) s.insert(1);
    s.insert(2);
    assert(s.partition_point([](int x) { return x == 1; }) == s.end() - 1);
}
