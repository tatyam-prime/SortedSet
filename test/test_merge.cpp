#include "../cpp/SortedSet.hpp"
#include "../cpp/SortedMultiset.hpp"
#include <cassert>
#include <ranges>
#include <utility>

int main() {
    auto cmp = [](int x, int y) { return x / 10 < y / 10; };
    auto keys = std::views::iota(0, 128) | std::views::transform([](int i) { return 10*i; });

    // バケットを交換しても、同値な要素は元の移動先のものを残す。
    SortedSet<int, decltype(cmp)> s({319, 639, 1280}, cmp), t(keys, cmp);
    s.merge(t);
    assert(s.size() == 129 && s[31] == 319 && s[63] == 639 && s.back() == 1280);
    assert(t.size() == 2 && t[0] == 310 && t[1] == 630);

    // 同値な要素は移動先、移動元の順に並び、それぞれの順序も変わらない。
    SortedMultiset<int, decltype(cmp)> a({319, 315, 317}, cmp), b(keys, cmp);
    b.insert(312);
    a.merge(b);
    assert(b.empty() && a.size() == 132);
    assert(a[31] == 319 && a[32] == 315 && a[33] == 317 && a[34] == 310 && a[35] == 312);

    // 比較関数が同じ型でも、状態によって順序が異なる。
    auto order = [](bool desc) {
        return [desc](int x, int y) { return desc ? x > y : x < y; };
    };
    SortedSet<int, decltype(order(false))> x({1}, order(false)), y({3, 2, 1}, order(true));
    x.merge(std::move(y));
    assert(x.size() == 3 && x.front() == 1 && x.back() == 3);
    assert(y.size() == 1 && y.front() == 1);
}
