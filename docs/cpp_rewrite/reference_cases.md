# C参照実装の固定ケース

## 実行方法

```bash
make examples-sequeira-rp
make test-sequeira-rp
make -C tests run
```

記録時点の結果：

- Random Packings専用テスト：0 failures
- 小規模生成テスト：200 pairsすべてvalid
- Cライブラリ全体：348 passed, 0 failed

## 比較時の注意

- `selected maximum gain` はdefaultのcycle count gainである。
- cycleの番号、開始vertex、巡回方向、同gainのoccurrence assignmentは一意とは限らない。
- C++版で必須なのはgraph規模、未対応数、validity、および指定した候補中の最大gainである。
- 同一seedのC/C++完全一致は要求しない。C++版内部での再現性は要求する。

## ケース一覧

| Case | S | P | vertices | red+gray candidates | unmatched | C参照gain |
|---|---|---|---:|---:|---:|---:|
| 1 | `+1 +2 +3` | `+1 +2 +3` | 16 | 14 | 0 | 4 |
| 2 | `+1 +2 +3 +4` | `+1 -3 -2 +4` | 20 | 18 | 0 | 4 |
| 3 | `+1 +2 +1 -2 +3` | `+1 -2 +1 +2 +3` | 24 | 30 | 0 | 4 |
| 4 | `+1 +2 +2 +3` | `+2 -3 +4` | 18 | 15 | 3 | 2 |
| 5 | `+1 -2 -2 -1 -2 +3` | `+2 +2 -1 +2 -4 +3` | 28 | 38 | 2 | 4 |

## Case 1: 同一で重複なし

パラメータ：`trials=6`, `seed=11`。

```text
BFS_PACK candidates: 4 4 4 4 4 4
selected maximum gain: 4
validator: VALID
unmatched: 0
```

必須対応：

```text
S[0]=+1 <-> P[0]=+1
S[1]=+2 <-> P[1]=+2
S[2]=+3 <-> P[2]=+3
```

保存された4隣接がそれぞれ4-vertex cycleになる。

## Case 2: orientationと順序が異なる

```text
S[0]=+1 <-> P[0]=+1
S[1]=+2 <-> P[2]=-2
S[2]=+3 <-> P[1]=-3
S[3]=+4 <-> P[3]=+4
unmatched=0, gain=4, validator=VALID
```

orientationが反対でもlabelは対応し、gray edgeは同じsigned extremity同士を結ぶ。

## Case 3: replicaあり

label 1と2に複数occurrenceがあり、複数の対応候補が存在する。どのvalid対応を選ぶかは
探索順に依存してよい。

```text
vertices=24
red+gray candidates=30
unmatched=0
gain=4
validator=VALID
```

追加条件：同じS occurrenceが二つのP occurrenceへ対応してはならない。gray twinは必ず
同じoccurrence pairを表す。

## Case 4: 不均衡

```text
S = +1 +2 +2 +3
P = +2 -3 +4
```

label count差から、未対応は必ず3個になる。

- Sのlabel 1：1個未対応
- Sのlabel 2：1個未対応
- Pのlabel 4：1個未対応

どちらのlabel 2 occurrenceをP[0]へ対応させるかは一意でない。

```text
unmatched=3
gain=2
validator=VALID
```

## Case 5: 論文Fig. 1

入力から論文の仮想番兵 `+0` と右番兵を除いたものを使う。

```text
S = +1 -2 -2 -1 -2 +3
P = +2 +2 -1 +2 -4 +3
```

C参照実装の `trials=10`, `seed=42`：

```text
BFS_PACK candidates: 4 4 4 4 4 4 4 4 3 4
selected maximum gain: 4
validator: VALID
unmatched=2
```

必須の未対応label：

- S側のlabel 1 occurrenceが1個
- P側のlabel 4 occurrenceが1個

label 2はS/Pとも3 occurrenceなので、3組すべてが一対一対応する。

## Property test

長さ0〜6、label 1〜3、orientationをランダム生成した少なくとも200 pairについて、
次を検査する。

1. `BFS_PACK` が停止してcomplete packingを返す。
2. complete validatorがtrue。
3. 選択red数が `sum_label(abs(occ(label,S)-occ(label,P)))` と一致する。
4. 対応するoccurrenceのlabelが一致する。
5. 同じoccurrenceを二重使用しない。
6. 同じC++ seed/engine stateで同じ結果になる。

