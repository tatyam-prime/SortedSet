#include <algorithm>
#include <cassert>
#include <compare>
#include <concepts>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <ranges>
#include <type_traits>
#include <utility>
#include <vector>

// https://github.com/tatyam-prime/SortedSet/blob/main/cpp/BucketList.hpp
template<class T> struct BucketList {
    // 分割しきい値は 8192 / √sizeof(T) を 64 の倍数に切り上げる。
    static constexpr int B = [] {
        int b = 64;
        while (b * b * sizeof(T) < 8192 * 8192) b += 64;
        return b;
    }();
    using value_type = T;
    using size_type = int;
    using difference_type = int;
    using reference = T&;
    using const_reference = const T&;
    template<class L> struct Iter {
        using value_type = T;
        using difference_type = int;
        // ++, --, 差は O(1)。移動は現在位置から通過するバケット数に比例。
        using iterator_category = std::random_access_iterator_tag;
        L* p{};
        int i{}, b{}, j{}; // 全体の添字，バケット番号，バケット内の添字
        auto& operator*() const { return p->a[b][j].x; }
        auto operator->() const { return std::addressof(**this); }
        auto& operator[](int d) const { return *(*this + d); }
        Iter& operator++() {
            ++i;
            if (++j == p->len(b) && i < p->n) ++b, j = 0;
            return *this;
        }
        Iter& operator--() {
            if (!j) j = p->len(--b);
            --i; --j;
            return *this;
        }
        Iter& operator+=(int d) {
#ifdef DEBUG
            assert(-i <= d && d <= p->n-i);
#endif
            i += d;
            if (i == p->n) return *this = p->end();
            j += d;
            while (j < 0) j += p->len(--b);
            while (j >= p->len(b)) j -= p->len(b++);
            return *this;
        }
        Iter& operator-=(int d) { return *this += -d; }
        Iter operator++(int) { auto t = *this; ++*this; return t; }
        Iter operator--(int) { auto t = *this; --*this; return t; }
        friend Iter operator+(Iter a, int d) { return a += d; }
        friend Iter operator+(int d, Iter a) { return a += d; }
        friend Iter operator-(Iter a, int d) { return a -= d; }
        friend int operator-(Iter a, Iter b) { return a.i - b.i; }
        auto operator<=>(const Iter&) const = default;
        operator Iter<const BucketList>() const requires (!std::is_const_v<L>) { return {p, i, b, j}; }
    };
    using iterator = Iter<BucketList>;
    using const_iterator = Iter<const BucketList>;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

private:
    // bool でも要素への参照を返す。
    struct Elem {
        T x;
        Elem() = default;
        explicit Elem(std::in_place_t, auto&&... args) : x(std::forward<decltype(args)>(args)...) {}
    };
    using V = std::vector<Elem>;
    std::vector<V> a;
    int n = 0;
    int len(int b) const { return a[b].size(); }
    void trim() { if (4*a.size() < a.capacity()) a.shrink_to_fit(); }
    // バケット b の j 番目以降を切り出す。
    V cut(int b, int j) {
        auto& v = a[b];
        auto w = v | std::views::drop(j) | std::views::as_rvalue | std::ranges::to<V>();
        v.erase(v.begin()+j, v.end());
        if (4*v.size() < v.capacity()) v.shrink_to_fit();
        return w;
    }
    static void transfer(auto& to, auto& from, int i = 0) {
        to.insert(to.end(), std::make_move_iterator(from.begin()+i), std::make_move_iterator(from.end()));
    }
    // 隣接する 2 バケットの合計を B/2 以上に保つ。
    bool glue(int b) {
        if (b < 0 || b+1 >= std::ssize(a) || len(b)+len(b+1) >= B/2) return false;
        transfer(a[b], a[b+1]);
        a.erase(a.begin()+b+1);
        return true;
    }
    void truncate(int m) {
        if (m >= n) return;
        while (n > m && n - std::ssize(a.back()) >= m)
            n -= a.back().size(), a.pop_back();
        if (n > m) {
            auto& v = a.back();
            v.erase(v.end()-(n-m), v.end());
            n = m;
            if (!glue(std::ssize(a)-2) && 4*v.size() < v.capacity()) v.shrink_to_fit();
        }
        trim();
    }
    void resize_impl(int m, const auto&... x) {
#ifdef DEBUG
        assert(m >= 0);
#endif
        truncate(m);
        while (n < m) {
            if (a.empty() || std::ssize(a.back()) >= B/2) a.emplace_back();
            auto& v = a.back();
            int k = std::min(m-n, B/2-int(v.size()));
            v.resize(v.size()+k, x...);
            n += k;
        }
    }
    // 近い側の端からバケットをたどる。挿入は境界の左側に寄せる。
    template<bool Insert = false> auto locate(this auto& s, int i) {
#ifdef DEBUG
        assert(0 <= i && i < s.n + Insert);
#endif
        int b = 0, j = i;
        if (!i) return Iter{&s, 0, 0, 0};
        if (i <= s.n/2) {
            while (Insert ? j > s.len(b) : j >= s.len(b)) j -= s.len(b++);
        } else {
            b = std::ssize(s.a);
            j -= s.n;
            do j += s.len(--b); while (Insert ? j <= 0 : j < 0);
        }
        return Iter{&s, i, b, j};
    }
public:
    BucketList() = default;
    explicit BucketList(int m) { resize(m); }
    BucketList(int m, const T& x) { resize(m, x); }
    BucketList(std::initializer_list<T> r) : BucketList(std::views::all(r)) {}
    template<std::input_iterator I, std::sentinel_for<I> S>
    BucketList(I first, S last) : BucketList(std::ranges::subrange(std::move(first), last)) {}
    template<std::ranges::input_range R> explicit BucketList(R&& r)
        requires (!std::same_as<std::remove_cvref_t<R>, BucketList>) {
        auto wrap = [](auto&& x){ return Elem(std::in_place, std::forward<decltype(x)>(x)); };
        for (auto part : std::forward<R>(r) | std::views::transform(wrap) | std::views::chunk(B/2)) {
            a.push_back(std::ranges::to<V>(part));
            n += a.back().size();
        }
    }
    BucketList(const BucketList&) = default;
    BucketList(BucketList&& b) noexcept { swap(b); }
    BucketList& operator=(BucketList b) noexcept { swap(b); return *this; }
    void swap(BucketList& b) noexcept { std::swap(n,b.n); a.swap(b.a); }
    int size() const { return n; }
    bool empty() const { return !n; }
    void resize(int m) { resize_impl(m); }
    void resize(int m, const T& x) { resize_impl(m, Elem(std::in_place, x)); }

    auto begin(this auto& s) { return Iter{&s, 0, 0, 0}; }
    auto end(this auto& s) {
        int b = int(s.a.size())-1;
        return s.n ? Iter{&s, s.n, b, s.len(b)} : s.begin();
    }
    auto cbegin() const { return begin(); }
    auto cend() const { return end(); }
    auto rbegin(this auto& s) { return std::make_reverse_iterator(s.end()); }
    auto rend(this auto& s) { return std::make_reverse_iterator(s.begin()); }
    auto crbegin() const { return rbegin(); }
    auto crend() const { return rend(); }
    auto& operator[](this auto& s, int i) { return *s.locate(i); }
    auto& front(this auto& s) { return s.a.front().front().x; }
    auto& back(this auto& s) { return s.a.back().back().x; }

private:
    auto nth(this auto& s, int i) {
        return i == s.n ? s.end() : s.locate(i);
    }
    // pos より前を残し、pos 以降を切り出す。
    BucketList split_off(const_iterator pos) {
        auto [p, i, b, j] = pos;
#ifdef DEBUG
        assert(p == this);
#endif
        if (i == n) return {};
        if (!i) return std::move(*this);
        BucketList r;
        r.a.reserve(a.size()-b);
        if (j) r.a.push_back(cut(b++, j));
        transfer(r.a, a, b);
        a.resize(b);
        r.n = n-i;
        n = i;
        if (j) glue(b-2), r.glue(0);
        trim();
        return r;
    }
public:
    // 挿入・削除・分割・連結でイテレータと参照が無効になる。
    // 前半と後半をこの順に返す。
    std::pair<BucketList, BucketList> split(int k) { return split(nth(k)); }
    std::pair<BucketList, BucketList> split(const_iterator pos) {
        auto tail = split_off(pos);
        return {std::move(*this), std::move(tail)};
    }
    // r を末尾に連結して空にする。自分自身との連結は何もしない。
    void join(BucketList& r) {
        if (this == &r || r.empty()) return;
        if (empty()) return swap(r);
        bool fuse = a.back().size() + r.a.front().size() < B;
        if (fuse) transfer(a.back(), r.a.front());
        transfer(a, r.a, fuse);
        n += r.n;
        r.clear();
    }
    void join(BucketList&& r) { join(r); }

    iterator emplace(int pos, auto&&... args) {
        auto [p, i, b, j] = locate<true>(pos);
        V first;
        auto& v = n ? a[b] : first;
        v.emplace(v.begin()+j, std::in_place, std::forward<decltype(args)>(args)...);
        if (!n) a.push_back(std::move(first));
        ++n;
        if (len(b) == B) {
            auto w = cut(b, B/2);
            a.insert(a.begin()+b+1, std::move(w));
            if (j >= B/2) ++b, j -= B/2;
        }
        return {this, i, b, j};
    }
    iterator emplace(const_iterator pos, auto&&... args) {
        return emplace(pos.i, std::forward<decltype(args)>(args)...);
    }
    T& emplace_front(auto&&... args) { return *emplace(0, std::forward<decltype(args)>(args)...); }
    T& emplace_back(auto&&... args) { return *emplace(n, std::forward<decltype(args)>(args)...); }
    iterator insert(int pos, T x) { return emplace(pos, std::move(x)); }
    iterator insert(const_iterator pos, T x) { return emplace(pos.i, std::move(x)); }
    T extract(const_iterator p) { return extract(p.i); }
    T extract(int pos) {
        auto [p, i, b, j] = locate(pos);
        auto& v = a[b];
        T x = std::move(v[j].x);
        v.erase(v.begin()+j);
        --n;
        if (v.empty()) {
            a.erase(a.begin()+b);
            trim();
        } else if (len(b) < B/2) {
            if (glue(b-1) || glue(b)) trim();
            else if (4*v.size() < v.capacity()) v.shrink_to_fit();
        }
        return x;
    }
    iterator insert_range(const_iterator pos, std::ranges::input_range auto&& r) {
        BucketList mid(std::forward<decltype(r)>(r));
        auto tail = split_off(pos);
        join(mid);
        join(tail);
        return nth(pos.i);
    }
    iterator erase(const_iterator p) {
        extract(p);
        return nth(p.i);
    }
    iterator erase(const_iterator l, const_iterator r) {
        if (r.i == n) truncate(l.i);
        else if (l != r) {
            auto tail = split_off(r);
            truncate(l.i);
            join(tail);
        }
        return nth(l.i);
    }
    friend int erase_if(BucketList& s, auto pred) {
        int old = s.n;
        s.truncate(std::ranges::remove_if(s, std::ref(pred)).begin().i);
        return old - s.n;
    }
    template<class U = T> friend int erase(BucketList& s, const U& x) {
        // コピー可能な同型のキーは、erase(s, s[i]) に備えて先に保存する。
        std::conditional_t<std::same_as<T,U> && std::copy_constructible<T>, T, const U&> key = x;
        return erase_if(s, [&](const T& y) { return y == key; });
    }
    void append(T x) { emplace_back(std::move(x)); }
    void push_back(T x) { emplace_back(std::move(x)); }
    void push_front(T x) { emplace_front(std::move(x)); }
    void pop_back() { extract(n-1); }
    void pop_front() { extract(0); }
    void extend(std::ranges::input_range auto&& r) { join(BucketList(std::forward<decltype(r)>(r))); }
    void append_range(std::ranges::input_range auto&& r) { extend(std::forward<decltype(r)>(r)); }
    void prepend_range(std::ranges::input_range auto&& r) {
        insert_range(begin(), std::forward<decltype(r)>(r));
    }
    void clear() { *this = {}; }
    bool operator==(const BucketList& b) const { return std::ranges::equal(*this, b); }
    auto operator<=>(const BucketList& b) const {
        auto cmp = [](const T& x, const T& y) {
            if constexpr (std::three_way_comparable<T>) return std::compare_three_way{}(x, y);
            else if (x < y) return std::weak_ordering::less;
            else return y < x ? std::weak_ordering::greater : std::weak_ordering::equivalent;
        };
        return std::lexicographical_compare_three_way(begin(), end(), b.begin(), b.end(), cmp);
    }
};
template<std::ranges::input_range R>
BucketList(R&&) -> BucketList<std::ranges::range_value_t<R>>;
template<std::input_iterator I, std::sentinel_for<I> S>
BucketList(I, S) -> BucketList<std::iter_value_t<I>>;
