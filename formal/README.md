# formal — Lean による論文の検証

genome-lib で読んでいる論文の主張を Lean 4 + Mathlib で証明するプロジェクトです。

| ライブラリ | 内容 |
|---|---|
| `GenomeLib` | 論文に依存しない共通部品（ポテンシャル法、重複を許す符号付き文字列と操作、部分解の完成、集団探索・GA） |
| `Miranda2020` | Alexandrino, Miranda, Lintzmayer, Dias, *Length-weighted λ-rearrangement distance*（JOCO 2021）。`docs/miranda/` |
| `Siqueira2024` | Siqueira et al., *Assignment of orthologous genes in unbalanced genomes using cycle packing of adjacency graphs*（J. Heuristics 2024）。`docs/sequeira/` |

新しい論文を追加するときは `GenomeLib` の部品を使い、論文固有の部分だけを `<著者><年>/` に置きます。
汎用的に使えると分かった部品は `GenomeLib` に移します。

## 共通部品 `GenomeLib`

| ファイル | 内容 | 使っている論文 |
|---|---|---|
| `Potential.lean` | ポテンシャル法：1操作の変化量の上界から下界を、改善ステップの存在から上界を導く。距離・貪欲法の効率 | Miranda (Sec 3–8) |
| `SignedString.lean` | 重複・欠損を許す符号付き遺伝子列、`occ`・アルファベット、逆位・転置・挿入・削除、操作列、挿入列の取り消し | Siqueira (Sec 2, 5) |
| `Completion.lean` | 「部分解を1ステップずつ完全解に伸ばす」手続きの抽象化。任意の選び方で停止し、完全解に到達する。貪欲挿入（交叉）、除去してからの再完成（突然変異） | Siqueira (Sec 3–4) |
| `Search.lean` | サンプルの最良選択、エリート保存、GA の世代列（妥当性の保存、最良値の単調性、出力が全個体を支配すること） | Siqueira (Sec 3–4) |
| `NormalForm.lean` | 反転・挿入・削除の列は、種類ごとの回数を変えずに「挿入 → 反転 → 削除」の順に並べ替えられる（隣り合う2手の入れ替え3種）。挿入・削除してよいラベルを制限したモデル（`Step ι δ`）でも成り立つ | RID の研究（`docs/sequeira/findings_rid.md` 4 節） |
| `Contraction.lean` | 文字列の準同型（ラベルの消去、ブロックの代入）で解を写す。RID（挿入は S にない遺伝子、削除は P にない遺伝子だけ）で、run や保存された隣接ブロックを 1 遺伝子に縮めても、実現できる操作の種類列は変わらない。正規形と両立する。反転の回数は共通遺伝子の反転距離以上 | RID の研究（`docs/sequeira/findings_rid.md` 8 節） |
| `Flanks.lean` | 両ゲノムに共通の先頭ブロック・末尾ブロック（端との保存隣接）は取り除いても操作の種類列が変わらず、ある最適解はそれらに一度も触れない。ラベルが互いに素な複数ブロックを順に縮約しても種類列は変わらない（標準形への縮約） | RID の研究（`docs/sequeira/findings_rid.md` 8.3 節） |
| `Gaps.lean` | 挿入 n 回で S→T ⇔ T は S の隙間に n 個のブロックを差し込んだもの（順序は無関係）。削除は時間反転した挿入。正規形と合わせて RID の変分公式 d(S,P) = min over S₁⊇S, S₂⊇P of segs(S₁) + d_rev(S₁,S₂) + segs(S₂)（segs = 差し込んだ遺伝子の極大区間の数） | RID の研究（`docs/sequeira/findings_rid.md` 9 節） |

---

# Miranda (2020)

`docs/miranda/2020_*.md` の主張を **具体的な逆位・転置の操作に対して** 証明したものです。

```bash
cd formal
lake exe cache get   # 初回のみ（Mathlib のビルド済みキャッシュを取得）
lake build           # 全体を検証（キャッシュがあれば数秒）
```

- Lean `v4.30.0` / Mathlib `v4.30.0`（`lean-toolchain`, `lakefile.toml`）
- `sorry`・`native_decide`・独自の `axiom` は使っていません。主要定理が依存する公理は
  Lean 標準の `propext`, `Classical.choice`, `Quot.sound` だけです。

## 統一的な枠組み

Sec 3・4・5・8 の証明は、どれも次の3点に分解できます。

| 部品 | 内容 | ファイル |
|---|---|---|
| ポテンシャル法（`GenomeLib/Potential.lean`） | 1操作あたり `a·P(π) ≤ a·P(π·β) + b·f(β)` が成り立てば、任意のソート列について `a·P(π) ≤ b·f(S)`（下界）。改善列が常に存在すれば `c·f(S) ≤ d·P(π)` のソート列が存在する（上界）。貪欲法の argmax は witness の効率を下回らない。 | `GenomeLib/Potential.lean` |
| 三角不等式 | `Inv π ≤ Inv(π·β) + Inv β`（Kendall）、`ent π ≤ ent(π·β) + ent β`（footrule）。これにより ΔInv・Δent の上界は「操作 β 自身の Inv と ent を数える」ことに帰着する。 | `Core/Kendall.lean` |
| 操作ごとの評価 | 逆位：`2·Inv ≤ L(L−1)`、`2·ent ≤ L²`。転置：`Inv ≤ (j−i)(k−j)`、`ent ≤ 2(j−i)(k−j)`。隣接転倒の除去で Inv がちょうど1減る。 | `Core/Ops.lean` |

モデル（SbR, SbT, SbRT / SbR̄, SbR̄T）、コスト `|β|^α`、距離 `c^M_λ(π)`（ソート列のコストの最小値）は
`Core/Unsigned.lean` と `Core/Signed.lean` で定義しています。

**表記の違い**：位置と値は 0 始まり（`Fin n`）です。docs の `ρ(i,j)` は `reversal (i-1) (j-1)` に対応し、
長さ・コスト・Inv・ent は変わりません。`λ` は Lean の予約語なので `lam` と書いています。
近似比は分数を避けて掛け算の形で書いています（例：λ/2 近似 ⇔ `2·f(S) ≤ λ·c(π)`）。

## docs の主張と Lean の定理の対応

✅ = 具体的な操作の上で証明済み、🟡 = 仮定付きまたは一部のみ、⬜ = 未形式化

### Sec 2 / Sec 3（転倒数、符号なし）

| docs | Lean | 状態 |
|---|---|---|
| Inv(π)=0 ⟺ π=ι | `Sec3.inv_eq_zero_iff_eq_identity` | ✅ |
| Lemma 1（隣接転倒の存在） | `Sec3.exists_adjacent_inversion_of_inv_pos` | ✅ |
| Lemma 3（ΔInv/\|ρ\| ≤ (λ−1)/2、ΔInv/\|τ\| ≤ λ/4） | `Sec3.lemma3_reversal`, `Sec3.lemma3_transposition` | ✅ |
| Lemma 4（下界） | `Sec3.lemma4_r_rt`, `Sec3.lemma4_t`, `Sec3.lemma4_rt_le_r` | ✅ |
| Lemma 5（c ≤ 2·Inv） | `Sec3.lemma5` | ✅ |
| Theorem 1（Algorithm 1 は (λ−1)・λ/2 近似） | `Sec3.theorem1_r_rt`, `Sec3.theorem1_t` | ✅ 任意の貪欲実行について |

### Sec 4（エントロピー、符号なし）

| docs | Lean | 状態 |
|---|---|---|
| ent(π)=0 ⟺ π=ι | `Sec4.ent_eq_zero_iff_eq_identity` | ✅ |
| Lemma 6（Δent/\|β\| ≤ λ/2） | `Sec4.lemma6` | ✅ |
| Lemma 7（c ≥ 2·ent/λ） | `Sec4.lemma7` | ✅ |
| Lemma 8（π_i ≥ j, π_j ≤ i となる i<j の存在） | `Sec4.lemma8` | ✅ |
| Lemma 9（2(j−i)−1 回の隣接交換で ent が 2(j−i) 減る、効率 ≥ 1/2） | `Sec4.lemma9`（`exists_adj_decomp`, `ent_swap`） | ✅ |
| Theorem 2（λ 近似） | `Sec4.theorem2`（Algorithm 2 の実行をブロック列として表現）, `Sec4.theorem2_exists` | ✅ |

### Sec 5（スコア関数 φ、符号付き）

| docs | Lean | 状態 |
|---|---|---|
| Φ=0 ⟺ π=ι | `Sec5.SignedPerm.phiPotential_eq_zero_iff_eq_identity` | ✅ |
| Lemma 2（Galvão：長さ2の符号付き逆位は \|E⁻_even\|+\|E⁺_odd\| を保つ） | `Sec5.lemma2` | ✅ |
| Lemma 10, 11（φ ≤ λ） | `Sec5.lemma10`, `Sec5.lemma11` | ✅ |
| Lemma 12（φ ≥ 1 の super short 逆位が存在） | `Sec5.lemma12` | ✅ |
| Theorem 3（Algorithm 3 は λ 近似） | `Sec5.theorem3` | ✅ 任意の貪欲実行について |

### Sec 6（λ = Θ(n)）

| docs | Lean | 状態 |
|---|---|---|
| Lemma 13（c_λ ≥ c_n） | `Sec6.lemma13_unsigned`, `Sec6.lemma13_signed`, `Sec6.lemma13_transfer` | ✅ |
| Lemma 14（長い操作を λ-操作で模倣、f(S)=O(\|β\|²/λ)） | `Sec6.ExpansionBound`（仮定） | ⬜ Miranda et al. 2019 の結果 |
| Theorems 4–6（O(xn/λ) 近似） | `Sec6.transfer_approx` | 🟡 Lemma 14 を仮定した代数部分のみ |

### Sec 7（λ = 3）

| docs | Lean | 状態 |
|---|---|---|
| SbR, SbRT: 2 近似 / SbR̄, SbR̄T: 3 近似 | Theorem 1・3 に λ=3 を代入 | ✅ |
| Lemma 15（SbT: 4/3 近似） | `Sec7.lemma15`, `Sec7.lemma15_lower` | ✅ |
| ψ, codd, Lemmas 16–17, Theorem 7（SbR̄T: 7/3 近似） | `Sec7.PsiPotential`（codd はパラメータ） | ⬜ 転倒グラフと Alexandrino et al. 2019 が必要 |

### Sec 8（コスト \|β\|^α）

α は**自然数**で形式化しています（α ≥ 2 は `β+2`、α ≥ 3 は `γ+3`）。

| docs | Lean | 状態 |
|---|---|---|
| Lemma 18/19（α≥2: c ≥ 2^{α−1}·Inv、α≥3: c ≥ 2^α·Inv） | `Sec8.lemma19_two`, `Sec8.lemma19_three` | ✅ 実数 α の一般形（max_k 式）は ⬜ |
| Lemma 20（Algorithm 1 のコスト ≤ 2^α·Inv） | `Sec8.lemma20` | ✅ |
| Theorem 8（α≥2: 2 近似） | `Sec8.theorem8` | ✅ |
| Theorem 9（α≥3: 厳密解） | `Sec8.theorem9` | ✅ |
| Corollary 1（α≥2: φ ≤ 1） | `Sec8.corollary1` | ✅ |
| Lemma 22 / Theorem 10（α≥2: 2^α 近似） | `Sec8.theorem10` | ✅ |
| Theorem 11（α≥2: 3 近似） | `Sec8.theorem11`（下界 `signed_inv_lower`, `signed_E_lower`） | ✅ |
| Lemma 23 + Theorem 12（α≥3: SbR̄ の厳密解 = 2^α·Inv + \|E⁻_even\| + \|E⁺_odd\|） | `Sec8.lemma23_step`, `Sec8.theorem12` | ✅ 模倣列を作らず、1操作ごとの不等式で直接示した |
| Lemmas 24–27, Theorem 13（SbR̄T、codd） | — | ⬜ 転倒グラフが必要 |

### docs の数値例（`Examples/Docs.lean`、`decide` で検証）

- `ρ(2,4)` が (1 4 3 2 5) をソートすること、`τ(2,4,6)` が (1 4 5 2 3 6) をソートすること
- Fig. 1：(+3 −4 +6 −1 +5 −2) の Inv = 8（辺の数）、γ = 6
- (+5 −4 +3 −1 +2)：ent = 12、E⁻_even = {−4}、E⁺_odd = {+2}
- Inv(3 4 1 2) = 4、ent(4 5 2 3 1) = 12（各要素 3,3,1,1,4）
- Lemma 15 の最大値 2/3、Lemma 23 の不等式が k=3 で等号になり、k=2 では成り立たないこと

## 検証して分かった docs の注意点

- `2020_sec7_short.md` Lemma 15 の「ΔInv(π,τ)/|τ| ≤ (j−i)(k−j)/k」の分母は、正しくは |τ| = k−i です
  （k をそのまま長さとして使っています）。結論の 2/3 と 4/3 は正しいことを確認しました。
- `2020_sec8_alpha.md` Lemma 23 の不等式 2^{α−1}·k(k−1) + k ≤ k^α は k ≥ 3 でしか成り立ちません
  （k=2, α=3 では 10 > 8）。docs は「k=3 と k≥4」と書いているので主張自体は正しいですが、長さ2の逆位を
  別扱い（Lemma 2 により ΔE = 0）にする必要があることが、Lean の証明で明確になりました。
- `2020_sec4_entropy.md` Lemma 8 の証明概略（「最右端の |πᵢ| > i を取り、その右で最初の |πⱼ| < j」）は
  正しい議論です。Lean では別の議論（鳩の巣原理）で証明しました。

## ファイル構成

```
Miranda2020/
├── Sec3/Inversions.lean ... Sec8/Alpha.lean   # 最初の読解メモ（抽象的な主張）
├── Core/
│   ├── Kendall.lean     # Inv と ent の三角不等式
│   ├── Ops.lean         # 逆位・転置の具体的な定義と評価
│   ├── Unsigned.lean    # 符号なしモデル r / t / rt
│   └── Signed.lean      # 符号付きモデル r̄ / r̄t、E、Lemma 2、Lemma 12
├── Sec3/Approx.lean     # Lemma 3–5, Theorem 1
├── Sec4/Approx.lean     # Lemma 6–9, Theorem 2
├── Sec5/Approx.lean     # Lemma 2, 10–12, Theorem 3
├── Sec6/Lemma13.lean    # Lemma 13
├── Sec7/Lemma15.lean    # Lemma 15
├── Sec8/Unsigned.lean   # Lemma 18–20, Theorems 8–9
├── Sec8/Signed.lean     # Corollary 1, Theorems 10–12
└── Examples/Docs.lean   # docs の数値例
```

## 今後の課題

- 転倒グラフ G(π) と codd(π) を定義し、Sec 7 の ψ（Lemmas 16–17, Theorem 7）と Sec 8 の
  Theorem 13 を形式化する。
- Lemma 14（Miranda et al. 2019）を形式化し、Theorems 4–6 から仮定を外す。
- 実数 α への一般化（Lemma 18 の max_k 式）。
- 貪欲法の実行が必ず存在すること（操作集合の有限性からの argmax の存在）。現在は「任意の貪欲実行のコスト上界」と
  「上界を達成するソート列の存在」を別々に示しています。

---

# Siqueira et al. (2024)

`docs/sequeira/s10732-024-09528-z.pdf` の Section 2–5。

C++ 実装（`include/genome/sequeira/`）との対応：`RandomPackingGenerator::Complete` ↔ `bfsPack_spec`、
`GeneticAlgorithm::Crossover`/`Mutate` ↔ `crossover_spec`/`mutation_spec`（`CyclePacking::TryAddCycle` が
`Assignment.add` の「部分パッキングを保つときだけ追加」に当たる）、`GeneticAlgorithmResult::best_gain_per_generation`
の単調性 ↔ `geneticAlgorithm_monotone`、`IndelPotential` ↔ `indelPot`、`ReversalIndelDistance` ↔
`algorithm3_correct`（出力列が S を P に変換）・`lemma1`（REM_RUN ごとに lb がちょうど1減ることを実行時に検査）・
`number_of_indels`（挿入回数 = Σλ）・`theorem1`（長さ ≤ 1.5·lb をテストで確認）。C++ テスト（`tests/genome_cpp_tests.cpp`）は
これらの性質を検査しています。C++ では run 数を「サイクルを一周したとき red edge の属するゲノムが切り替わる回数
（切り替わりがなければ 1）」として数えており、論文が引用する「run 数は 0, 1 か偶数」が定義から従います。

## モデル化の方針

- **パッキング＝遺伝子の対応付け**（`Siqueira2024/Packing.lean`）：論文が述べているとおり、cycle packing の
  gray edge は同じ遺伝子の occurrence 間の一対一対応を、red edge は対応相手のいない occurrence を表します。
  そこでパッキングを `(M, RS, RP)`（対応の組、S 側の red、P 側の red）で表し、論文の部分パッキングの条件 1〜4 を
  `IsPartial`、全 occurrence を覆うことを `IsComplete` としました。
  **サイクル構造そのもの（gain の評価に必要）はこのモデルには入っていません**。
- **ヒューリスティクスの乱択**は抽象化しています。開始頂点、BFS の順序、交叉で親のサイクルを取る順序、突然変異の
  コイン、トーナメントの結果がどうであっても成り立つ形で定理を述べています。
- **gain と Lemma 1** はサイクルごとの run 数だけに依存するので、`(|Σ_SP|, 各サイクルの run 数)` という抽象状態で
  扱っています（`Siqueira2024/Distance.lean`）。

## 論文の主張と Lean の定理の対応

| 論文 | Lean | 状態 |
|---|---|---|
| Sec 2：occ、singleton/replica、Example 1 | `GenomeLib.SString.occ` 他、`Examples.lean` | ✅ |
| Sec 2：完全パッキングでは対応が `min(occ(α,S), occ(α,P))` 組、red が `max(0, occ(α,S)−occ(α,P))` 本 | `Assignment.complete_counts` | ✅ 部分パッキングの `≤` の条件から完成時の `=` が導かれる |
| Sec 3：「覆われていない頂点には常に使える gray/red edge がある」（BFS_PACK が行き詰まらない） | `Assignment.step_exists` | ✅ ラベルごとの個数を数える議論で証明 |
| Sec 3：BFS_PACK は任意の部分パッキングを完全パッキングにし、必ず停止する | `bfsPack_spec`, `bfsPack_terminates`, `bfsPack_exists` | ✅ 1ステップ＝対応1組または red 1本の粒度。BFS で閉路を探す処理そのものは 🟡 未モデル化 |
| Algorithm 1（Random Packings）：出力は完全パッキングで、生成した中で gain 最大 | `randomPackings_spec` | ✅ 任意の gain 関数について |
| Sec 4：交叉・突然変異の結果は完全パッキング | `crossover_spec`, `mutation_spec` | ✅ |
| Sec 4：エリート保存で最良個体が失われない | `GenomeLib.Search.elitism_keeps_best` | ✅ |
| Algorithm 2（GA）：出力は完全パッキングで、生成した全個体（初期の RP 集団を含む）以上の gain を持つ。最良 gain は世代とともに単調非減少 | `geneticAlgorithm_spec`, `geneticAlgorithm_monotone`, `GARun.last_dominates` | ✅ |
| Sec 5：λ(C) = ⌈(Λ(C)+1)/2⌉、g(H) = \|H\| − Σλ(C) | `indelPot`, `indelPot_ceil`, `PState.gain` | ✅ |
| Lemma 1：REM_RUN は \|Σ_SP\| − \|H\| + Σλ(C) をちょうど1減らす | `lemma1`, `indelPot_remainder` | ✅ 証明中の場合分け（run 数 1 / 2 / ≥4）を前提とした算術部分。REM_RUN の挿入列 Q がサイクルをそう分割するというグラフ上の主張は 🟡 |
| Algorithm 3：出力の操作列は S を P に変換し、挿入の回数はちょうど Σλ(C) | `algorithm3_correct`, `number_of_indels`, `GenomeLib.SString.undo_insertions` | ✅ |
| Theorem 1：1.5 近似 | `theorem1` | 🟡 引用されている2つの結果（Willing 2021 の下界、Brito 2021 Thm 7）を仮定として置いた |
| Fig. 1/2・Fig. 5 の数値 | `Examples.lean` | ✅ `decide` で検証 |
| （論文外、findings_rid.md 4 節）反転＋indel の最適解は「挿入 → 反転 → 削除」の順に取れる | `GenomeLib.SString.normal_form`, `normal_form_ops` | ✅ 種類ごとの回数を保ったまま並べ替えられることを示した。距離の定義そのものは Lean に置いていないが、任意の解（特に最適解）に同じ長さの正規形の解があることがそのまま従う |

## 検証して分かった論文の注意点

- **Σ_SP の定義**：Section 2 では「common genes の集合 Σ_SP = Σ_S ∪ Σ_P」と書かれています。しかし Lemma 1 の
  「REM_RUN で \|Σ_SP\| が \|Q\| 増える」は、和集合では成り立ちません。Fig. 5 で確認すると、和集合は 10 → 10 で
  変わらず、共通部分 Σ_S ∩ Σ_P は 3 → 6 になります（`Examples.lean`）。したがって Σ_SP は **共通部分** と読む
  必要があります。
- **Lemma 1 の算術は run 数の偶奇によらない**：証明は「サイクルの run 数は 1 か偶数」（Alexandrino et al. 2022）を
  引用していますが、λ がちょうど1減るという計算自体は run 数が 1 以上なら何でも成り立ちます
  （`indelPot_remainder`）。偶奇の事実が必要なのは、サイクルがどう分割されるかというグラフ側の主張のほうです。
- **Algorithm 1 の5行目**は「M のどのサイクルにも属さない頂点 v」となっていますが、文脈上は M ではなく現在構築中の
  H です。
- **Algorithm 2 の16行目**：エリート保存により、生成した全個体の最良は必ず最終世代にも含まれます
  （`GARun.last_dominates`）。したがって「全個体の集合 M から最良を返す」ことは「最終世代から最良を返す」ことと
  同じです。M を保持しなくても結果は変わりません。
- **Theorem 1** の本文では「ALG(S, P)」と書かれていますが、Algorithm 3 での名前は「R_ALG」です。また証明中の
  「each reversal applied in P will be converted into a deletion」は、文脈上「insertion」の誤りと思われます。
- **C++ 実装で分かったこと（REM_RUN）**：
  - 挿入列 Q の向きは「run を辿る向きに black edge b を通過するとき、b が左→右なら Q を逆順にする」という一つの規則で、
    run が1つの場合も複数の場合も正しく動きます（Lemma 1 を 300 個のランダムな例で実行時に検査）。論文では run が
    1つの場合だけ反転条件が逆（「右→左なら逆順」）に書かれていますが、これは b を通過する向きの取り方の違いと思われます。
  - lb の |Σ_SP| には両端の記号 +0 と +(M+1) を含める必要があります（含めないと同一の文字列で lb = −2 になる）。
  - packing で付け替えた文字列では lb = |Σ_SP| − 1 − g(H) がちょうど成り立ちます（テストで確認）。したがって
    RP/GA で gain を最大化することは、この下界を最小化することと同じです。

## 今後の課題

- adjacency graph とそのサイクルを具体的に構成し、パッキングから gain を計算する関数を定義する。そのうえで、
  REM_RUN がサイクルを Lemma 1 のとおりに分割することを示す。
- BFS で閉路を探す処理（サイクル単位で追加するステップ）を、対応付けの1ステップの列として実装する。
