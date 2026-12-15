# CとC++の互換性方針

## CコードをC++ compilerへ渡せるか

一部のCコードはC++としてもcompileできるが、CはC++の部分集合ではない。
このプロジェクトの旧Cコードも、そのまま `.cpp` に変えて安全にcompileする方針は
採用しない。

主な非互換要因：

- `void*` から他のpointer型への暗黙変換はC++では許可されない
- CとC++で予約語、初期化、enum、関数宣言の規則が異なる
- C++の関数名はname manglingされ、C linker ABIと一致しない
- Cの所有権規約をそのまま通してもRAIIや例外安全性は得られない

## このrepositoryの選択

- 既定成果物はC++20の `cpp/libgenome.a` と `cpp/genome`
- 公開APIはC++の値型、namespace、例外を使用する
- 旧C実装は結果比較用に保持し、`make legacy-c` で分離buildする
- CとC++のobjectを同じlibraryへ混在させない
- C利用者向けABIが必要になった場合だけ、別途薄い `extern "C"` wrapperを作る

現在はrepository内にC APIを必要とする既定consumerがないため、C ABI wrapperは
提供しない。古い関数名を維持するために生pointer APIをC++側へ持ち込むより、
型安全性と所有権の明確さを優先する。

## 旧C機能との対応

| 旧C | C++20 |
|---|---|
| `int**`, `double**` matrix | `Matrix<int>`, `Matrix<double>` |
| `Vertex**`, linked `Edge` | `graph::Graph` |
| `Node` と `void*` | 用途別の標準container、型付き値 |
| `xmalloc` / `xfree` | RAII、`std::vector`, `std::string` |
| `ft_split`, `ft_strtrim`, GNL | 標準文字列処理、`std::getline` |
| permutation配列 | `Permutation` |
| `t_bp_graph` | `BreakpointGraph` |
| `solve`, SBPBI tool群 | `ApproximateSbpbi`, `genome` CLI |
| C Random Packings structs | `sequeira` namespaceのclass群 |

