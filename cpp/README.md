# C++ 版 SortedSet

| クラス | 用途 | ヘッダ |
|---|---|---|
| [`SortedSet`](#sorted) | 同値な要素を 1 個だけ保持する順序付き集合 | [SortedSet.hpp](SortedSet.hpp) |
| [`SortedMultiset`](#sorted) | 同値な要素を複数保持できる順序付き多重集合 | [SortedMultiset.hpp](SortedMultiset.hpp) |
| [`BucketList`](#bucketlist) | 任意の位置で挿入・削除・分割・連結ができる列 | [BucketList.hpp](BucketList.hpp) |

## 使用例

```cpp
#include "SortedSet.hpp"
#include "SortedMultiset.hpp"
#include <iostream>
#include <ranges>
#include <vector>

int main() {
    std::vector v{4, 1, 3, 1, 2};
    auto s = v | std::ranges::to<SortedSet>();       // 1, 2, 3, 4
    auto m = v | std::ranges::to<SortedMultiset>();  // 1, 1, 2, 3, 4

    std::cout << s[1] << ' ' << m[1] << '\n';
    std::cout << m.lower_bound(3) - m.begin() << '\n';  // 3 未満の要素数
    std::cout << erase(m, 1) << '\n';
    std::cout << erase_if(s, [](int x) { return x % 2 == 0; }) << '\n';
    for (int x : s) std::cout << x << '\n';
}
```

**出力**

```text
2 1
3
2
2
1
3
```

<a id="sorted"></a>

## SortedSet / SortedMultiset

```cpp
template<class T, class Comp = std::less<>> class SortedSet;
template<class T, class Comp = std::less<>> class SortedMultiset;
```

要素型 `T` と比較関数の型 `Comp` を指定する。デフォルトは昇順。比較関数 `cmp` は狭義弱順序を定めるものとし、`!cmp(x, y) && !cmp(y, x)` のとき `x` と `y` を**同値**と呼ぶ。検索・挿入・キーによる削除ではこの同値性を使う。

| 分類 | 関数・演算子 |
|---|---|
| [構築・容量](#set-construct) | コンストラクタ、`size`、`empty`、`key_comp`、`value_comp`、`operator==` |
| [イテレータ・要素アクセス](#set-access) | `begin`、`end`、`rbegin`、`rend`、`front`、`back`、`nth`、`operator[]` |
| [検索](#set-lookup) | `find`、`contains`、`count`、`lower_bound`、`upper_bound`、`equal_range` |
| [挿入](#set-insert) | `insert`、`emplace`、`emplace_hint`、`insert_range` |
| [削除・取り出し](#set-erase) | `erase`、`erase_one`、`extract`、`clear` |
| [非メンバ関数](#nonmember-erase) | [`erase`](#nonmember-erase)、[`erase_if`](#nonmember-erase-if) |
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

ソート済みの列を複数のバケットに分けて管理する。要素数を $N$、バケット数を $K$、最大のバケットの要素数を $L$ とする。$M$ は入力範囲や相手のコンテナの要素数、$D$ は削除数を表す。要素の比較・移動・破棄などは定数時間とする。以下では $\log N$ を $\log_2(N+2)$ の意味で使う。

挿入時にバケットの要素数が `max(32, 4 * K / sizeof(T))` を超えると二分し、削除時には空になったバケットを取り除く。$K$ と $L$ がともに $\sqrt N$ 程度なら、1 要素の挿入・削除は $O(\sqrt N)$ 時間。大量に削除した直後などはバケットの偏りが残るため、以下では $K$ と $L$ を使って上界を示す。

> [!WARNING]
> **挿入・削除・併合により、すべてのイテレータ（`end()` を含む）と要素への参照が無効になり得る。**
> 削除しなかった要素を指すものも取り直す。`merge` では移動元と移動先の両方が対象となる。
>
> 挿入・削除の戻り値に含まれるイテレータはそのまま使える。削除しながら走査するときは `it = s.erase(it)` とし、ループのたびに `s.end()` を取得する。

<a id="set-construct"></a>

### 構築・容量

以下では `S` を `SortedSet<T, Comp>` または `SortedMultiset<T, Comp>`、`s` をそのオブジェクトとする。

| 式 | 効果・戻り値 | 計算量 |
|---|---|---|
| `S()`, `S(cmp)` | 空の集合を作る。後者は比較関数を指定する | $O(1)$ |
| `S(r)`, `S(first, last)`, `S{x, y, ...}` | 入力範囲、半開区間 `[first, last)`、初期化リストから構築する | 下記参照 |
| `S(s)`, `S(std::move(s))` | コピー構築、ムーブ構築 | コピーは $O(N)$、ムーブは $O(1)$ |
| `s = t`, `s = std::move(t)` | コピー代入、ムーブ代入。どちらも `s` への参照を返す | コピーは $O(N+M)$、ムーブは $O(N+1)$ |
| `s.size()`, `s.empty()` | 要素数、空かどうかを返す | $O(1)$ |
| `s.key_comp()`, `s.value_comp()` | 比較関数のコピーを返す | $O(1)$ |
| `s == t` | 対応する要素を `==` で比較し、列として等しいかを返す | $O(1+\min(N,M))$ |

範囲からの構築では最後の引数に比較関数を指定できる。例えば `SortedSet(v, std::greater<>{})` は降順の集合を作る。
入力が指定した順に並んでいれば $O(M)$ 時間。それ以外では `SortedSet` は `std::ranges::sort` で $O(M\log M)$ 時間、`SortedMultiset` は `std::ranges::stable_sort` で通常 $O(M\log M)$ 時間、作業領域が不足すると $O(M\log^2 M)$ 時間かかる。
`SortedSet` では同値な要素のどれが残るかは未指定。`SortedMultiset` では同値な要素の入力順が保たれる。

<a id="set-access"></a>

### イテレータ・要素アクセス

| 式 | 効果・戻り値 | 計算量 |
|---|---|---|
| `s.begin()`, `s.end()` | 先頭の要素、末尾の次を指すイテレータを返す | $O(1)$ |
| `s.rbegin()`, `s.rend()` | 逆順にたどる始端、終端を返す | $O(1)$ |
| `s.cbegin()`, `s.cend()`, `s.crbegin()`, `s.crend()` | 対応する読み取り専用イテレータを返す | $O(1)$ |
| `s.front()`, `s.back()` | 先頭、末尾の要素への参照を返す。空でないこと | $O(1)$ |
| `s.nth(k)` | 0 始まりで `k` 番目のイテレータ。`k >= s.size()` なら `s.end()` | $O(K+1)$ |
| `s[k]` | `*s.nth(k)` と同じ。`0 <= k < s.size()` であること | $O(K+1)$ |

`nth` は近い側の端からバケットをたどる。末尾の要素は `s.back()` または `s.end()[-1]` で参照できる。

イテレータはランダムアクセスの演算に対応する。`*it`、`++it`、`--it`、`s.end() - s.begin()` は $O(1)$ 時間。任意の位置への移動や 2 点間の差は通過するバケット数に比例し、最悪 $O(K+1)$ 時間かかる。標準のランダムアクセスイテレータが要求する定数時間は保証しない。

<a id="set-lookup"></a>

### 検索

| 式 | 戻り値 | 計算量 |
|---|---|---|
| `s.lower_bound(x)` | `!cmp(e, x)` を満たす最初の要素 `e` のイテレータ | $O(\log N)$ |
| `s.upper_bound(x)` | `cmp(x, e)` を満たす最初の要素 `e` のイテレータ | $O(\log N)$ |
| `s.equal_range(x)` | `lower_bound(x)` と `upper_bound(x)` のペア | $O(\log N)$ |
| `s.find(x)` | `x` と同値な最初の要素のイテレータ | $O(\log N)$ |
| `s.contains(x)` | `x` と同値な要素があるか | $O(\log N)$ |
| `s.count(x)` | `x` と同値な要素数 | `SortedSet` は $O(\log N)$、`SortedMultiset` は $O(\log N + K)$ |

`find`、`lower_bound`、`upper_bound` は該当要素がなければ `s.end()` を返す。昇順の場合、`s.lower_bound(x) - s.begin()` で `x` 未満の個数、`s.upper_bound(x) - s.begin()` で `x` 以下の個数が求まる。イテレータの差を含むので最悪 $O(\log N + K)$ 時間かかる。

<a id="set-insert"></a>

### 挿入

| 式 | 効果・戻り値 |
|---|---|
| `s.insert(x)`, `s.emplace(args...)` | `x` または `T(args...)` を 1 個挿入する。戻り値は下記参照 |
| `s.insert(pos, x)` | `pos` をヒントに挿入し、挿入した要素または既存の同値な要素のイテレータを返す |
| `s.emplace_hint(pos, args...)` | `SortedMultiset` のみ。`s.insert(pos, T(args...))` と同じ |
| `s.insert(first, last)`, `s.insert({x, y, ...})`, `s.insert_range(r)` | 指定範囲の要素を順に挿入する。戻り値は `void` |

- **`SortedSet`**　`insert(x)` と `emplace` は `std::pair<iterator, bool>` を返す。第 1 要素は挿入した要素または既存の同値な要素を指し、第 2 要素は新しく挿入したときだけ `true`。ヒントは無視する。
- **`SortedMultiset`**　`insert(x)` と `emplace` は同値な要素の末尾に挿入し、挿入した要素のイテレータを返す。ヒント付きでは順序を保てる範囲で `pos` の直前に最も近い位置に挿入する。
- **計算量**　1 個の挿入は $O(K+L+1)$。範囲の挿入は各要素の挿入時間の合計。

<a id="set-erase"></a>

### 削除・取り出し

| 式 | 効果・戻り値 | 計算量 |
|---|---|---|
| `s.erase(pos)` | 指定した 1 要素を削除し、次の要素のイテレータを返す | $O(K+L)$ |
| `s.erase(first, last)` | 半開区間 `[first, last)` を削除し、削除した範囲の直後を指すイテレータを返す | $O(K+L+D)$ |
| `s.erase(x)` | `x` と同値な全要素を削除し、削除数を返す。[非メンバ版](#nonmember-erase)もある | $O(K+L+D)$ |
| `s.erase_one(x)` | `SortedMultiset` のみ。`x` と同値な最初の 1 要素を削除し、削除できたかを返す | $O(K+L)$ |
| `s.extract(pos)` | 指定した 1 要素を削除し、値を `T` で返す | $O(K+L)$ |
| `s.clear()` | 全要素を削除する。戻り値は `void` | $O(N)$ |

`pos` は `s` の要素を指すこと。`[first, last)` は `s` の有効な範囲とする。位置・範囲を指定する `erase` は、削除後に次の要素がなければ `s.end()` を返す。空の範囲を指定したときは `first` を返す。

<a id="nonmember-erase"></a>

### erase（非メンバ関数）

```cpp
// S は SortedSet<T, Comp> または SortedMultiset<T, Comp>
friend size_type erase(S& s, const T& x);
```

- **効果**　`s.erase(x)` と同じ。比較関数に関して `x` と同値な要素をすべて削除する。`T` の `operator==` は不要。
- **戻り値**　削除した要素数。`SortedSet` では 0 または 1。`SortedMultiset` で 1 個だけ削除するには `s.erase_one(x)` を使う。
- **計算量**　$O(K+L+D)$。同値な要素がないときは $O(\log N)$。
- **呼び出し方**　`erase` と `erase_if` は引数依存の名前探索（ADL）で見つかる。`std::` を付けずに呼び出す。

<a id="nonmember-erase-if"></a>

### erase_if（非メンバ関数）

```cpp
friend size_type erase_if(S& s, auto pred);
```

- **効果**　`std::invoke(pred, e)` が真になる要素 `e` をすべて削除する。残る要素の相対順序を保つ。
- **要件**　`pred` は `const T&` を受け取って真偽を判定できること。判定中に要素やコンテナを変更しないこと。
- **戻り値**　削除した要素数。空のときは 0。
- **計算量**　述語の呼び出しはちょうど $N$ 回。各バケット内で残す要素を詰め、最後に空のバケットをまとめて取り除くため、述語が定数時間なら全体で $O(N)$ 時間。

**例**　10 で割った商が等しい整数を同値とみなす多重集合で、キーによる削除と条件による削除を使い分ける。

```cpp
#include "SortedMultiset.hpp"
#include <cassert>

int main() {
    auto cmp = [](int x, int y) { return x / 10 < y / 10; };
    SortedMultiset<int, decltype(cmp)> m({12, 10, 21, 20, 23}, cmp);

    auto n = erase(m, 19);  // 12 と 10 を削除
    auto k = erase_if(m, [](int x) { return x % 2 == 0; });  // 20 を削除
    assert(n == 2 && k == 1);
    assert(m.size() == 2 && m[0] == 21 && m[1] == 23);
}
```

<a id="set-merge"></a>

### merge

```cpp
template<class C> void merge(SortedSet<T, C>& src);       // SortedSet
template<class C> void merge(SortedMultiset<T, C>& src);  // SortedMultiset
```

`s.merge(src)` は `src` の要素を `s` の比較関数に従って移す。右辺値も渡せる。自分自身との併合は何もしない。

| 移動先 | 併合後の状態 |
|---|---|
| `SortedSet` | `s` に同値な要素がすでにあれば、移せなかった要素は `src` に残る |
| `SortedMultiset` | 全要素を移して `src` を空にする。同値な要素は元から `s` にあったものが先に並ぶ |

**計算量**　$M > K$ で移動元が移動先の順に整列済みなら $O(N+M)$。`SortedSet` では移動先の比較で移動元に同値な要素がないことも必要。それ以外では $O(M)$ に各要素の挿入時間を加えた時間がかかる。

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

[BucketList.hpp](BucketList.hpp) で定義する。任意の位置での挿入・削除、列の分割・連結ができるコンテナ。

```cpp
template<class T> struct BucketList;
```

[構築・要素アクセス](#bucket-access) · [挿入・サイズ変更](#bucket-modifiers) · [分割・連結](#bucket-split) · [削除](#bucket-erase) · [検索・比較](#bucket-search)

列 `a` の要素数を $N$、バケット数を $K$、入力範囲や相手の列の要素数を $M$ とする。
分割しきい値 $B$（`BucketList<T>::B`）は $8192 / \sqrt{\mathrm{sizeof}(T)}$ を 64 の倍数に切り上げた値。
隣り合う 2 バケットには合計で $B/2$ 個以上の要素があるので、$K$ は $O(1 + N/B)$ となる。

<a id="bucket-access"></a>

### 構築・要素アクセス

`value_type` は `T`、`size_type` と `difference_type` は `int`。添字は 0 始まりで、負の添字には $N$ を加える。例えば `a[-1]` は末尾の要素を指す。

| 式 | 効果・戻り値 | 計算量 |
|---|---|---|
| `BucketList<T>()` | 空の列を作る | $O(1)$ |
| `BucketList<T>(m)`, `BucketList(m, x)` | `m` 個の要素を値初期化する、または `x` のコピーを `m` 個並べる。`m >= 0` であること | $O(m)$ |
| `BucketList(r)`, `BucketList(first, last)`, `BucketList{x, y, ...}` | 範囲 `r`、半開区間 `[first, last)`、初期化リストから順に構築する | $O(M)$ |
| `a.copy()`, `BucketList(a)` | `a` のコピーを返す | $O(N)$ |
| `BucketList(std::move(a))` | `a` の全要素を引き継いで構築し、`a` を空にする | $O(1)$ |
| `a = b`, `a = std::move(b)` | `b` からコピーまたはムーブ代入し、`a` への参照を返す | コピーは $O(N+M)$、ムーブは $O(N+1)$ |
| `a.swap(b)` | 2 つの列を交換する | $O(1)$ |
| `a.size()`, `a.empty()` | 要素数、空かどうかを返す | $O(1)$ |
| `a.front()`, `a.back()` | 先頭、末尾の要素への参照を返す。空でないこと | $O(1)$ |
| `a[i]` | 添字 `i` の要素への参照を返す。範囲内であること | $O(K+1)$ |
| `a.nth(i)` | 添字 `i` のイテレータを返す。範囲外なら `a.end()` | $O(K+1)$ |
| `a.begin()`, `a.end()`, `a.rbegin()`, `a.rend()` | 順方向・逆方向の始端と終端を返す。`cbegin`, `cend`, `crbegin`, `crend` もある | $O(1)$ |

`BucketList a(3, 7)` は `[7, 7, 7]`、`BucketList b{3, 7}` は `[3, 7]` を作る。
`reference` は `T&`、`const_reference` は `const T&`。イテレータはランダムアクセスの演算を備える。間接参照、1 要素の前進・後退、イテレータの差は $O(1)$。任意の位置への移動は最悪 $O(K+1)$ で、標準の定数時間の要件を満たさない。

> [!WARNING]
> **挿入・削除・サイズ変更・分割・連結により、すべてのイテレータ（`end()` を含む）と要素への参照が無効になり得る。**
> `a.split(k)` の後は `a` に残った要素を指すものも取り直す。`a.join(b)` では `a` と `b` の両方が対象となる。
>
> `a.swap(b)` の後も、両方の列のイテレータを取り直す。

<a id="bucket-modifiers"></a>

### 挿入・サイズ変更

`pos` は `a` のイテレータ。挿入位置には `a.end()` も指定できる。`r` は入力範囲。挿入する要素の順序は変わらない。

| 式 | 効果・戻り値 | 計算量 |
|---|---|---|
| `a.insert(i, x)`, `a.insert(pos, x)` | 指定位置の直前に `x` を挿入し、そのイテレータを返す。`i == a.size()` なら末尾に追加する | $O(K+B)$ |
| `a.push_front(x)`, `a.push_back(x)`, `a.append(x)` | `push_front` は先頭、ほかは末尾に `x` を追加する | $O(K+B)$ |
| `a.insert_range(pos, r)` | `pos` の直前に `r` を挿入し、挿入した先頭要素のイテレータを返す。空なら元の位置を返す | $O(K+B+M)$ |
| `a.prepend_range(r)`, `a.append_range(r)`, `a.extend(r)` | `prepend_range` は先頭、ほかは末尾に `r` を追加する | $O(K+B+M)$ |
| `a.resize(m)`, `a.resize(m, x)` | 要素数を非負の `m` にする。余分な末尾を削り、不足分は値初期化するか `x` で埋める | $O(K+B+\lvert m-N\rvert)$ |

<a id="bucket-split"></a>

### split / join

```cpp
BucketList split(int k);
BucketList split(const_iterator pos);
void join(BucketList& b);
void join(BucketList&& b);
```

- **効果・戻り値**　`a.split(k)` は `a.split(a.nth(k))` と同じ。`a.split(pos)` は `pos` より前を `a` に残し、`pos` 以降を新しい列として返す。`a.split(0)` は列全体を取り出し、`a.split(a.end())` は空の列を返す。
- **事前条件**　`pos` は `a` の始端から終端までのイテレータ。
- **連結**　`a.join(b)` は `b` の全要素を `a` の末尾に移し、`b` を空にする。`a.join(a)` は何もしない。
- **計算量**　いずれも $O(K+B)$。`join` の $K$ は両方の列のバケット数の合計。境界以外ではバケットごと移動する。

<a id="bucket-erase"></a>

### 削除

削除位置には有効な要素の添字またはイテレータを指定する。範囲指定では `[first, last)` が `a` の有効な半開区間であること。削除数を $D$ とする。

| 式 | 効果・戻り値 | 計算量 |
|---|---|---|
| `a.pop(i = -1)`, `a.extract(pos)` | 指定した要素を削除し、その値を返す。`a.pop()` は末尾を取り出す | $O(K+B)$ |
| `a.pop_front()`, `a.pop_back()` | 空でない列の先頭、末尾を削除する | $O(K+B)$ |
| `a.erase(i)`, `a.erase(pos)` | 1 要素を削除し、直後の要素のイテレータを返す。末尾なら `a.end()` | $O(K+B)$ |
| `a.erase(first, last)` | 範囲を削除し、削除位置のイテレータを返す | $O(K+B+D)$ |
| `a.remove(x)` | `x` と等しい最初の 1 要素を削除する。`x` が存在すること | $O(N)$ |
| `a.clear()` | 全要素を削除する | $O(N)$ |

```cpp
template<class U = T> friend int erase(BucketList& a, const U& x);
friend int erase_if(BucketList& a, auto pred);
```

非メンバ関数は `std::` を付けずに呼び出す。`erase(a, x)` は `e == x`、`erase_if(a, pred)` は `pred(e)` が真になる要素 `e` をすべて削除する。残る要素の順序を保ち、削除数を `int` で返す。いずれも $O(N)$。
`T` がコピー可能なら `erase(a, a[i])` は比較する値を先にコピーする。それ以外では、削除中に変化しない値を渡す。

```cpp
#include "BucketList.hpp"
#include <cassert>

int main() {
    BucketList a{1, 2, 3, 2, 4};
    auto b = a.split(-2);   // a = [1, 2, 3], b = [2, 4]
    b.join(a);              // b = [2, 4, 1, 2, 3], a = []
    b.erase(1);             // 添字 1 の 4 を削除
    int n = erase(b, 2);    // 値が 2 の要素をすべて削除
    int m = erase_if(b, [](int x) { return x < 3; });
    assert(n == 2 && m == 1 && b == BucketList{3});
}
```

<a id="bucket-search"></a>

### 検索・比較

| 式 | 効果・戻り値 | 計算量 |
|---|---|---|
| `a.contains(x)`, `a.count(x)` | `x` と等しい要素があるか、その個数を返す | $O(N)$ |
| `a.index(x)` | `x` と等しい最初の要素の添字を返す。`x` が存在すること | $O(N)$ |
| `a.reverse()` | 列を反転する | $O(N)$ |
| `a == b`, `a <=> b` | 列の等値判定と辞書順比較。`<=>` は `T` が三方比較に対応しないときに `<` を使う | $O(1+\min(N,M))$ |
