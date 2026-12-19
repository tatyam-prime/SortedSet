# C++ 版 SortedSet

| クラス | 用途 | ヘッダ |
|---|---|---|
| [`SortedSet`](#sorted) | 重複を許さない順序付き集合 | [SortedSet.hpp](SortedSet.hpp) |
| [`SortedMultiset`](#sorted) | 重複を許す順序付き多重集合 | [SortedMultiset.hpp](SortedMultiset.hpp) |
| [`BucketList`](#bucketlist) | 任意の位置で挿入・削除・分割・連結ができる列 | [BucketList.hpp](BucketList.hpp) |

どのクラスも `a[k]` で先頭から `k` 番目（0 始まり）の要素を参照できる。`SortedSet` と `SortedMultiset` では、デフォルトで小さい順に並ぶ。

構築の式では、「戻り値の型」欄に作られるオブジェクトの型を示す。

## 使用例

```cpp
#include "SortedSet.hpp"
#include "SortedMultiset.hpp"
#include <iostream>
#include <vector>

int main() {
    std::vector v{4, 1, 3, 1, 2};
    SortedSet s(v);       // 1, 2, 3, 4
    SortedMultiset m(v);  // 1, 1, 2, 3, 4

    std::cout << s[1] << ' ' << m[1] << '\n';           // 2 1
    std::cout << m.lower_bound(3) - m.begin() << '\n';  // 3（3 未満の要素数）
    std::cout << m.erase(1) << '\n';                    // 2（削除した 1 の個数）
    std::cout << erase_if(s, [](int x) { return x % 2 == 0; }) << '\n';  // 2（削除した偶数の個数）
    for (int x : s) std::cout << x << '\n';             // 1 と 3 を 1 行ずつ出力
}
```

<a id="sorted"></a>

## SortedSet / SortedMultiset

```cpp
template<class T, class Comp = std::less<>> class SortedSet;
template<class T, class Comp = std::less<>> class SortedMultiset;
```

| 分類 | 関数・演算子 |
|---|---|
| [構築・容量](#set-construct) | コンストラクタ、`swap`、`size`、`empty`、`key_comp`、`value_comp`、`operator==` |
| [イテレータ・要素アクセス](#set-access) | `begin`、`end`、`rbegin`、`rend`、`front`、`back`、`operator[]` |
| [検索](#set-lookup) | `find`、`contains`、`count`、`lower_bound`、`upper_bound`、`equal_range`、`partition_point` |
| [挿入](#set-insert) | `insert`、`emplace`、`emplace_hint`、`insert_range` |
| [削除・取り出し](#set-erase) | `erase`、`erase_one`、`extract`、`clear` |
| [非メンバ関数](#nonmember-erase-if) | `erase_if` |
| [併合](#set-merge) | `merge` |

### メンバ型

| 名前 | 型 |
|---|---|
| `key_type`, `value_type` | `T` |
| `key_compare`, `value_compare` | `Comp` |
| `size_type` | `std::size_t` |
| `difference_type` | `int` |
| `iterator`, `const_iterator` | 同じ型。参照先は `const T&` |
| `reverse_iterator`, `const_reverse_iterator` | `std::reverse_iterator<iterator>` |

### 計算量とイテレータの無効化

ソート済みの列をバケットに分け、各バケットの要素数を Fenwick Tree で管理する。バケットが分割されたときや空になって取り除かれたときは、バケット数に比例する時間で Fenwick Tree を作り直す。

以下で $\sqrt N$ を含む計算量は、バケット数と各バケットの要素数がともに $\sqrt N$ 程度のときの目安。削除時には空になったバケットだけを取り除くため、大量に削除した後などは偏りが残り、最悪 $O(N)$ 時間かかることがある。

<a id="set-construct"></a>

### 構築・容量

以下では `Set` を `SortedSet<T, Comp>` または `SortedMultiset<T, Comp>`、`s` と `t` をそのオブジェクトとする。$N$ は操作前の `s` の要素数、構築時は入力の要素数とする。$M$ は相手の要素数、または操作の対象となる要素数を表す。

| 式 | 戻り値の型 | 効果 | 計算量 |
|---|---|---|---|
| `Set()`, `Set(cmp)` | `Set` | 空の集合を作る。後者は比較関数を指定する | $O(1)$ 時間 |
| `Set(r)`, `Set(first, last)`, `Set{x, y, ...}` | `Set` | 範囲 `r`、半開区間 `[first, last)`、初期化リストから構築する | 整列済み : $O(N)$ 時間、未整列 : $O(N\log N)$ 時間 |
| `Set(s)` | `Set` | `s` のコピーを作る | $O(N)$ 時間 |
| `Set(std::move(s))` | `Set` | `s` からムーブ構築する | $O(1)$ 時間 |
| `s = t` | `Set&` | `t` をコピー代入し、`s` への参照を返す | $O(N + M)$ 時間 |
| `s = std::move(t)` | `Set&` | `t` をムーブ代入し、`s` への参照を返す | $O(N)$ 時間 |
| `s.swap(t)` | `void` | `s` と `t` の要素と比較関数を交換する | $O(1)$ 時間 |
| `s.size()` | `size_type` | 要素数を返す | $O(1)$ 時間 |
| `s.empty()` | `bool` | 空なら `true` を返す | $O(1)$ 時間 |
| `s.key_comp()`, `s.value_comp()` | `Comp` | 比較関数のコピーを返す | $O(1)$ 時間 |
| `s == t` | `bool` | 対応する要素を `==` で比較し、列として等しいかを返す | $O(\min(N, M))$ 時間 |

範囲からの構築では、最後の引数に比較関数を指定できる。例えば、`SortedSet s(v, std::greater<>{})` と書くと要素が降順に並ぶ。

<a id="set-access"></a>

### イテレータ・要素アクセス

> [!WARNING]
> **挿入・削除・併合により、すべてのイテレータ（`end()` を含む）と要素への参照が無効になり得る。**
> 削除しなかった要素を指すものも取り直すこと。`merge` や `swap` では移動元と移動先の両方が対象となる。  
> 挿入・削除の戻り値に含まれるイテレータはそのまま使える。削除しながら走査するときは `it = s.erase(it)` とし、ループのたびに `s.end()` を取得する。

| 式 | 戻り値の型 | 効果 | 計算量 |
|---|---|---|---|
| `s.begin()`, `s.end()` | `iterator` | 先頭、末尾の次を指すイテレータを返す | $O(1)$ 時間 |
| `s.cbegin()`, `s.cend()` | `const_iterator` | `s.begin()`, `s.end()` と同じ | $O(1)$ 時間 |
| `s.rbegin()`, `s.rend()` | `reverse_iterator` | 逆順にたどる始端、終端を返す | $O(1)$ 時間 |
| `s.crbegin()`, `s.crend()` | `const_reverse_iterator` | `s.rbegin()`, `s.rend()` と同じ | $O(1)$ 時間 |
| `s.front()`, `s.back()` | `const T&` | 先頭、末尾の要素への参照を返す。空でないこと | $O(1)$ 時間 |
| `s[k]` | `const T&` | `k` 番目の要素への参照を返す。$0 \le k < N$ であること | $O(\log N)$ 時間 |

`++it`、`--it` は $O(1)$ 時間。`it + k`、`it - k`、`it - it2` は $O(\log N)$ 時間。
イテレータは [random_access_iterator](https://cpprefjp.github.io/reference/iterator/random_access_iterator.html) として実装されているが、標準のランダムアクセスイテレータが要求する定数時間は保証されない。

<a id="set-lookup"></a>

### 検索

各バケットの末尾の値を二分探索して対象のバケットを決め、その中をもう一度二分探索する。

| 式 | 戻り値の型 | 効果 | 計算量 |
|---|---|---|---|
| `s.lower_bound(x)` | `iterator` | `!cmp(e, x)` を満たす最初の要素 `e` のイテレータを返す | $O(\log N)$ 時間 |
| `s.upper_bound(x)` | `iterator` | `cmp(x, e)` を満たす最初の要素 `e` のイテレータを返す | $O(\log N)$ 時間 |
| `s.equal_range(x)` | `std::pair<iterator, iterator>` | `s.lower_bound(x)` と `s.upper_bound(x)` のペアを返す | $O(\log N)$ 時間 |
| `s.partition_point(pred)` | `iterator` | `pred(e)` が偽になる最初の要素 `e` のイテレータを返す。先頭から順に判定したとき、一度偽になったら以降も偽であること | $O(\log N)$ 時間 |
| `s.find(x)` | `iterator` | `x` と同値な最初の要素のイテレータを返す | $O(\log N)$ 時間 |
| `s.contains(x)` | `bool` | `x` と同値な要素があれば `true` を返す | $O(\log N)$ 時間 |
| `s.count(x)` | `size_type` | `x` と同値な要素の個数を返す | $O(\log N)$ 時間 |

`find`、`lower_bound`、`upper_bound`、`partition_point` は該当要素がなければ `s.end()` を返す。

Python 版の `index()`, `index_right()` に相当する操作は、いずれも $O(\log N)$ 時間で行える。

```cpp
int lt = s.lower_bound(x) - s.begin();  // x 未満の要素数
int le = s.upper_bound(x) - s.begin();  // x 以下の要素数
```

<a id="set-insert"></a>

### 挿入

`s.emplace(args...)` は `s.insert(T(args...))` と同じ。

| 式 | 戻り値の型 | 効果 | 計算量 |
|---|---|---|---|
| `s.insert(x)`, `s.emplace(args...)`（`SortedSet`） | `std::pair<iterator, bool>` | 同値な要素がなければ挿入する。挿入した要素または既存の同値な要素のイテレータと、挿入したかどうかを返す | $O(\sqrt N)$ 時間 |
| `s.insert(x)`, `s.emplace(args...)`（`SortedMultiset`） | `iterator` | 同値な要素の末尾に挿入し、挿入した要素のイテレータを返す | $O(\sqrt N)$ 時間 |
| `s.insert(pos, x)` | `iterator` | `pos` をヒントに `x` を挿入し、挿入した要素または既存の同値な要素のイテレータを返す | $O(\sqrt N)$ 時間 |
| `s.emplace_hint(pos, args...)` | `iterator` | `s.insert(pos, T(args...))` と同じ | $O(\sqrt N)$ 時間 |
| `s.insert(first, last)`, `s.insert({x, y, ...})`, `s.insert_range(r)` | `void` | 範囲内の $M$ 個の要素を順に挿入する | $O(M\sqrt{N + M})$ 時間 |

`pos` の直前に挿入できる場合は、$O(1)$ 回の比較で挿入位置を決める。`SortedSet` では `pos` またはその直前に同値な要素があれば、そのイテレータを返す。`SortedMultiset` では、順序を保てる範囲で `pos` の直前に最も近い位置に挿入する。

範囲挿入では、挿入中に入力側のイテレータが無効にならないようにする。**例えば `s` 自身の要素を追加するときは、先に対象の範囲をコピーしておく。**

<a id="set-erase"></a>

### 削除・取り出し

値を指定するには `s.erase(x)`、先頭から `k` 番目の要素を削除するには `s.erase(s.begin() + k)` を使う。例えば `SortedMultiset s{1, 3, 3, 5}` に対し、`s.erase(3)` は 3 を 2 個とも削除し、`s.erase(s.begin() + 3)` は 5 を削除する。

| 式 | 戻り値の型 | 効果 | 計算量 |
|---|---|---|---|
| `s.erase(pos)` | `iterator` | 指定した 1 要素を削除し、次の要素のイテレータを返す | $O(\sqrt N)$ 時間 |
| `s.erase(first, last)` | `iterator` | 半開区間 `[first, last)` の $M$ 要素を削除し、直後の要素のイテレータを返す | $O(\sqrt N + M)$ 時間 |
| `s.erase(x)` | `size_type` | `x` と同値な要素をすべて削除し、削除した個数 $M$ を返す | $O(\sqrt N + M)$ 時間 |
| `s.erase_one(x)` | `bool` | `SortedMultiset` のみ。`x` と同値な最初の 1 要素を削除して `true` を返す。なければ `false` を返す | $O(\sqrt N)$ 時間 |
| `s.extract(pos)` | `T` | 指定した 1 要素を削除し、その値を返す | $O(\sqrt N)$ 時間 |
| `s.clear()` | `void` | 全要素を削除する | $O(N)$ 時間 |

`erase(pos)` と `extract(pos)` の `pos` は `s` の要素を指すイテレータでなければならない。`[first, last)` は `s` の有効な範囲とする。位置・範囲を指定する `erase` は、削除後に次の要素がなければ `s.end()` を返す。空の範囲を指定したときは `first` を返す。

`erase(x)` と `erase_one(x)` は `x` と同値な要素がなければ検索だけで終わるので、$O(\log N)$ 時間で済む。

<a id="nonmember-erase-if"></a>

### erase_if（非メンバ関数）

| 式 | 戻り値の型 | 効果 | 計算量 |
|---|---|---|---|
| `erase_if(s, pred)` | `size_type` | `pred(e)` が真になる要素 `e` をすべて削除し、削除した個数を返す | $O(N)$ 時間 |

`erase_if` は `std::` を付けずに呼び出す。`pred` は各要素に対して 1 回ずつ呼び出される。判定中に要素やコンテナを変更しないこと。

<a id="set-merge"></a>

### merge

`SortedSet` 同士、`SortedMultiset` 同士で使える。比較関数の型は異なってもよい。`s` と `src` の要素数をそれぞれ $N, M$ とする。

| 式 | 戻り値の型 | 効果 | 計算量 |
|---|---|---|---|
| `s.merge(src)`, `s.merge(std::move(src))` | `void` | `s` の比較関数に従って `src` の要素を `s` に移す。自分自身との併合は何もしない | 比較関数が同じ型で状態を持たない場合 : $O(\min(N + M, N\sqrt{N + M}, M\sqrt{N + M}))$ 時間<br>比較関数の型が異なるか、状態を持つ場合 : $O(M\sqrt{N + M})$ 時間 |

- **`SortedSet`** : `src` の先頭から順に、`s` に同値な要素がなければ移す。移せなかった要素は `src` に残る。
- **`SortedMultiset`** : 全要素を移して `src` を空にする。同値な要素は元から `s` にあったものが先に並ぶ。

#### 使用例

```cpp
#include "SortedSet.hpp"
#include <cassert>

int main() {
    SortedSet a{1, 3}, b{2, 3};
    a.merge(b);
    assert((a == SortedSet{1, 2, 3}));
    assert((b == SortedSet{3}));
}
```

## BucketList

```cpp
template<class T> struct BucketList;
```

`BucketList` は，任意位置の挿入・削除が $O(\sqrt{N})$ 時間 (？)[^bucket-complexity] でできる，`std::deque` のようなデータ構造です．`split` / `join` もできるようにしました．

[^bucket-complexity]: 分割しきい値 $B$ は要素の型ごとに固定で，1 要素の挿入・削除には $O(B + N/B)$ 時間かかります．$O(\sqrt N)$ 時間は，$B$ が $\sqrt N$ 程度のときの目安です．

[構築・要素アクセス](#bucket-access) · [挿入・サイズ変更](#bucket-modifiers) · [分割・連結](#bucket-split) · [削除](#bucket-erase) · [比較](#bucket-compare)

```cpp
#include "BucketList.hpp"
#include <cassert>

int main() {
    BucketList a{1, 2, 3, 2, 4};
    auto [left, right] = a.split(3);  // left = [1, 2, 3], right = [2, 4]
    right.join(left);                 // right = [2, 4, 1, 2, 3], left = []
    right.erase(right.begin() + 1);   // 添字 1 の 4 を削除
    int n = erase(right, 2);          // 値が 2 の要素をすべて削除
    int m = erase_if(right, [](int x) { return x < 3; });
    assert(n == 2 && m == 1 && right == BucketList{3});
}
```

操作前の列の要素数を $N$ とする。構築時は作る列の要素数を $N$ とする。$M$ は相手の列の要素数、挿入・削除する要素数、または `resize` 後の要素数を表す。以下の $O(\sqrt N)$ 時間は、バケットの分割しきい値が $\sqrt N$ 程度のときの目安。

<details>
<summary>分割しきい値と計算量の関係</summary>

分割しきい値 $B$（`BucketList<T>::B`）は $8192 / \sqrt{\mathrm{sizeof}(T)}$ を 64 の倍数に切り上げた定数で、`sizeof(int) == 4` なら 4096 になる。

隣り合う 2 バケットには合計で $B/2$ 個以上の要素があるため、添字によるアクセスには $O(\lceil N/B\rceil)$ 時間かかる。1 要素の挿入・削除ではバケット内の要素の移動に $O(B)$ 時間かかるので、全体で $O(B + N/B)$ 時間となる。

</details>

<a id="bucket-access"></a>

### 構築・要素アクセス

`value_type` は `T`、`size_type` と `difference_type` は `int` である。

`a` が `const` の場合、下表の `T&`、`iterator`、`reverse_iterator` はそれぞれ `const T&`、`const_iterator`、`const_reverse_iterator` になる。

| 式 | 戻り値の型 | 効果 | 計算量 |
|---|---|---|---|
| `BucketList<T>()` | `BucketList<T>` | 空の列を作る | $O(1)$ 時間 |
| `BucketList<T>(N)`, `BucketList(N, x)` | `BucketList<T>` | $N$ 個の要素を値初期化する、または `x` のコピーを $N$ 個並べる。$N \ge 0$ であること | $O(N)$ 時間 |
| `BucketList(r)`, `BucketList(first, last)`, `BucketList{x, y, ...}` | `BucketList<T>` | 範囲 `r`、半開区間 `[first, last)`、初期化リストから順に構築する | $O(N)$ 時間 |
| `BucketList(a)` | `BucketList<T>` | `a` のコピーを作る | $O(N)$ 時間 |
| `BucketList(std::move(a))` | `BucketList<T>` | `a` からムーブ構築する | $O(1)$ 時間 |
| `a = b` | `BucketList<T>&` | `b` をコピー代入し、`a` への参照を返す | $O(N + M)$ 時間 |
| `a = std::move(b)` | `BucketList<T>&` | `b` をムーブ代入し、`a` への参照を返す | $O(N)$ 時間 |
| `a.swap(b)` | `void` | 2 つの列を交換する | $O(1)$ 時間 |
| `a.size()` | `int` | 要素数を返す | $O(1)$ 時間 |
| `a.empty()` | `bool` | 空なら `true` を返す | $O(1)$ 時間 |
| `a.front()`, `a.back()` | `T&` | 先頭、末尾の要素への参照を返す。空でないこと | $O(1)$ 時間 |
| `a[i]` | `T&` | 添字 `i` の要素への参照を返す。範囲内であること | $O(\sqrt N)$ 時間 |
| `a.begin()`, `a.end()` | `iterator` | 先頭、末尾の次を指すイテレータを返す | $O(1)$ 時間 |
| `a.cbegin()`, `a.cend()` | `const_iterator` | 読み取り専用の始端、終端を返す | $O(1)$ 時間 |
| `a.rbegin()`, `a.rend()` | `reverse_iterator` | 逆順にたどる始端、終端を返す | $O(1)$ 時間 |
| `a.crbegin()`, `a.crend()` | `const_reverse_iterator` | 逆順にたどる読み取り専用の始端、終端を返す | $O(1)$ 時間 |

`BucketList a(3, 7)` は `[7, 7, 7]`、`BucketList b{3, 7}` は `[3, 7]` を作る。

各イテレータは列全体での添字を持つため、`it - it2` は $O(1)$ 時間で求められる。
`it + k` や `it - k` には、現在位置からたどったバケット数に比例する時間がかかる。
イテレータは [random_access_iterator](https://cpprefjp.github.io/reference/iterator/random_access_iterator.html) として実装されているが、標準のランダムアクセスイテレータが要求する定数時間は保証されない。

> [!WARNING]
> **挿入・削除・サイズ変更・分割・連結により、すべてのイテレータ（`end()` を含む）と要素への参照が無効になり得る。**
> 分割後は、返された 2 つの列からイテレータを取り直すこと。`join` や `swap` では両方の列が対象となる。  
> 挿入・削除の戻り値に含まれるイテレータはそのまま使える。削除しながら走査するときは `it = a.erase(it)` とし、ループのたびに `a.end()` を取得する。

<a id="bucket-modifiers"></a>

### 挿入・サイズ変更

挿入位置は添字 `i`（$0 \le i \le N$）または `a` のイテレータ `pos` で指定する。

| 式 | 戻り値の型 | 効果 | 計算量 |
|---|---|---|---|
| `a.insert(i, x)`, `a.insert(pos, x)` | `iterator` | 指定位置の直前に `x` を挿入し、挿入した要素のイテレータを返す | $O(\sqrt N)$ 時間 |
| `a.emplace(i, args...)`, `a.emplace(pos, args...)` | `iterator` | 指定位置の直前に `args...` から要素を構築し、そのイテレータを返す | $O(\sqrt N)$ 時間 |
| `a.emplace_front(args...)`, `a.emplace_back(args...)` | `T&` | 先頭、末尾に `args...` から要素を構築し、その要素への参照を返す | $O(\sqrt N)$ 時間 |
| `a.push_front(x)` | `void` | 先頭に `x` を追加する | $O(\sqrt N)$ 時間 |
| `a.push_back(x)`, `a.append(x)` | `void` | 末尾に `x` を追加する | $O(\sqrt N)$ 時間 |
| `a.insert_range(pos, r)` | `iterator` | `pos` の直前に `r` を挿入し、挿入した先頭要素のイテレータを返す。`r` が空なら元の位置を指すイテレータを返す | $O(\sqrt N + M)$ 時間 |
| `a.prepend_range(r)` | `void` | 先頭に `r` を挿入する | $O(\sqrt N + M)$ 時間 |
| `a.append_range(r)`, `a.extend(r)` | `void` | 末尾に `r` を追加する | $O(\sqrt N + M)$ 時間 |
| `a.resize(M)`, `a.resize(M, x)` | `void` | 要素数を $M$ にする。余分な末尾を削り、不足分は値初期化するか `x` で埋める。$M \ge 0$ であること | $O(\sqrt N + \lvert M - N\rvert)$ 時間 |

範囲挿入では、挿入中に入力側のイテレータが無効にならないようにする。**例えば `a` 自身の要素を追加するときは、先に対象の範囲をコピーしておく。**

<a id="bucket-split"></a>

### split / join

| 式 | 戻り値の型 | 効果 | 計算量 |
|---|---|---|---|
| `a.split(k)` | `std::pair<BucketList<T>, BucketList<T>>` | 先頭の $k$ 要素と残りに分ける。分割後 `a` は空になる。 | $O(\sqrt N)$ 時間 |
| `a.split(pos)` | `std::pair<BucketList<T>, BucketList<T>>` | `pos` より前と `pos` 以降に分ける。分割後 `a` は空になる。 | $O(\sqrt N)$ 時間 |
| `a.join(b)`, `a.join(std::move(b))` | `void` | `b` の全要素を `a` の末尾に移し、`b` を空にする。`a.join(a)` は何もしない | $O(\sqrt N + \sqrt M)$ 時間 |

<a id="bucket-erase"></a>

### 削除

`i` は要素の添字、`pos` は要素を指すイテレータとする。`first` と `last` は `a` の有効な半開区間 `[first, last)` を表すイテレータとする。

| 式 | 戻り値の型 | 効果 | 計算量 |
|---|---|---|---|
| `a.extract(i)`, `a.extract(pos)` | `T` | 指定した要素を削除し、その値を返す | $O(\sqrt N)$ 時間 |
| `a.pop_front()` | `void` | 列の先頭を削除する | $O(\sqrt N)$ 時間 |
| `a.pop_back()` | `void` | 列の末尾を削除する | 償却 $O(1)$ 時間 |
| `a.erase(pos)` | `iterator` | 1 要素を削除し、次の要素のイテレータを返す。末尾なら `a.end()` を返す | $O(\sqrt N)$ 時間 |
| `a.erase(first, last)` | `iterator` | `[first, last)` を削除し、直後の要素のイテレータを返す。直後の要素がなければ `a.end()` を返す | $O(\sqrt N + M)$ 時間 |
| `a.clear()` | `void` | 全要素を削除する | $O(N)$ 時間 |
| `erase(a, x)` | `int` | `x` と等しい要素をすべて削除し、削除した個数を返す | $O(N)$ 時間 |
| `erase_if(a, pred)` | `int` | `pred(e)` が真になる要素 `e` をすべて削除し、削除した個数を返す | $O(N)$ 時間 |

<a id="bucket-compare"></a>

### 比較

| 式 | 戻り値の型 | 効果 | 計算量 |
|---|---|---|---|
| `a == b` | `bool` | 対応する要素を `==` で比較し、列として等しいかを返す | $O(\min(N, M))$ 時間 |
| `a <=> b` | `std::compare_three_way_result_t<T>` または `std::weak_ordering` | 辞書順で比較する。`T` が三方比較に対応しない場合は `<` で比較し、`std::weak_ordering` を返す | $O(\min(N, M))$ 時間 |
