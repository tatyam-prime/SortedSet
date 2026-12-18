#include "../cpp/BucketList.hpp"
#include <cassert>
#include <memory>
#include <ranges>
#include <utility>

void check_iterator_moves(auto& a) {
    constexpr int h = BucketList<int>::B / 2;
    const int positions[]{0, h-1, h, h+1, 2*h, 3*h, a.size()-1, a.size()};
    for (int i : positions) for (int j : positions) {
        auto start = a.begin() + i, target = a.end() - (a.size()-j);
        auto it = start;
        int d = j-i;
        assert(target - start == d);
        assert(it + d == target && d + it == target && target - d == it);
        if (j < a.size()) assert(it[d] == a[j]);
        it += d;
        assert(it == target);
        it -= d;
        assert(it == start);
    }
}

void check_emplace() {
    using Entry = std::pair<int, std::unique_ptr<int>>;
    BucketList<Entry> a;
    auto& back = a.emplace_back(3, std::make_unique<int>(30));
    assert(&back == &a.back() && *back.second == 30);
    auto& front = a.emplace_front(1, std::make_unique<int>(10));
    assert(&front == &a.front() && *front.second == 10);
    auto it = a.emplace(a.cbegin() + 1, 2, std::make_unique<int>(20));
    assert(it == a.begin() + 1 && *it->second == 20);
    assert(a[0].first == 1 && a[1].first == 2 && a[2].first == 3);

    BucketList<int> b;
    for (int i = 0; i < b.B-1; ++i) b.emplace_back(i);
    // 分割後の右バケットの先頭を指す。
    auto mid = b.emplace(b.B/2, -1);
    assert(mid == b.begin() + b.B/2 && *mid == -1 && mid[1] == b.B/2);
    assert(b.emplace_back() == 0);
}

int main() {
    check_emplace();
    BucketList src{10, 20, 30};
    assert(src.begin() + src.size() == src.end());
    using List = BucketList<int>;
    List buckets(std::views::iota(0, 2*List::B + 3));
    check_iterator_moves(buckets);
    buckets.insert(0, -1);
    check_iterator_moves(std::as_const(buckets));
    static_assert(std::same_as<decltype(src.split(2)), std::pair<List, List>>);
    static_assert(std::same_as<decltype(src.split(src.begin())), std::pair<List, List>>);
    for (int k = 0; k <= src.size(); ++k) {
        auto [left, right] = List(src).split(k);
        assert(left.size() == k && right.size() == src.size() - k);
        left.join(right);
        assert(left == src && right.empty());
    }

    auto [a, tail] = src.split(2);
    assert((a == BucketList{10, 20}) && tail == BucketList{30});
    a.join(tail);
    a.insert(a.size(), 40);
    assert(a.extract(a.size() - 1) == 40);
    assert(a.extract(0) == 10);
    a.insert(1, 25);
    assert(a.extract(a.begin() + 1) == 25);
    auto it = a.erase(a.begin());
    assert(it == a.begin() && *it == 30);
    a.pop_back();
    assert(a.empty() && a.begin() == a.end());
    assert(a.begin() + 0 == a.end() && a.end() - 0 == a.begin());
    auto [empty_left, empty_right] = a.split(0);
    assert(empty_left.empty() && empty_right.empty());

    BucketList<std::unique_ptr<int>> ptrs;
    ptrs.push_back(std::make_unique<int>(1));
    ptrs.push_back(std::make_unique<int>(2));
    auto [left, right] = ptrs.split(ptrs.cbegin() + 1);
    assert(left.size() == 1 && right.size() == 1);
    assert(*left[0] == 1 && *right[0] == 2);

    List b{1, 4, 5};
    b.insert_range(b.begin() + 1, List{2, 3});
    assert((b == List{1, 2, 3, 4, 5}));
    auto next = b.erase(b.begin() + 1, b.begin() + 4);
    assert((b == List{1, 5}) && *next == 5);
}
