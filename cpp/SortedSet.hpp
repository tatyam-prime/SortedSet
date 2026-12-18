#include <algorithm>
#include <cmath>
#include <compare>
#include <concepts>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <ranges>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

// https://github.com/tatyam-prime/SortedSet/blob/main/cpp/SortedSet.hpp
template<class T, class Comp = std::less<>>
class SortedSet {
    template<class, class> friend class SortedSet;
    // バケット数を K とし、max(32, SCALE * K / sizeof(T)) 要素を超えたら二分する。
    static constexpr std::size_t MIN_LIMIT = 32, SCALE = 4;
    using V = std::vector<T>;
    struct Bucket {
        V v;
        [[no_unique_address]] std::conditional_t<std::is_arithmetic_v<T>, T, std::monostate> hi{};
        void refresh() { if constexpr (std::is_arithmetic_v<T>) hi = v.back(); }
        decltype(auto) last() const {
            if constexpr (std::is_arithmetic_v<T>) return hi;
            else return v.back();
        }
    };
    [[no_unique_address]] Comp cmp;
    std::vector<Bucket> a;
    int n = 0;

    void build(V v) {
        a.clear();
        n = std::ssize(v);
        auto b = std::max(MIN_LIMIT, std::size_t(std::sqrt(n * SCALE / sizeof(T))));
        for (auto part : v | std::views::as_rvalue | std::views::chunk(b))
            a.push_back({std::ranges::to<V>(part)});
        for (auto& bucket : a) bucket.refresh();
    }
    auto keys() { return a | std::views::transform(&Bucket::v) | std::views::join; }
public:
    using key_type = T;
    using value_type = T;
    using key_compare = Comp;
    using value_compare = Comp;
    using size_type = std::size_t;
    using difference_type = int;
    // ++, --, * は O(1)。ジャンプと差は通過するバケット数に比例。
    struct iterator {
        using value_type = T;
        using difference_type = int;
        using iterator_category = std::random_access_iterator_tag;
        const SortedSet* s{};
        int i{}, j{};
        auto operator<=>(const iterator&) const = default;
        const T& operator*() const {
            if constexpr (std::same_as<T, bool>) {
                static constexpr bool v[]{false,true};
                return v[s->a[i].v[j]];
            } else return s->a[i].v[j];
        }
        const T* operator->() const { return std::addressof(**this); }
        const T& operator[](int k) const { return *(*this + k); }
        iterator& operator++() {
            if (++j == std::ssize(s->a[i].v)) ++i, j = 0;
            return *this;
        }
        iterator& operator--() {
            if (--j < 0) j = std::ssize(s->a[--i].v) - 1;
            return *this;
        }
        iterator operator++(int) { auto t = *this; ++*this; return t; }
        iterator operator--(int) { auto t = *this; --*this; return t; }
        iterator& operator+=(int k) {
            j += k;
            while (j < 0) j += std::ssize(s->a[--i].v);
            while (i < std::ssize(s->a) && j >= std::ssize(s->a[i].v)) j -= std::ssize(s->a[i++].v);
            return *this;
        }
        iterator& operator-=(int k) { return *this += -k; }
        iterator operator+(int k) const { auto t = *this; return t += k; }
        iterator operator-(int k) const { return *this + -k; }
        friend iterator operator+(int k, iterator it) { return it += k; }
        int operator-(iterator t) const {
            if (i < t.i) return -(t - *this);
            if (i && !t.i && i == std::ssize(s->a)) return s->n - t.j;
            int d = j - t.j;
            for (int h = t.i; h < i; ++h) d += std::ssize(s->a[h].v);
            return d;
        }
    };
    using const_iterator = iterator;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = reverse_iterator;

    SortedSet() = default;
    explicit SortedSet(Comp c) : cmp(std::move(c)) {}
    SortedSet(const SortedSet&) = default;
    SortedSet(SortedSet&& s) noexcept(std::is_nothrow_move_constructible_v<Comp>)
        : cmp(std::move(s.cmp)), a(std::move(s.a)), n(std::exchange(s.n, 0)) {}
    SortedSet& operator=(SortedSet s) noexcept(std::is_nothrow_swappable_v<Comp>) {
        swap(s);
        return *this;
    }
    void swap(SortedSet& s) noexcept(std::is_nothrow_swappable_v<Comp>) {
        using std::swap;
        swap(cmp, s.cmp);
        a.swap(s.a);
        std::swap(n, s.n);
    }
    template<std::ranges::input_range R> requires (!std::same_as<std::remove_cvref_t<R>, SortedSet>)
    explicit SortedSet(R&& r, Comp c = {}) : cmp(c) {
        auto v = std::ranges::to<V>(std::forward<R>(r));
        if (!std::ranges::is_sorted(v, cmp)) std::ranges::sort(v, cmp);
        auto eq = [&](const T& x, const T& y) { return !cmp(x,y) && !cmp(y,x); };
        v.erase(std::ranges::unique(v, eq).begin(), v.end());
        build(std::move(v));
    }
    template<std::input_iterator I, std::sentinel_for<I> S>
    SortedSet(I first, S last, Comp c = {}) : SortedSet(std::ranges::subrange(std::move(first), last), c) {}
    SortedSet(std::initializer_list<T> v, Comp c = {}) : SortedSet(std::views::all(v), c) {}

    size_type size() const { return n; }
    bool empty() const { return !n; }
    void clear() { a.clear(); n = 0; }
    Comp key_comp() const { return cmp; }
    Comp value_comp() const { return cmp; }
    iterator begin() const { return {this, 0, 0}; }
    iterator end() const { return {this, int(a.size()), 0}; }
    iterator cbegin() const { return begin(); }
    iterator cend() const { return end(); }
    reverse_iterator rbegin() const { return reverse_iterator(end()); }
    reverse_iterator rend() const { return reverse_iterator(begin()); }
    reverse_iterator crbegin() const { return rbegin(); }
    reverse_iterator crend() const { return rend(); }
    const T& front() const { return *begin(); }
    const T& back() const { return *rbegin(); }
    bool operator==(const SortedSet& s) const { return std::ranges::equal(*this, s); }
    const T& operator[](size_type k) const { return *nth(k); }

private:
    iterator nth(size_type k) const {
        if (k >= size()) return end();
        return k < size()/2 ? begin() + int(k) : end() - int(size()-k);
    }
public:
    iterator partition_point(auto pred) const {
        auto b = std::ranges::partition_point(a, std::ref(pred), &Bucket::last);
        if (b == a.end()) return end();
        auto it = std::ranges::partition_point(b->v, std::ref(pred));
        return {this, int(b-a.begin()), int(it-b->v.begin())};
    }
    iterator lower_bound(const T& x) const {
        return partition_point([&](const T& e) { return cmp(e, x); });
    }
    iterator upper_bound(const T& x) const {
        return partition_point([&](const T& e) { return !cmp(x, e); });
    }
    std::pair<iterator, iterator> equal_range(const T& x) const {
        auto l = lower_bound(x), r = l;
        if (r != end() && !cmp(x, *r)) ++r;
        return {l, r};
    }
    iterator find(const T& x) const {
        auto t = lower_bound(x);
        return t != end() && cmp(x, *t) ? end() : t;
    }
    bool contains(const T& x) const { return find(x) != end(); }
    size_type count(const T& x) const { return contains(x); }

private:
    iterator put(iterator t, T&& x) {
        if (a.empty()) a.emplace_back();
        else if (!t.j && t.i) t.j = std::ssize(a[--t.i].v);
        auto& v = a[t.i].v;
        v.insert(v.begin()+t.j, std::move(x));
        ++n;
        if (v.size() > std::max(MIN_LIMIT, a.size() * SCALE / sizeof(T))) {
            int h = std::ssize(v)/2;
            auto tail = v | std::views::drop(h) | std::views::as_rvalue | std::ranges::to<V>();
            v.erase(v.begin()+h, v.end());
            a.insert(a.begin()+t.i+1, Bucket{std::move(tail)});
            a[t.i].refresh();
            a[t.i+1].refresh();
            if (t.j >= h) ++t.i, t.j -= h;
        } else a[t.i].refresh();
        return t;
    }
public:
    std::pair<iterator, bool> insert(T&& x) {
        auto t = lower_bound(x);
        if (t != end() && !cmp(x, *t)) return {t, false};
        return {put(t, std::move(x)), true};
    }
    auto insert(const T& x) { return insert(T(x)); }
    iterator insert(iterator pos, T x) {
        if (pos != end() && !cmp(x, *pos))
            return cmp(*pos, x) ? insert(std::move(x)).first : pos;
        if (pos != begin()) {
            auto prev = std::prev(pos);
            if (!cmp(*prev, x)) return cmp(x, *prev) ? insert(std::move(x)).first : prev;
        }
        return put(pos, std::move(x));
    }
    auto emplace(auto&&... x) { return insert(T(std::forward<decltype(x)>(x)...)); }
    auto emplace_hint(iterator pos, auto&&... x) { return insert(pos, T(std::forward<decltype(x)>(x)...)); }
    template<std::input_iterator I, std::sentinel_for<I> S>
    void insert(I first, S last) { for (; first != last; ++first) insert(*first); }
    void insert_range(std::ranges::input_range auto&& r) { std::ranges::copy(r, std::inserter(*this, end())); }
    void insert(std::initializer_list<T> v) { insert_range(v); }

    // 移せなかった要素は src に残す。同じ順序の大きな集合どうしなら線形時間。
    template<class C> void merge(SortedSet<T,C>& src) {
        if (src.empty()) return;
        if constexpr (std::same_as<C,Comp>) { if (this == &src) return; }
        bool by_key = src.size() <= a.size();
        bool swapped = false;
        if constexpr (std::same_as<C,Comp> && std::is_empty_v<C>) {
            if (size() < src.size() && size() <= src.a.size()) {
                a.swap(src.a);
                std::swap(n, src.n);
                if (src.empty()) return;
                swapped = true;
            }
        } else by_key = by_key || std::ranges::adjacent_find(src, std::not_fn(cmp)) != src.end();
        V keep;
        if (by_key || swapped) {
            for (auto&& x : src.keys()) {
                auto [it, inserted] = insert(std::move(x));
                if (inserted) continue;
                if (swapped) { // 同値なら元の移動先の要素を優先する。
                    auto& b = a[it.i];
                    std::ranges::swap(x, b.v[it.j]);
                    b.refresh();
                }
                keep.push_back(std::move(x));
            }
        } else {
            V v;
            v.reserve(size() + src.size());
            auto r = keys();
            auto i = r.begin();
            for (auto&& x : src.keys()) {
                while (i != r.end() && cmp(*i, x)) v.push_back(std::move(*i++));
                (i != r.end() && !cmp(x, *i) ? keep : v).push_back(std::move(x));
            }
            std::ranges::move(i, r.end(), std::back_inserter(v));
            build(std::move(v));
        }
        src.build(std::move(keep));
    }
    template<class C> void merge(SortedSet<T,C>&& src) { merge(src); }

private:
    iterator cut(iterator t, int stop) {
        auto& v = a[t.i].v;
        v.erase(v.begin()+t.j, v.begin()+stop);
        n -= stop - t.j;
        if (v.empty()) a.erase(a.begin()+t.i);
        else {
            a[t.i].refresh();
            if (t.j == std::ssize(v)) ++t.i, t.j = 0;
        }
        return t;
    }
public:
    iterator erase(iterator t) { return cut(t, t.j+1); }
    iterator erase(iterator l, iterator r) {
        if (l == r) return l;
        if (l.i == r.i) return cut(l, r.j);
        n -= r-l;
        if (l.j) {
            auto& v = a[l.i++].v;
            v.erase(v.begin()+l.j, v.end());
            a[l.i-1].refresh();
        }
        if (r.j) {
            auto& v = a[r.i].v;
            v.erase(v.begin(), v.begin()+r.j);
        }
        a.erase(a.begin()+l.i, a.begin()+r.i);
        return {this, l.i, 0};
    }
    size_type erase(const T& x) {
        auto it = find(x);
        if (it == end()) return 0;
        erase(it);
        return 1;
    }
    friend size_type erase_if(SortedSet& s, auto pred) {
        auto old = s.size();
        for (auto& b : s.a) {
            s.n -= std::erase_if(b.v, [&](const T& x) { return std::invoke(pred, x); });
            if (!b.v.empty()) b.refresh();
        }
        std::erase_if(s.a, [](const Bucket& b) { return b.v.empty(); });
        return old - s.size();
    }
    T extract(iterator t) { // 要素を取り除き、値を返す
        T x = std::move(a[t.i].v[t.j]);
        erase(t);
        return x;
    }
};
template<std::ranges::input_range R, class C = std::less<>>
    requires std::indirect_strict_weak_order<C, std::ranges::iterator_t<R>>
SortedSet(R&&, C = {}) -> SortedSet<std::ranges::range_value_t<R>, C>;
template<std::input_iterator I, std::sentinel_for<I> S, class C = std::less<>>
SortedSet(I, S, C = {}) -> SortedSet<std::iter_value_t<I>, C>;
