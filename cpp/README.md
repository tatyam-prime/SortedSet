# C++ 版 SortedSet

| クラス | 用途 | ヘッダ |
|---|---|---|
| [`SortedSet`](#sorted) | 重複を許さない順序付き集合 | [SortedSet.hpp](SortedSet.hpp) |
| [`SortedMultiset`](#sorted) | 重複を許す順序付き多重集合 | [SortedMultiset.hpp](SortedMultiset.hpp) |
| [`BucketList`](#bucketlist) | 任意の位置で挿入・削除・分割・連結ができる列 | [BucketList.hpp](BucketList.hpp) |

どのクラスも `a[k]` で先頭から `k` 番目（0 始まり）の要素を参照できる。`SortedSet` と `SortedMultiset` では、デフォルトで小さい順に並ぶ。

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

要素型を `T`、比較関数の型を `Comp` とする。比較関数 `cmp` は狭義弱順序を定めるものとし、`!cmp(x, y) && !cmp(y, x)` のとき `x` と `y` を**同値**と呼ぶ。検索・挿入・キーによる削除ではこの同値性を使う。

以下では `S` を `SortedSet<T, Comp>` または `SortedMultiset<T, Comp>`、`s` と `t` をそのオブジェクトとする。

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

操作前の要素数を $N$ とする。構築時は重複も含めた入力の要素数を $N$ とする。$M$ は相手のコンテナの要素数、挿入する範囲の長さ、または削除数を表す。要素の比較・移動・破棄などは定数時間とする。

ソート済みの列をバケットに分けて管理する。以下の $O(\sqrt N)$ 時間は、バケット数と各バケットの要素数がともに $\sqrt N$ 程度のときの目安。削除時には空になったバケットだけを取り除くため、大量に削除した後などは偏りが残り、最悪 $O(N)$ 時間かかることがある。

> [!WARNING]
> **挿入・削除・併合により、すべてのイテレータ（`end()` を含む）と要素への参照が無効になり得る。**
> 削除しなかった要素を指すものも取り直す。`merge` では移動元と移動先の両方が対象となる。
>
> 挿入・削除の戻り値に含まれるイテレータはそのまま使える。削除しながら走査するときは `it = s.erase(it)` とし、ループのたびに `s.end()` を取得する。

<a id="set-construct"></a>

### 構築・容量

`size()` の戻り値は `std::size_t` だが、内部では要素数を `int` で保持する。要素数は `int` で表せる範囲に収める。

| 式 | 効果・戻り値 | 計算量 |
|---|---|---|
| `S()`, `S(cmp)` | 空の集合を作る。後者は比較関数を指定する | $O(1)$ 時間 |
| `S(r)`, `S(first, last)`, `S{x, y, ...}` | 入力範囲、半開区間 `[first, last)`、初期化リストから構築する | 整列済みなら $O(N)$ 時間、それ以外は $O(N\log N)$ 時間 |
| `S(s)`, `S(std::move(s))` | コピー構築、ムーブ構築 | コピーは $O(N)$ 時間、ムーブは $O(1)$ 時間 |
| `s = t`, `s = std::move(t)` | コピー代入、ムーブ代入。どちらも `s` への参照を返す | コピーは $O(N + M)$ 時間、ムーブは $O(N)$ 時間 |
| `s.size()`, `s.empty()` | 要素数、空かどうかを返す | $O(1)$ 時間 |
| `s.key_comp()`, `s.value_comp()` | 比較関数のコピーを返す | $O(1)$ 時間 |
| `s == t` | 対応する要素を `==` で比較し、列として等しいかを返す | $O(\min(N, M))$ 時間 |

範囲からの構築では最後の引数に比較関数を指定できる。例えば `SortedSet s(v, std::greater<>{})` と書くと、要素が降順に並び、`s[0]` で最大の要素を参照できる。

入力が `cmp` の順に整列済みなら入力順を保つ。未整列なら `std::ranges::sort` で並べ替えるため、同値な要素の相対順序は保証しない。`SortedSet` は整列後の列で同値な要素のうち先頭の 1 個だけを残す。

現行の `SortedSet` はムーブ構築・ムーブ代入の際に移動元の要素数を更新しない。移動元の `size()` や `empty()` は実際の内容と一致しないことがあるため、再利用する前に `clear()` を呼ぶか、新しい集合を代入する。

<a id="set-access"></a>

### イテレータ・要素アクセス

| 式 | 効果・戻り値 | 計算量 |
|---|---|---|
| `s.begin()`, `s.end()` | 先頭の要素、末尾の次を指すイテレータを返す | $O(1)$ 時間 |
| `s.rbegin()`, `s.rend()` | 逆順にたどる始端、終端を返す | $O(1)$ 時間 |
| `s.cbegin()`, `s.cend()`, `s.crbegin()`, `s.crend()` | 対応する読み取り専用イテレータを返す | $O(1)$ 時間 |
| `s.front()`, `s.back()` | 先頭、末尾の要素への参照を返す。空でないこと | $O(1)$ 時間 |
| `s.nth(k)` | 0 始まりで `k` 番目のイテレータ。`k >= s.size()` なら `s.end()` | $O(\sqrt N)$ 時間 |
| `s[k]` | `*s.nth(k)` と同じ。$0 \le k < N$ であること | $O(\sqrt N)$ 時間 |

`nth` は近い側の端からバケットをたどる。末尾の要素は `s.back()` で参照できる。

イテレータはランダムアクセスの演算に対応する。`*it`、`++it`、`--it`、`s.end() - s.begin()` は $O(1)$ 時間。任意の位置への移動や 2 点間の差は通過するバケット数に比例し、$O(\sqrt N)$ 時間が目安。標準のランダムアクセスイテレータが要求する定数時間は保証しない。

<a id="set-lookup"></a>

### 検索

各バケットの末尾の値を二分探索して対象のバケットを決め、その中をもう一度二分探索する。

| 式 | 戻り値 | 計算量 |
|---|---|---|
| `s.lower_bound(x)` | `!cmp(e, x)` を満たす最初の要素 `e` のイテレータ | $O(\log N)$ 時間 |
| `s.upper_bound(x)` | `cmp(x, e)` を満たす最初の要素 `e` のイテレータ | $O(\log N)$ 時間 |
| `s.equal_range(x)` | `lower_bound(x)` と `upper_bound(x)` のペア | $O(\log N)$ 時間 |
| `s.find(x)` | `x` と同値な最初の要素のイテレータ | $O(\log N)$ 時間 |
| `s.contains(x)` | `x` と同値な要素があるか | $O(\log N)$ 時間 |
| `s.count(x)` | `x` と同値な要素数 | `SortedSet` は $O(\log N)$ 時間、`SortedMultiset` は $O(\sqrt N)$ 時間 |

`find`、`lower_bound`、`upper_bound` は該当要素がなければ `s.end()` を返す。

昇順の場合、次の式で `x` 未満・以下の要素数が求まる。イテレータの差を計算するため、いずれも $O(\sqrt N)$ 時間かかる。

```cpp
int lt = s.lower_bound(x) - s.begin();  // x 未満の要素数
int le = s.upper_bound(x) - s.begin();  // x 以下の要素数
```

<a id="set-insert"></a>

### 挿入

| 式 | 効果・戻り値 |
|---|---|
| `s.insert(x)`, `s.emplace(args...)` | `x` または `T(args...)` を挿入する。同値な要素の扱いと戻り値は下記参照 |
| `s.insert(pos, x)` | `pos` をヒントに挿入し、挿入した要素または既存の同値な要素のイテレータを返す |
| `s.emplace_hint(pos, args...)` | `SortedMultiset` のみ。`s.insert(pos, T(args...))` と同じ |
| `s.insert(first, last)`, `s.insert({x, y, ...})`, `s.insert_range(r)` | 指定範囲の要素を順に挿入する。戻り値は `void` |

- **`SortedSet`**　同値な要素がすでにあれば挿入しない。`insert(x)` と `emplace` は `std::pair<iterator, bool>` を返す。第 1 要素は挿入した要素または既存の同値な要素を指し、第 2 要素は新しく挿入したときだけ `true`。ヒントは無視する。
- **`SortedMultiset`**　`insert(x)` と `emplace` は同値な要素の末尾に挿入し、挿入した要素のイテレータを返す。ヒント付きでは順序を保てる範囲で `pos` の直前に最も近い位置に挿入する。
- **計算量**　1 個の挿入は $O(\sqrt N)$ 時間。範囲の挿入は $M$ 個の要素を順に挿入するため $O(M\sqrt{N + M})$ 時間。

`pos` には `s.end()` も指定できる。範囲の挿入では、挿入中に入力側のイテレータが無効にならないようにする。例えば `s` 自身の要素を追加するときは、先に対象の範囲をコピーしておく。

<a id="set-erase"></a>

### 削除・取り出し

値を指定するには `s.erase(x)`、先頭から `k` 番目の要素を削除するには `s.erase(s.nth(k))` を使う。例えば `SortedMultiset s{1, 3, 3, 5}` に対し、`s.erase(3)` は 3 を 2 個とも削除し、`s.erase(s.nth(3))` は 5 を削除する。

| 式 | 効果・戻り値 | 計算量 |
|---|---|---|
| `s.erase(pos)` | 指定した 1 要素を削除し、次の要素のイテレータを返す | $O(\sqrt N)$ 時間 |
| `s.erase(first, last)` | 半開区間 `[first, last)` を削除し、削除した範囲の直後を指すイテレータを返す | $O(\sqrt N + M)$ 時間 |
| `s.erase(x)` | `x` と同値な要素をすべて削除し、削除数を `size_type` で返す。[非メンバ版](#nonmember-erase)もある | $O(\sqrt N + M)$ 時間 |
| `s.erase_one(x)` | `SortedMultiset` のみ。`x` と同値な最初の 1 要素を削除して `true` を返す。なければ `false` を返す | $O(\sqrt N)$ 時間 |
| `s.extract(pos)` | 指定した 1 要素を削除し、値を `T` で返す | $O(\sqrt N)$ 時間 |
| `s.clear()` | 全要素を削除する。戻り値は `void` | $O(N)$ 時間 |

`erase(pos)` と `extract(pos)` の `pos` は `s` の要素を指すイテレータでなければならない。`[first, last)` は `s` の有効な範囲とする。位置・範囲を指定する `erase` は、削除後に次の要素がなければ `s.end()` を返す。空の範囲を指定したときは `first` を返す。

`erase(x)` と `erase_one(x)` は `x` と同値な要素がなければ検索だけで終わるので、$O(\log N)$ 時間で済む。

<a id="nonmember-erase"></a>

### erase（非メンバ関数）

```cpp
// S は SortedSet<T, Comp> または SortedMultiset<T, Comp>
friend size_type erase(S& s, const T& x);
```

- **効果**　`s.erase(x)` と同じ。比較関数に関して `x` と同値な要素をすべて削除する。`T` の `operator==` は不要。
- **戻り値**　削除した要素数。`SortedSet` では 0 または 1。`SortedMultiset` で 1 個だけ削除するには `s.erase_one(x)` を使う。
- **計算量**　$M$ 個削除するときは $O(\sqrt N + M)$ 時間。同値な要素がないときは $O(\log N)$ 時間。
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

`s.merge(src)` は `src` の要素を `s` の比較関数に従って移す。`SortedSet` 同士、`SortedMultiset` 同士で使え、比較関数の型は異なってもよい。`src` には右辺値も渡せる。自分自身との併合は何もしない。

| 移動先 | 併合後の状態 |
|---|---|
| `SortedSet` | `src` の先頭から順に、`s` に同値な要素がなければ移す。移せなかった要素は `src` に残る |
| `SortedMultiset` | 全要素を移して `src` を空にする。同値な要素は元から `s` にあったものが先に並ぶ |

**計算量**　移動先の比較関数で `src` が整列済みなら $O(N + M)$ 時間が目安。`SortedSet` では、その比較関数で `src` の要素同士が同値にならないことも必要。それ以外は 1 個ずつ挿入するため $O(M\sqrt{N + M})$ 時間。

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

[構築・要素アクセス](#bucket-access) · [挿入・サイズ変更](#bucket-modifiers) · [分割・連結](#bucket-split) · [削除](#bucket-erase) · [検索・比較](#bucket-search)

`BucketList` は要素を指定した順に保持し、`a[i]` で値を書き換えられる。`a.split(k)` で先頭の `k` 要素を `a` に残し、残りを別の列として取り出せる。

```cpp
#include "BucketList.hpp"
#include <cassert>

int main() {
    BucketList a{1, 2, 3, 2, 4};
    auto b = a.split(3);    // a = [1, 2, 3], b = [2, 4]
    b.join(a);              // b = [2, 4, 1, 2, 3], a = []
    b.erase(1);             // 添字 1 の 4 を削除
    int n = erase(b, 2);    // 値が 2 の要素をすべて削除
    int m = erase_if(b, [](int x) { return x < 3; });
    assert(n == 2 && m == 1 && b == BucketList{3});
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

`value_type` は `T`、`size_type` と `difference_type` は `int`。要素を指す添字の範囲は $0 \le i < N$。

| 式 | 効果・戻り値 | 計算量 |
|---|---|---|
| `BucketList<T>()` | 空の列を作る | $O(1)$ 時間 |
| `BucketList<T>(N)`, `BucketList(N, x)` | $N$ 個の要素を値初期化する、または `x` のコピーを $N$ 個並べる。$N \ge 0$ であること | $O(N)$ 時間 |
| `BucketList(r)`, `BucketList(first, last)`, `BucketList{x, y, ...}` | 範囲 `r`、半開区間 `[first, last)`、初期化リストから順に構築する | $O(N)$ 時間 |
| `a.copy()`, `BucketList(a)` | `a` のコピーを返す | $O(N)$ 時間 |
| `BucketList(std::move(a))` | `a` の全要素を引き継いで構築し、`a` を空にする | $O(1)$ 時間 |
| `a = b`, `a = std::move(b)` | `b` からコピーまたはムーブ代入し、`a` への参照を返す | コピーは $O(N + M)$ 時間、ムーブは $O(N)$ 時間 |
| `a.swap(b)` | 2 つの列を交換する | $O(1)$ 時間 |
| `a.size()`, `a.empty()` | 要素数、空かどうかを返す | $O(1)$ 時間 |
| `a.front()`, `a.back()` | 先頭、末尾の要素への参照を返す。空でないこと | $O(1)$ 時間 |
| `a[i]` | 添字 `i` の要素への参照を返す。範囲内であること | $O(\sqrt N)$ 時間 |
| `a.nth(i)` | 添字 `i` のイテレータを返す。範囲外なら `a.end()` | $O(\sqrt N)$ 時間 |
| `a.begin()`, `a.end()`, `a.rbegin()`, `a.rend()` | 順方向・逆方向の始端と終端を返す。`cbegin`, `cend`, `crbegin`, `crend` もある | $O(1)$ 時間 |

`BucketList a(3, 7)` は `[7, 7, 7]`、`BucketList b{3, 7}` は `[3, 7]` を作る。
`reference` は `T&`、`const_reference` は `const T&`。イテレータはランダムアクセスの演算を備える。間接参照、1 要素の前進・後退、イテレータの差は $O(1)$ 時間。任意の位置への移動は $O(\sqrt N)$ 時間が目安で、標準の定数時間の要件を満たさない。

> [!WARNING]
> **挿入・削除・サイズ変更・分割・連結により、すべてのイテレータ（`end()` を含む）と要素への参照が無効になり得る。**
> `a.split(k)` の後は `a` に残った要素を指すものも取り直す。`a.join(b)` では `a` と `b` の両方が対象となる。
>
> `a.swap(b)` の後も、両方の列のイテレータを取り直す。

<a id="bucket-modifiers"></a>

### 挿入・サイズ変更

挿入位置は添字 `i`（$0 \le i \le N$）または `a` のイテレータ `pos` で指定する。末尾に追加するには `a.size()` または `a.end()` を指定する。範囲 `r` の要素は入力順に挿入する。

| 式 | 効果・戻り値 | 計算量 |
|---|---|---|
| `a.insert(i, x)`, `a.insert(pos, x)` | 指定位置の直前に `x` を挿入し、挿入した要素のイテレータを返す | $O(\sqrt N)$ 時間 |
| `a.push_front(x)`, `a.push_back(x)`, `a.append(x)` | `push_front` は先頭、ほかは末尾に `x` を追加する | $O(\sqrt N)$ 時間 |
| `a.insert_range(pos, r)` | `pos` の直前に `r` を挿入し、挿入した先頭要素のイテレータを返す。`r` が空なら元の位置を指すイテレータを返す | $O(\sqrt N + M)$ 時間 |
| `a.prepend_range(r)`, `a.append_range(r)`, `a.extend(r)` | `prepend_range` は先頭、ほかは末尾に `r` を追加する | $O(\sqrt N + M)$ 時間 |
| `a.resize(M)`, `a.resize(M, x)` | 要素数を $M$ にする。余分な末尾を削り、不足分は値初期化するか `x` で埋める。$M \ge 0$ であること | $O(\sqrt N + \lvert M - N\rvert)$ 時間 |

<a id="bucket-split"></a>

### split / join

```cpp
BucketList split(int k);
BucketList split(const_iterator pos);
void join(BucketList& b);
void join(BucketList&& b);
```

- **分割**　`a.split(pos)` は `pos` より前を `a` に残し、`pos` 以降を新しい列として返す。`pos` には `a.begin()` から `a.end()` までを指定できる。
- **添字による分割**　`a.split(k)` は `a.split(a.nth(k))` と同じ。`a.split(0)` は列全体を取り出す。`k` が添字の範囲外なら `a.nth(k) == a.end()` なので、`a` を変更せず空の列を返す。
- **連結**　`a.join(b)` は `b` の全要素を `a` の末尾に移し、`b` を空にする。`a.join(a)` は何もしない。
- **計算量**　`a.split(k)` と `a.split(pos)` は $O(\sqrt N)$ 時間、`a.join(b)` は $O(\sqrt{N + M})$ 時間。境界以外ではバケットごと移動する。

<a id="bucket-erase"></a>

### 削除

削除位置には要素の添字 `i` または要素を指すイテレータ `pos` を指定する。`first` と `last` は `a` の有効な半開区間 `[first, last)` を表すイテレータとする。

| 式 | 効果・戻り値 | 計算量 |
|---|---|---|
| `a.pop()`, `a.pop(i)`, `a.extract(pos)` | 指定した要素を削除し、その値を返す。`a.pop()` は空でない列の末尾を取り出す | $O(\sqrt N)$ 時間 |
| `a.pop_front()`, `a.pop_back()` | 空でない列の先頭、末尾を削除する。戻り値は `void` | $O(\sqrt N)$ 時間 |
| `a.erase(i)`, `a.erase(pos)` | 1 要素を削除し、直後の要素のイテレータを返す。末尾なら `a.end()` | $O(\sqrt N)$ 時間 |
| `a.erase(first, last)` | `[first, last)` を削除し、直後の要素のイテレータを返す。直後の要素がなければ `a.end()` | $O(\sqrt N + M)$ 時間 |
| `a.remove(x)` | `x` と等しい最初の 1 要素を削除する。`x` が存在すること | $O(N)$ 時間 |
| `a.clear()` | 全要素を削除する | $O(N)$ 時間 |

```cpp
template<class U = T> friend int erase(BucketList& a, const U& x);
friend int erase_if(BucketList& a, auto pred);
```

非メンバ関数は `std::` を付けずに呼び出す。`erase(a, x)` は `e == x`、`erase_if(a, pred)` は `pred(e)` が真になる要素 `e` をすべて削除する。残る要素の順序を保ち、削除数を `int` で返す。いずれも $O(N)$ 時間。
`T` がコピー可能なら `erase(a, a[i])` は比較する値を先にコピーする。それ以外では、削除中に変化しない値を渡す。

<a id="bucket-search"></a>

### 検索・比較

| 式 | 効果・戻り値 | 計算量 |
|---|---|---|
| `a.contains(x)`, `a.count(x)` | `x` と等しい要素があるか、その個数を返す | $O(N)$ 時間 |
| `a.index(x)` | `x` と等しい最初の要素の添字を返す。`x` が存在すること | $O(N)$ 時間 |
| `a.reverse()` | 列を反転する | $O(N)$ 時間 |
| `a == b`, `a <=> b` | 列の等値判定と辞書順比較。`<=>` は `T` が三方比較に対応しないときに `<` を使う | $O(\min(N, M))$ 時間 |
