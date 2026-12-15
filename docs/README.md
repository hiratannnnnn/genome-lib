# ドキュメント案内

このディレクトリは、ライブラリ全体の設計、C++書き直し計画、論文別の資料、
過去の実験コードを分けて管理する。

## 現在参照すべき文書

- [architecture.md](architecture.md)：現在のC実装のディレクトリ境界
- [cpp_rewrite/README.md](cpp_rewrite/README.md)：C++書き直し資料の入口
- [sequeira/implementation_plan.md](sequeira/implementation_plan.md)：
  Siqueira et al. の機能分解とC参照実装の範囲

## C++書き直し

読む順番は次のとおり。

1. [cpp_rewrite/README.md](cpp_rewrite/README.md)
2. [cpp_rewrite/behavioral_spec.md](cpp_rewrite/behavioral_spec.md)
3. [cpp_rewrite/architecture.md](cpp_rewrite/architecture.md)
4. [cpp_rewrite/migration_plan.md](cpp_rewrite/migration_plan.md)
5. [cpp_rewrite/reference_cases.md](cpp_rewrite/reference_cases.md)
6. [cpp_rewrite/c_compatibility.md](cpp_rewrite/c_compatibility.md)

## 論文別資料

- `labarre/`：Labarre (2018)、Prefix Block Interchange
- `miranda/`：Miranda系列、長さ重み付き・λ-permutation関連
- `sequeira/`：Siqueira et al. (2024)、Random Packings関連

論文PDF、論文の読み取りメモ、論文固有の実装計画は各ディレクトリ内に置く。

## アーカイブ

`archive/` は現在のビルド対象ではない過去コードと実験結果を保存する場所である。
新しい実装から直接includeまたはリンクしない。

