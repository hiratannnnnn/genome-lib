# Random Packings 振る舞い仕様

この文書はC実装のコード形状ではなく、C++版が維持すべき振る舞いを定義する。

## 1. 入力Genome

- Genomeは有限な遺伝子列である。空列を許可する。
- 各遺伝子は正の整数labelと、forward/reverseのorientationを持つ。
- 同じlabelは何度出現してもよい。
- SとPの長さ、label集合、labelごとの出現数は一致しなくてよい。
- テキスト形式は空白区切りの符号付き整数とする。例：`+1 -2 -2 +3`。
- `0`, `-0`, 整数範囲外、数値以外のtokenを拒否する。
- 論文の左右番兵は入力に含めず、graph構築時に仮想頂点として追加する。

orientationを無視したlabelの出現数を `occ(label, genome)` とする。

## 2. Adjacency graph

長さ `n` の一つのGenomeから、通常遺伝子ごとに二つのextremity vertexと、
左右二つのboundary vertexを作る。したがって二つのGenome全体のvertex数は、

```text
|V| = (2|S| + 2) + (2|P| + 2)
```

である。

### Black edge

- 各Genome内の隣接関係を表す。
- 各vertexはblack neighborをちょうど一つ持つ。
- 長さ `n` のGenomeは `n + 1` 本のblack edgeを持つ。
- black edgeはpackingの選択候補ではなく常に使用可能である。

### Red edge

- 通常遺伝子occurrenceの二つのextremityを結ぶ。
- 各通常occurrenceにred edge候補が一つある。
- 完全packingで選べるred edge数はlabelとsideごとに次と一致する。

```text
S側: max(0, occ(label, S) - occ(label, P))
P側: max(0, occ(label, P) - occ(label, S))
```

### Gray edge

- SとPの同じsigned extremity labelを結ぶ。
- 同じlabelのS occurrenceとP occurrenceの組ごとに、二つのgray twin edgeがある。
- 片方を選択したら、もう片方も同じoccurrence対応として予約・選択される。
- 左boundary同士、右boundary同士にもgray edgeが一本ずつある。boundary grayにはtwinがない。

明示的に全候補を構築する場合、red/gray候補edge数は次で確認できる。

```text
red  = |S| + |P|
gray = 2 + 2 * sum_label(occ(label,S) * occ(label,P))
```

## 3. Alternating cycle

cycle内の辺はblackとgray/redが交互に現れる。各vertexは完全packingでちょうど一つの
cycleに属する。

表示例：

```text
C0: S:<left> --B-- S[0]:-1 --G-- P[0]:-1
    --B-- P:<left> --G-- S:<left>
```

- `S[0]:-1` はSのoccurrence 0に由来する `-1` extremityである。
- これは元の遺伝子orientationが必ずreverseという意味ではない。
- `B` はblack、`G` はgray、`R` はredである。
- 表示では閉路を明示するため最初のvertexを末尾でもう一度出す。

## 4. Partial packing invariant

`BFS_PACK` の途中状態は次を満たす。

1. 一つのvertexは高々一つの確定cycleに属する。
2. 確定cycle同士はvertexを共有しない。
3. 選択したgray edgeのtwinは、確定cycle内にあるか、将来使うedgeとして予約される。
4. 一つのoccurrenceを複数の相手へ対応させない。
5. 選択済みred edge数はlabel/sideの上限を超えない。
6. covered vertexはblack edge一つと、選択済みgray/red edge一つを持つ。
7. 未covered vertexに予約済みtwin edgeがある場合、そのvertexのgray/red選択は固定される。

## 5. Complete packing invariant

partial invariantに加え、次を満たす。

1. 全vertexがちょうど一つのcycleに属する。
2. 全vertexにgrayまたはredの選択edgeがちょうど一つある。
3. red edge数が出現数差と完全に一致する。
4. labelごとに `min(occ(label,S), occ(label,P))` 個の一対一対応が得られる。
5. boundary vertexもcycleに含まれる。

## 6. BFS_PACK

入力は空またはvalidなpartial packingである。

```text
while uncovered vertex exists:
    start = uniformly/randomly choose one uncovered vertex
    startからblack edgeを最初にたどる
    gray/red候補の順序をRNGでランダム化する
    blackとgray/redを交互にたどるBFSを行う
    partial invariantを壊す候補を展開しない
    startへ戻る最初の実行可能cycleを追加する
return complete packing
```

BFSなので、同じstartと探索時点について最初に得るcycleはedge数が最小の実行可能cycle
である。同じ長さの候補間の選択はRNGに依存する。

## 7. Random Packings

Algorithm 1に対応する。

```text
best = none
repeat trials times:
    candidate = BFS_PACK(empty partial packing)
    if gain(candidate) > gain(best):
        best = candidate
return best
```

- `trials` は1以上でなければならない。
- 同gainの場合は先に生成されたcandidateを保持する。
- gain関数は注入可能とする。
- 初期実装のdefault gainは `number_of_cycles` とする。
- 第5節の `|H| - sum(lambda(C))` は初期移植の対象外である。

## 8. 再現性

- RNG engineは呼び出し側が所有する。
- 同じC++実装、同じ入力、同じengine実装、同じ初期stateでは同じ結果になる。
- C版独自RNGと `std::mt19937_64` の列は異なるため、C/C++間でcycle順まで同一である必要はない。
- cycleの開始vertexやcycle一覧の順序が異なっても、packing invariantを満たせば正しい。

## 9. 計算量上の注意

- 明示的gray edge数はlabelの重複度の積で増える。
- constrained BFSの探索状態はpath内の予約状況を持つため、最悪時に大きくなる。
- 初期移植はC版との意味的等価性を優先する。
- implicit gray candidates、状態圧縮、並列trialは、benchmark後の最適化とする。

