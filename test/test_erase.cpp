#include "../cpp/SortedSet.hpp"
#include "../cpp/SortedMultiset.hpp"
#include <algorithm>
#include <cassert>
#include <concepts>
#include <memory>
#include <ranges>
#include <vector>

template<class S> void check() {
    S s;
    auto none = [](auto& x) {
        static_assert(std::same_as<decltype(x), const int&>);
        return false;
    };
    static_assert(!requires { erase(s, 0); });
    static_assert(std::same_as<decltype(s.erase(0)), typename S::size_type>);
    static_assert(std::same_as<decltype(erase_if(s, none)), typename S::size_type>);
    assert(s.erase(0) == 0 && erase_if(s, none) == 0);

    auto v = std::views::iota(0, 1024) | std::ranges::to<std::vector>();
    s.insert_range(v);
    assert(erase_if(s, none) == 0 && std::ranges::equal(s, v));
    // バケットを丸ごと削除する区間と、末尾の要素が変わる区間を作る。
    auto drop = [](int x) { return x % 2 || (256 <= x && x < 768); };
    int calls = 0;
    auto n = erase_if(s, [&](int x) {
        assert(x == calls++);
        return drop(x);
    });
    assert(calls == 1024 && n == std::erase_if(v, drop));
    assert(std::ranges::equal(s, v));
    for (int x = 0; x <= 1024; ++x) {
        assert(s.lower_bound(x) - s.begin() == std::ranges::lower_bound(v, x) - v.begin());
        assert(s.upper_bound(x) - s.begin() == std::ranges::upper_bound(v, x) - v.begin());
    }
    s.insert(511);
    assert(s[128] == 511 && s.erase(s[128]) == 1);
    assert(erase_if(s, [](int) { return true; }) == v.size() && s.empty());
}

int main() {
    check<SortedSet<int>>();
    check<SortedMultiset<int>>();

    SortedMultiset<int> m;
    for (int i = 0; i < 768; ++i) m.insert(i / 256);
    assert(m.erase(m[300]) == 256 && m.size() == 512);
    assert(m.count(0) == 256 && m.count(2) == 256);

    auto cmp = [](const auto& x, const auto& y) { return *x / 10 < *y / 10; };
    SortedSet<std::unique_ptr<int>, decltype(cmp)> s(cmp);
    s.insert(std::make_unique<int>(13));
    assert(s.erase(std::make_unique<int>(19)) == 1 && s.empty());

    SortedMultiset<std::unique_ptr<int>, decltype(cmp)> t(cmp);
    for (int x : {13, 2, 10, 22, 11}) t.insert(std::make_unique<int>(x));
    assert(erase_if(t, [](const auto& p) { return *p % 2 == 0; }) == 3);
    assert(*t[0] == 13 && *t[1] == 11);
    assert(t.erase(std::make_unique<int>(19)) == 2 && t.empty());
}
