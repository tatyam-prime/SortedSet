#include "../cpp/BucketList.hpp"
#include "../cpp/SortedMultiset.hpp"
#include "../cpp/SortedSet.hpp"
#include <cassert>
#include <utility>

template<class C> void check() {
    C src{3, 1, 2, 1};
    const auto expected = src;
    C moved(std::move(src));
    assert(moved == expected);
    assert(src.empty() == (src.begin() == src.end()));

    C dst{4, 5};
    dst = std::move(moved);
    assert(dst == expected);
    assert(moved.empty() == (moved.begin() == moved.end()));
}

int main() {
    check<SortedSet<int>>();
    check<SortedMultiset<int>>();
    check<BucketList<int>>();
}
