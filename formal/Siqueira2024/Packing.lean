import GenomeLib.SignedString
import GenomeLib.Completion
import Mathlib.Data.Fintype.Prod
import Mathlib.Data.Finset.Prod

set_option linter.style.header false

/-!
# Siqueira et al. (2024), Section 2–3: cycle packings as gene assignments

In a cycle packing of `G(S, P)` the gray edges encode a one-to-one mapping
between occurrences of the same gene in `S` and `P`, and the red edges mark the
occurrences left without a correspondent (Section 2).  We formalise a packing
through this *assignment*:

* `M`  : matched pairs `(i, j)` (gray edges between occurrence `i` of `S` and
  occurrence `j` of `P`; the two twin gray edges are chosen together),
* `RS` : occurrences of `S` whose red edge is used,
* `RP` : occurrences of `P` whose red edge is used.

`IsPartial` is the paper's partial cycle packing (conditions 1–4 with `≤` on
red edges), `IsComplete` adds that every occurrence is covered.  The cycle
structure itself (needed only to *evaluate* the gain) is not modelled here.

Main results:

* `complete_counts` — in a complete packing, for every gene `α` there are exactly
  `min(occ(α,S), occ(α,P))` correspondences and exactly
  `max(0, occ(α,S) − occ(α,P))` red edges in `S` (conditions 3–4 with `=`).
* `step_exists` — the claim in Section 3 that BFS_PACK never gets stuck: every
  incomplete partial packing can be extended.
* `packingSystem` — the instance of the generic `PartialSystem`, from which
  BFS_PACK, crossover and mutation correctness follow.
-/

namespace Siqueira2024

open GenomeLib GenomeLib.SString Finset

variable {S P : SString}

/-- Label of occurrence `i`. -/
abbrev lab (S : SString) (i : Fin S.length) : ℕ := (S.get i).label

/-- A partial assignment of correspondences (gray edges) and red edges. -/
structure Assignment (S P : SString) where
  M : Finset (Fin S.length × Fin P.length)
  RS : Finset (Fin S.length)
  RP : Finset (Fin P.length)
  deriving DecidableEq

namespace Assignment

variable (A : Assignment S P)

/-- The empty partial packing. -/
def empty (S P : SString) : Assignment S P := ⟨∅, ∅, ∅⟩

/-- Number of red edges of `S` on gene `α`. -/
def redS (α : ℕ) : ℕ := (A.RS.filter fun i => lab S i = α).card

/-- Number of red edges of `P` on gene `α`. -/
def redP (α : ℕ) : ℕ := (A.RP.filter fun j => lab P j = α).card

/-- Number of correspondences on gene `α`. -/
def matched (α : ℕ) : ℕ := (A.M.filter fun p => lab S p.1 = α).card

def coveredS (i : Fin S.length) : Prop := i ∈ A.RS ∨ ∃ j, (i, j) ∈ A.M
def coveredP (j : Fin P.length) : Prop := j ∈ A.RP ∨ ∃ i, (i, j) ∈ A.M

instance (i : Fin S.length) : Decidable (A.coveredS i) := by unfold coveredS; infer_instance
instance (j : Fin P.length) : Decidable (A.coveredP j) := by unfold coveredP; infer_instance

/-- Uncovered occurrences (uncovered vertices of the adjacency graph, up to the
factor 2 for the two extremities of a gene). -/
def uncovered : ℕ :=
  (univ.filter fun i => ¬ A.coveredS i).card + (univ.filter fun j => ¬ A.coveredP j).card

/-- Partial cycle packing (Section 3, conditions 1–4). -/
def IsPartial : Prop :=
  (∀ p ∈ A.M, lab S p.1 = lab P p.2) ∧
  (∀ p ∈ A.M, ∀ q ∈ A.M, p.1 = q.1 → p = q) ∧
  (∀ p ∈ A.M, ∀ q ∈ A.M, p.2 = q.2 → p = q) ∧
  (∀ i ∈ A.RS, ∀ p ∈ A.M, p.1 ≠ i) ∧
  (∀ j ∈ A.RP, ∀ p ∈ A.M, p.2 ≠ j) ∧
  (∀ i ∈ A.RS, A.redS (lab S i) ≤ occ (lab S i) S - occ (lab S i) P) ∧
  (∀ j ∈ A.RP, A.redP (lab P j) ≤ occ (lab P j) P - occ (lab P j) S)

-- The 7-fold conjunction of bounded quantifiers exceeds the default instance-search budget.
set_option synthInstance.maxSize 4096 in
set_option synthInstance.maxHeartbeats 400000 in
instance : Decidable A.IsPartial := by unfold IsPartial; infer_instance

/-- Complete cycle packing: partial and every occurrence covered. -/
def IsComplete : Prop := A.IsPartial ∧ (∀ i, A.coveredS i) ∧ (∀ j, A.coveredP j)

instance : Decidable A.IsComplete := by unfold IsComplete; infer_instance

/-- `A ≤ B`: `B` keeps every decision of `A`. -/
def Le (A B : Assignment S P) : Prop := A.M ⊆ B.M ∧ A.RS ⊆ B.RS ∧ A.RP ⊆ B.RP

theorem empty_partial : (empty S P).IsPartial := by
  simp [IsPartial, empty]

/-! ## Quotas hold for every gene -/

theorem quotaS_all (hA : A.IsPartial) (α : ℕ) : A.redS α ≤ occ α S - occ α P := by
  by_cases h : A.redS α = 0
  · omega
  · obtain ⟨i, hi⟩ := card_pos.mp (Nat.pos_of_ne_zero h)
    rw [mem_filter] at hi
    have := hA.2.2.2.2.2.1 i hi.1
    rw [hi.2] at this
    exact this

theorem quotaP_all (hA : A.IsPartial) (α : ℕ) : A.redP α ≤ occ α P - occ α S := by
  by_cases h : A.redP α = 0
  · omega
  · obtain ⟨j, hj⟩ := card_pos.mp (Nat.pos_of_ne_zero h)
    rw [mem_filter] at hj
    have := hA.2.2.2.2.2.2 j hj.1
    rw [hj.2] at this
    exact this

/-! ## Counting occurrences of a gene -/

/-- Occurrences of `α` in `S` that are free (uncovered). -/
def freeS (α : ℕ) : ℕ := (univ.filter fun i => lab S i = α ∧ ¬ A.coveredS i).card
def freeP (α : ℕ) : ℕ := (univ.filter fun j => lab P j = α ∧ ¬ A.coveredP j).card

theorem matchedS_eq (hA : A.IsPartial) (α : ℕ) :
    (univ.filter fun i => lab S i = α ∧ ∃ j, (i, j) ∈ A.M).card = A.matched α := by
  rw [matched, ← card_image_of_injOn (f := Prod.fst)]
  · congr 1
    ext i
    simp only [mem_filter, mem_univ, true_and, mem_image]
    constructor
    · rintro ⟨hl, j, hj⟩; exact ⟨(i, j), ⟨hj, hl⟩, rfl⟩
    · rintro ⟨⟨i', j⟩, ⟨hj, hl⟩, rfl⟩; exact ⟨hl, j, hj⟩
  · intro p hp q hq h
    exact hA.2.1 p (mem_filter.mp hp).1 q (mem_filter.mp hq).1 h

theorem matchedP_eq (hA : A.IsPartial) (α : ℕ) :
    (univ.filter fun j => lab P j = α ∧ ∃ i, (i, j) ∈ A.M).card = A.matched α := by
  rw [matched, ← card_image_of_injOn (f := Prod.snd)]
  · congr 1
    ext j
    simp only [mem_filter, mem_univ, true_and, mem_image]
    constructor
    · rintro ⟨hl, i, hi⟩; exact ⟨(i, j), ⟨hi, by rw [hA.1 _ hi]; exact hl⟩, rfl⟩
    · rintro ⟨⟨i, j'⟩, ⟨hi, hl⟩, rfl⟩; exact ⟨by rw [← hA.1 _ hi]; exact hl, i, hi⟩
  · intro p hp q hq h
    exact hA.2.2.1 p (mem_filter.mp hp).1 q (mem_filter.mp hq).1 h

/-- `occ(α, S) = matched + red + free`. -/
theorem occS_split (hA : A.IsPartial) (α : ℕ) :
    occ α S = A.matched α + A.redS α + A.freeS α := by
  classical
  rw [occ_eq_card, ← A.matchedS_eq hA α, redS, freeS]
  set T := univ.filter fun i : Fin S.length => (S.get i).label = α
  rw [← card_filter_add_card_filter_not (s := T) (fun i => ∃ j, (i, j) ∈ A.M),
    ← card_filter_add_card_filter_not (s := T.filter fun i => ¬ ∃ j, (i, j) ∈ A.M)
      (fun i => i ∈ A.RS)]
  rw [add_assoc]
  congr 1
  · congr 1; ext i; simp [T, lab]
  · congr 1
    · congr 1; ext i
      simp only [T, mem_filter, mem_univ, true_and]
      constructor
      · rintro ⟨⟨h1, _⟩, h3⟩; exact ⟨h3, h1⟩
      · rintro ⟨h3, h1⟩
        refine ⟨⟨h1, ?_⟩, h3⟩
        rintro ⟨j, hj⟩
        exact hA.2.2.2.1 i h3 _ hj rfl
    · congr 1; ext i; simp [T, coveredS]; tauto

theorem occP_split (hA : A.IsPartial) (α : ℕ) :
    occ α P = A.matched α + A.redP α + A.freeP α := by
  classical
  rw [occ_eq_card, ← A.matchedP_eq hA α, redP, freeP]
  set T := univ.filter fun j : Fin P.length => (P.get j).label = α
  rw [← card_filter_add_card_filter_not (s := T) (fun j => ∃ i, (i, j) ∈ A.M),
    ← card_filter_add_card_filter_not (s := T.filter fun j => ¬ ∃ i, (i, j) ∈ A.M)
      (fun j => j ∈ A.RP)]
  rw [add_assoc]
  congr 1
  · congr 1; ext j; simp [T, lab]
  · congr 1
    · congr 1; ext j
      simp only [T, mem_filter, mem_univ, true_and]
      constructor
      · rintro ⟨⟨h1, _⟩, h3⟩; exact ⟨h3, h1⟩
      · rintro ⟨h3, h1⟩
        refine ⟨⟨h1, ?_⟩, h3⟩
        rintro ⟨i, hi⟩
        exact hA.2.2.2.2.1 j h3 _ hi rfl
    · congr 1; ext j; simp [T, coveredP]; tauto

/-- **Complete packings have the exact counts of Section 2.**  For every gene
`α`: `min(occ(α,S), occ(α,P))` correspondences, `max(0, occ(α,S) − occ(α,P))`
red edges in `S` and `max(0, occ(α,P) − occ(α,S))` in `P`. -/
theorem complete_counts (hA : A.IsComplete) (α : ℕ) :
    A.matched α = min (occ α S) (occ α P) ∧
      A.redS α = occ α S - occ α P ∧ A.redP α = occ α P - occ α S := by
  have hS := A.occS_split hA.1 α
  have hP := A.occP_split hA.1 α
  have hfS : A.freeS α = 0 := by
    rw [freeS, card_eq_zero, filter_eq_empty_iff]; intro i _ h; exact h.2 (hA.2.1 i)
  have hfP : A.freeP α = 0 := by
    rw [freeP, card_eq_zero, filter_eq_empty_iff]; intro j _ h; exact h.2 (hA.2.2 j)
  have q1 := A.quotaS_all hA.1 α
  have q2 := A.quotaP_all hA.1 α
  refine ⟨?_, ?_, ?_⟩ <;> omega

/-! ## BFS_PACK never gets stuck -/

theorem coveredS_mono {A B : Assignment S P} (h : Le A B) {i : Fin S.length}
    (hi : A.coveredS i) : B.coveredS i := by
  rcases hi with hi | ⟨j, hj⟩
  · exact Or.inl (h.2.1 hi)
  · exact Or.inr ⟨j, h.1 hj⟩

theorem coveredP_mono {A B : Assignment S P} (h : Le A B) {j : Fin P.length}
    (hj : A.coveredP j) : B.coveredP j := by
  rcases hj with hj | ⟨i, hi⟩
  · exact Or.inl (h.2.2 hj)
  · exact Or.inr ⟨i, h.1 hi⟩

theorem uncovered_lt {A B : Assignment S P} (h : Le A B)
    (hnew : (∃ i, ¬ A.coveredS i ∧ B.coveredS i) ∨ (∃ j, ¬ A.coveredP j ∧ B.coveredP j)) :
    B.uncovered < A.uncovered := by
  have hS : (univ.filter fun i => ¬ B.coveredS i) ⊆ (univ.filter fun i => ¬ A.coveredS i) := by
    intro i; simp only [mem_filter, mem_univ, true_and]; exact mt (coveredS_mono h)
  have hP : (univ.filter fun j => ¬ B.coveredP j) ⊆ (univ.filter fun j => ¬ A.coveredP j) := by
    intro j; simp only [mem_filter, mem_univ, true_and]; exact mt (coveredP_mono h)
  unfold uncovered
  rcases hnew with ⟨i, hA, hB⟩ | ⟨j, hA, hB⟩
  · have : (univ.filter fun i => ¬ B.coveredS i) ⊂ (univ.filter fun i => ¬ A.coveredS i) :=
      Finset.ssubset_iff_subset_ne.mpr ⟨hS, fun he => by
        have : i ∈ univ.filter fun i => ¬ A.coveredS i := by simp [hA]
        rw [← he] at this; simp at this; exact this hB⟩
    have := card_lt_card this
    have := card_le_card hP
    omega
  · have : (univ.filter fun j => ¬ B.coveredP j) ⊂ (univ.filter fun j => ¬ A.coveredP j) :=
      Finset.ssubset_iff_subset_ne.mpr ⟨hP, fun he => by
        have : j ∈ univ.filter fun j => ¬ A.coveredP j := by simp [hA]
        rw [← he] at this; simp at this; exact this hB⟩
    have := card_lt_card this
    have := card_le_card hS
    omega

/-- Counting core of "an uncovered vertex always has an available edge". -/
theorem free_arith (oS oP m rS rP fS fP : ℕ) (h1 : oS = m + rS + fS) (h2 : oP = m + rP + fP)
    (q1 : rS ≤ oS - oP) (q2 : rP ≤ oP - oS) (hf : 0 < fS) (hfP : fP = 0) : rS < oS - oP := by
  omega

theorem not_coveredS {i : Fin S.length} (hi : ¬ A.coveredS i) :
    i ∉ A.RS ∧ ∀ j, (i, j) ∉ A.M := by
  simp only [coveredS, not_or, not_exists] at hi; exact hi

theorem not_coveredP {j : Fin P.length} (hj : ¬ A.coveredP j) :
    j ∉ A.RP ∧ ∀ i, (i, j) ∉ A.M := by
  simp only [coveredP, not_or, not_exists] at hj; exact hj

/-- Adding a correspondence between two free occurrences of the same gene. -/
theorem partial_addPair (hA : A.IsPartial) {i : Fin S.length} {j : Fin P.length}
    (hi : ¬ A.coveredS i) (hj : ¬ A.coveredP j) (hl : lab S i = lab P j) :
    ({ A with M := insert (i, j) A.M } : Assignment S P).IsPartial := by
  obtain ⟨hl0, hinjS, hinjP, hdS, hdP, hqS, hqP⟩ := hA
  obtain ⟨hiR, hiM⟩ := A.not_coveredS hi
  obtain ⟨hjR, hjM⟩ := A.not_coveredP hj
  refine ⟨?_, ?_, ?_, ?_, ?_, hqS, hqP⟩
  · intro p hp; rcases mem_insert.mp hp with rfl | hp
    · exact hl
    · exact hl0 p hp
  · intro p hp q hq h
    rcases mem_insert.mp hp with rfl | hp <;> rcases mem_insert.mp hq with rfl | hq
    · rfl
    · exact absurd (by rw [show q = (i, q.2) from Prod.ext h.symm rfl] at hq; exact hq) (hiM q.2)
    · exact absurd (by rw [show p = (i, p.2) from Prod.ext h rfl] at hp; exact hp) (hiM p.2)
    · exact hinjS p hp q hq h
  · intro p hp q hq h
    rcases mem_insert.mp hp with rfl | hp <;> rcases mem_insert.mp hq with rfl | hq
    · rfl
    · exact absurd (by rw [show q = (q.1, j) from Prod.ext rfl h.symm] at hq; exact hq) (hjM q.1)
    · exact absurd (by rw [show p = (p.1, j) from Prod.ext rfl h] at hp; exact hp) (hjM p.1)
    · exact hinjP p hp q hq h
  · intro i' hi' p hp; rcases mem_insert.mp hp with rfl | hp
    · intro h; exact hiR (by rw [show i = i' from h]; exact hi')
    · exact hdS i' hi' p hp
  · intro j' hj' p hp; rcases mem_insert.mp hp with rfl | hp
    · intro h; exact hjR (by rw [show j = j' from h]; exact hj')
    · exact hdP j' hj' p hp

theorem redS_insert {i : Fin S.length} (hi : i ∉ A.RS) (α : ℕ) :
    ({ A with RS := insert i A.RS } : Assignment S P).redS α =
      A.redS α + if lab S i = α then 1 else 0 := by
  simp only [redS, filter_insert]
  split_ifs with h
  · rw [card_insert_of_notMem (by simp [hi])]
  · rfl

theorem redP_insert {j : Fin P.length} (hj : j ∉ A.RP) (α : ℕ) :
    ({ A with RP := insert j A.RP } : Assignment S P).redP α =
      A.redP α + if lab P j = α then 1 else 0 := by
  simp only [redP, filter_insert]
  split_ifs with h
  · rw [card_insert_of_notMem (by simp [hj])]
  · rfl

/-- Marking a free occurrence of `S` as unmatched (red edge), within quota. -/
theorem partial_addRedS (hA : A.IsPartial) {i : Fin S.length} (hi : ¬ A.coveredS i)
    (hq : A.redS (lab S i) < occ (lab S i) S - occ (lab S i) P) :
    ({ A with RS := insert i A.RS } : Assignment S P).IsPartial := by
  obtain ⟨hl0, hinjS, hinjP, hdS, hdP, hqS, hqP⟩ := hA
  obtain ⟨hiR, hiM⟩ := A.not_coveredS hi
  refine ⟨hl0, hinjS, hinjP, ?_, hdP, ?_, hqP⟩
  · intro i' hi' p hp; rcases mem_insert.mp hi' with rfl | hi'
    · intro h; exact hiM p.2 (by rw [← h]; exact hp)
    · exact hdS i' hi' p hp
  · intro i' hi'
    rw [A.redS_insert hiR]
    rcases mem_insert.mp hi' with rfl | hi'
    · simp only [if_true]; omega
    · have := hqS i' hi'
      split_ifs with h
      · rw [← h]; rw [← h] at this; omega
      · simpa using this

theorem partial_addRedP (hA : A.IsPartial) {j : Fin P.length} (hj : ¬ A.coveredP j)
    (hq : A.redP (lab P j) < occ (lab P j) P - occ (lab P j) S) :
    ({ A with RP := insert j A.RP } : Assignment S P).IsPartial := by
  obtain ⟨hl0, hinjS, hinjP, hdS, hdP, hqS, hqP⟩ := hA
  obtain ⟨hjR, hjM⟩ := A.not_coveredP hj
  refine ⟨hl0, hinjS, hinjP, hdS, ?_, hqS, ?_⟩
  · intro j' hj' p hp; rcases mem_insert.mp hj' with rfl | hj'
    · intro h; exact hjM p.1 (by rw [← h]; exact hp)
    · exact hdP j' hj' p hp
  · intro j' hj'
    rw [A.redP_insert hjR]
    rcases mem_insert.mp hj' with rfl | hj'
    · simp only [if_true]; omega
    · have := hqP j' hj'
      split_ifs with h
      · rw [← h]; rw [← h] at this; omega
      · simpa using this

/-- **Section 3: BFS_PACK never gets stuck.**  Every partial but incomplete
packing can be extended by one more decision (a correspondence or a red edge)
while remaining a partial packing. -/
theorem step_exists (hA : A.IsPartial) (hc : ¬ A.IsComplete) :
    ∃ B : Assignment S P, B.IsPartial ∧ Le A B ∧ B.uncovered < A.uncovered := by
  classical
  have hnot : (∃ i, ¬ A.coveredS i) ∨ (∃ j, ¬ A.coveredP j) := by
    by_contra h
    push Not at h
    exact hc ⟨hA, h.1, h.2⟩
  rcases hnot with ⟨i, hi⟩ | ⟨j, hj⟩
  · set α := lab S i
    by_cases hfree : ∃ j, lab P j = α ∧ ¬ A.coveredP j
    · obtain ⟨j, hjl, hj⟩ := hfree
      refine ⟨{ A with M := insert (i, j) A.M }, A.partial_addPair hA hi hj hjl.symm,
        ⟨subset_insert _ _, subset_rfl, subset_rfl⟩, uncovered_lt ⟨subset_insert _ _,
          subset_rfl, subset_rfl⟩ (Or.inl ⟨i, hi, Or.inr ⟨j, mem_insert_self _ _⟩⟩)⟩
    · push Not at hfree
      have hfP : A.freeP α = 0 := by
        rw [freeP, card_eq_zero, filter_eq_empty_iff]
        intro j _ h; exact h.2 (hfree j h.1)
      have hfS : 0 < A.freeS α := card_pos.mpr ⟨i, by simp [hi, α]⟩
      have hq := free_arith _ _ _ _ _ _ _ (A.occS_split hA α) (A.occP_split hA α)
        (A.quotaS_all hA α) (A.quotaP_all hA α) hfS hfP
      refine ⟨{ A with RS := insert i A.RS }, A.partial_addRedS hA hi hq,
        ⟨subset_rfl, subset_insert _ _, subset_rfl⟩, uncovered_lt ⟨subset_rfl,
          subset_insert _ _, subset_rfl⟩ (Or.inl ⟨i, hi, Or.inl (mem_insert_self _ _)⟩)⟩
  · set α := lab P j
    by_cases hfree : ∃ i, lab S i = α ∧ ¬ A.coveredS i
    · obtain ⟨i, hil, hi⟩ := hfree
      refine ⟨{ A with M := insert (i, j) A.M }, A.partial_addPair hA hi hj hil,
        ⟨subset_insert _ _, subset_rfl, subset_rfl⟩, uncovered_lt ⟨subset_insert _ _,
          subset_rfl, subset_rfl⟩ (Or.inr ⟨j, hj, Or.inr ⟨i, mem_insert_self _ _⟩⟩)⟩
    · push Not at hfree
      have hfS : A.freeS α = 0 := by
        rw [freeS, card_eq_zero, filter_eq_empty_iff]
        intro i _ h; exact h.2 (hfree i h.1)
      have hfP : 0 < A.freeP α := card_pos.mpr ⟨j, by simp [hj, α]⟩
      have hq := free_arith _ _ _ _ _ _ _ (A.occP_split hA α) (A.occS_split hA α)
        (A.quotaP_all hA α) (A.quotaS_all hA α) hfP hfS
      refine ⟨{ A with RP := insert j A.RP }, A.partial_addRedP hA hj hq,
        ⟨subset_rfl, subset_rfl, subset_insert _ _⟩, uncovered_lt ⟨subset_rfl,
          subset_rfl, subset_insert _ _⟩ (Or.inr ⟨j, hj, Or.inl (mem_insert_self _ _)⟩)⟩

/-- Removing decisions keeps a packing partial (used by mutation). -/
theorem partial_of_le {A B : Assignment S P} (h : Le A B) (hB : B.IsPartial) : A.IsPartial := by
  obtain ⟨hl0, hinjS, hinjP, hdS, hdP, hqS, hqP⟩ := hB
  have hrS : ∀ α, A.redS α ≤ B.redS α := fun α => card_le_card (filter_subset_filter _ h.2.1)
  have hrP : ∀ α, A.redP α ≤ B.redP α := fun α => card_le_card (filter_subset_filter _ h.2.2)
  refine ⟨fun p hp => hl0 p (h.1 hp), fun p hp q hq => hinjS p (h.1 hp) q (h.1 hq),
    fun p hp q hq => hinjP p (h.1 hp) q (h.1 hq), fun i hi p hp => hdS i (h.2.1 hi) p (h.1 hp),
    fun j hj p hp => hdP j (h.2.2 hj) p (h.1 hp), fun i hi => le_trans (hrS _) (hqS i (h.2.1 hi)),
    fun j hj => le_trans (hrP _) (hqP j (h.2.2 hj))⟩

end Assignment

/-- The packing problem as a generic `PartialSystem`. -/
def packingSystem (S P : SString) : PartialSystem (Assignment S P) where
  Partial := Assignment.IsPartial
  Complete := Assignment.IsComplete
  le := Assignment.Le
  le_refl _ := ⟨subset_rfl, subset_rfl, subset_rfl⟩
  le_trans _ _ _ h₁ h₂ := ⟨h₁.1.trans h₂.1, h₁.2.1.trans h₂.2.1, h₁.2.2.trans h₂.2.2⟩
  uncovered := Assignment.uncovered
  complete_partial _ h := h.1
  step := fun A hA hc => A.step_exists hA hc

/-- A decision that can be added to a packing (a piece of a cycle). -/
inductive Decision (S P : SString) where
  | pair (i : Fin S.length) (j : Fin P.length)
  | redS (i : Fin S.length)
  | redP (j : Fin P.length)

def Assignment.add (A : Assignment S P) : Decision S P → Assignment S P
  | .pair i j => { A with M := insert (i, j) A.M }
  | .redS i => { A with RS := insert i A.RS }
  | .redP j => { A with RP := insert j A.RP }

/-- Keep only the decisions satisfying `keep` (mutation removes the others). -/
def Assignment.restrict (A : Assignment S P) (keepM : Fin S.length × Fin P.length → Bool)
    (keepS : Fin S.length → Bool) (keepP : Fin P.length → Bool) : Assignment S P :=
  ⟨A.M.filter (keepM · = true), A.RS.filter (keepS · = true), A.RP.filter (keepP · = true)⟩

theorem Assignment.restrict_partial (A : Assignment S P) (hA : A.IsPartial) keepM keepS keepP :
    (A.restrict keepM keepS keepP).IsPartial :=
  Assignment.partial_of_le ⟨filter_subset _ _, filter_subset _ _, filter_subset _ _⟩ hA

instance : DecidablePred (packingSystem S P).Partial := fun A =>
  inferInstanceAs (Decidable A.IsPartial)

end Siqueira2024
