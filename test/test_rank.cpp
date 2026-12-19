#include "../cpp/SortedSet.hpp"
#include "../cpp/SortedMultiset.hpp"
#include <cassert>
#include <random>
#include <ranges>
#include <set>
#include <vector>

// 逐次走査した位置と、Fenwick Tree から求めた位置を照合する。
void check(const auto& s, const auto& ref) {
    assert(s.size() == ref.size());
    auto it = s.begin();
    int n = int(s.size()), i = 0;
    for (int x : ref) {
        assert(*it == x && s[i] == x);
        assert(it - s.begin() == i && s.end() - it == n-i);
        assert(s.begin() + i == it && s.end() - (n-i) == it);
        assert(it + (n-i) == s.end() && it - i == s.begin());
        assert(it[n-1-2*i] == s[n-1-i]);
        ++it;
        ++i;
    }
    assert(it == s.end() && s.end() - s.begin() == n && s.begin() - s.end() == -n);
    assert(s.begin() + n == s.end() && s.end() - n == s.begin());
}

template<class Set, class Ref> void exercise() {
    std::mt19937 rng(42);
    Set s;
    Ref ref;
    for (int i = 0; i < 24000; ++i) {
        int x = rng() % 30000;
        s.insert(x);
        ref.insert(x);
    }
    check(s, ref);
    for (int i = 0; i < 4000; ++i) {
        int x = rng() % 30000;
        auto a = s.erase(x), b = ref.erase(x);
        assert(a == b);
        if (i % 32 == 0)
            assert(s.lower_bound(x) - s.begin() == std::distance(ref.begin(), ref.lower_bound(x)));
    }
    // 両端のバケットを一部残して、中間のバケットを削除する。
    s.erase(s.begin() + 123, s.end() - 4567);
    ref.erase(std::next(ref.begin(), 123), std::prev(ref.end(), 4567));
    check(s, ref);
    auto drop = [](int x) { return x % 3 == 0; };
    erase_if(s, drop);
    std::erase_if(ref, drop);
    check(s, ref);

    Set t{-1, 29999};
    Ref other{-1, 29999};
    t.merge(s);
    other.merge(ref);
    check(t, other);
    check(s, ref);
    s.swap(t);
    Set moved(std::move(s));
    check(moved, other);
    t = moved;
    t.merge(moved);
    auto copy = other;
    copy.merge(other);
    check(t, copy);
    check(moved, other);
    t.clear();
    t.insert(7);
    check(t, Ref{7});

    // バケットの境界にかかる長さ 2 の範囲も削除する。
    Set u(std::views::iota(0, 8192));
    std::vector<int> rest;
    auto it = u.begin();
    for (int x = 0; x < 8192; x += 3) {
        it = u.erase(it, it+2);
        if (x+2 == 8192) break;
        assert(*it == x+2 && it - u.begin() == x/3);
        rest.push_back(*it++);
    }
    check(u, rest);
}

int main() {
    exercise<SortedSet<int>, std::set<int>>();
    exercise<SortedMultiset<int>, std::multiset<int>>();

    std::vector<int> v(16384, 5);
    SortedMultiset<int> s(v);
    s.insert(1);
    s.insert(9);
    assert(s.count(5) == v.size());
    auto n = s.erase(5);
    assert(n == v.size());
    check(s, std::vector{1, 9});
}
