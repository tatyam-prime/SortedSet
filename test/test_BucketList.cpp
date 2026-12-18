#include "../cpp/BucketList.hpp"
#include <cassert>

int main() {
    BucketList a{10, 20, 30};
    assert(a.nth(-1) == a.end());
    assert(a.nth(0) == a.begin());
    assert(a.nth(a.size()) == a.end());
    assert(a.split(-1).empty());
    assert((a == BucketList{10, 20, 30}));

    auto tail = a.split(2);
    assert((a == BucketList{10, 20}) && tail == BucketList{30});
    a.join(tail);
    a.insert(a.size(), 40);
    assert(a.pop() == 40);
    assert(a.pop(0) == 10);
    auto it = a.erase(0);
    assert(it == a.begin() && *it == 30);
    a.pop_back();
    assert(a.empty() && a.nth(-1) == a.end());
}
