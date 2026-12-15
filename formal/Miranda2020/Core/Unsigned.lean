import Miranda2020.Core.Ops
import GenomeLib.Potential
import Mathlib.Tactic.IntervalCases
import Mathlib.Tactic.Zify

set_option linter.style.header false

/-!
# Unsigned rearrangement models

An operation is a permutation of positions together with its length.  The
three unsigned models of the paper are

* `r`  : reversals `ρ(i,j)` with `i < j`,
* `t`  : transpositions `τ(i,j,k)`,
* `rt` : both,

restricted to length at most `λ` (written `lam`, since `λ` is a Lean keyword).
The cost of an operation of length `L` is `L ^ α`.
-/

namespace Miranda2020
namespace Core

open GenomeLib

open Finset

variable {n : Nat}

/-- An unsigned rearrangement: a position permutation and its length `|β|`. -/
structure UOp (n : ℕ) where
  perm : Equiv.Perm (Fin n)
  len : ℕ

/-- The unsigned rearrangement system with cost `f(β) = |β|^α`. -/
def uSys (n α : ℕ) : System (Equiv.Perm (Fin n)) (UOp n) where
  act π o := π * o.perm
  cost o := o.len ^ α

@[simp] theorem uSys_act (α : ℕ) (π : Equiv.Perm (Fin n)) (o : UOp n) :
    (uSys n α).act π o = π * o.perm := rfl

@[simp] theorem uSys_cost (α : ℕ) (o : UOp n) : (uSys n α).cost o = o.len ^ α := rfl

/-- `β` is a `λ`-reversal `ρ(i, j)` with `i < j`. -/
def IsRev (lam : ℕ) (o : UOp n) : Prop :=
  ∃ i j : Fin n, i < j ∧ o.perm = reversal i j ∧ o.len = j.val - i.val + 1 ∧ o.len ≤ lam

/-- `β` is a `λ`-transposition `τ(i, j, k)`. -/
def IsTr (lam : ℕ) (o : UOp n) : Prop :=
  ∃ (i j k : ℕ) (hij : i < j) (hjk : j < k) (hk : k ≤ n),
    o.perm = transposition i j k hij hjk hk ∧ o.len = k - i ∧ o.len ≤ lam

/-- The unsigned models SbR, SbT, SbRT. -/
inductive UModel where
  | r
  | t
  | rt
  deriving DecidableEq, Repr

/-- The operations allowed in a model with length bound `λ`. -/
def UModel.allowed : UModel → ℕ → UOp n → Prop
  | .r, lam, o => IsRev lam o
  | .t, lam, o => IsTr lam o
  | .rt, lam, o => IsRev lam o ∨ IsTr lam o

/-- The goal of sorting: the identity permutation. -/
def Sorted (π : Equiv.Perm (Fin n)) : Prop := π = Sec3.ι n

/-- The `λ`-rearrangement distance `c^M_λ(π)` with cost `|β|^α`. -/
noncomputable def uDist (m : UModel) (lam α : ℕ) (π : Equiv.Perm (Fin n)) : ℕ :=
  (uSys n α).distance (m.allowed lam) Sorted π

theorem inv_eq_zero_of_sorted {π : Equiv.Perm (Fin n)} (h : Sorted π) : Sec3.Inv π = 0 :=
  (Sec3.inv_eq_zero_iff_eq_identity π).mpr h

theorem ent_eq_zero_of_sorted {π : Equiv.Perm (Fin n)} (h : Sorted π) : Sec4.Ent π = 0 :=
  (Sec4.ent_eq_zero_iff_eq_identity π).mpr h

/-! ## Per-operation bounds -/

theorem tr_arith (a b I E : ℕ) (ha : 1 ≤ a) (hb : 1 ≤ b) (hI : I ≤ a * b)
    (hE : E ≤ 2 * (a * b)) :
    2 * I ≤ (a + b) * (a + b - 1) ∧ 2 * E ≤ (a + b) * (a + b) ∧ 4 * I ≤ (a + b) * (a + b) := by
  obtain ⟨a', rfl⟩ : ∃ a', a = a' + 1 := ⟨a - 1, by omega⟩
  have e : a' + 1 + b - 1 = a' + b := by omega
  rw [e]
  have h4 : 4 * ((a' + 1) * b) ≤ (a' + 1 + b) * (a' + 1 + b) := by
    zify; nlinarith [sq_nonneg ((a' : ℤ) + 1 - b)]
  refine ⟨by nlinarith, by nlinarith, by nlinarith⟩

/-- Every allowed operation has length between 2 and `λ`, and satisfies
`2·Inv β ≤ L(L−1)` and `2·ent β ≤ L²`. -/
theorem allowed_bounds {m : UModel} {lam : ℕ} {o : UOp n} (h : m.allowed lam o) :
    2 ≤ o.len ∧ o.len ≤ lam ∧
      2 * Sec3.Inv o.perm ≤ o.len * (o.len - 1) ∧ 2 * Sec4.Ent o.perm ≤ o.len * o.len := by
  have hrev : IsRev lam o → 2 ≤ o.len ∧ o.len ≤ lam ∧
      2 * Sec3.Inv o.perm ≤ o.len * (o.len - 1) ∧ 2 * Sec4.Ent o.perm ≤ o.len * o.len := by
    rintro ⟨i, j, hij, hp, hl, hlam⟩
    have hij' := Fin.lt_def.mp hij
    rw [hp, hl]
    refine ⟨by omega, by omega, ?_, ?_⟩
    · have := two_mul_inv_reversal_le i j (le_of_lt hij)
      simpa using this
    · exact two_mul_ent_reversal_le i j (le_of_lt hij)
  have htr : IsTr lam o → 2 ≤ o.len ∧ o.len ≤ lam ∧
      2 * Sec3.Inv o.perm ≤ o.len * (o.len - 1) ∧ 2 * Sec4.Ent o.perm ≤ o.len * o.len := by
    rintro ⟨i, j, k, hij, hjk, hk, hp, hl, hlam⟩
    rw [hp, hl]
    have hI := inv_transposition_le i j k hij hjk hk
    have hE := ent_transposition_le i j k hij hjk hk
    have e : k - i = (k - j) + (j - i) := by omega
    have := tr_arith (k - j) (j - i) _ _ (by omega) (by omega) hI hE
    rw [e]
    exact ⟨by omega, by omega, this.1, this.2.1⟩
  cases m with
  | r => exact hrev h
  | t => exact htr h
  | rt => exact h.elim hrev htr

/-- Transpositions satisfy the sharper `4·Inv τ ≤ L²` (Lemma 3, `λ/4`). -/
theorem tr_inv_bound {lam : ℕ} {o : UOp n} (h : IsTr lam o) :
    4 * Sec3.Inv o.perm ≤ o.len * o.len := by
  obtain ⟨i, j, k, hij, hjk, hk, hp, hl, _⟩ := h
  rw [hp, hl]
  have hI := inv_transposition_le i j k hij hjk hk
  have hE := ent_transposition_le i j k hij hjk hk
  have e : k - i = (k - j) + (j - i) := by omega
  rw [e]
  exact (tr_arith (k - j) (j - i) _ _ (by omega) (by omega) hI hE).2.2

theorem short_arith (a b : ℕ) (h1 : 1 ≤ a) (h2 : 1 ≤ b) (h3 : a + b ≤ 3) :
    3 * (a * b) ≤ 2 * (a + b) := by
  have : a ≤ 2 := by omega
  have : b ≤ 2 := by omega
  interval_cases a <;> interval_cases b <;> omega

/-- Lemma 15: short transpositions (`λ = 3`) satisfy `3·Inv τ ≤ 2·|τ|`. -/
theorem tr_inv_bound_short {o : UOp n} (h : IsTr 3 o) :
    3 * Sec3.Inv o.perm ≤ 2 * o.len := by
  obtain ⟨i, j, k, hij, hjk, hk, hp, hl, hlam⟩ := h
  rw [hp, hl]
  have hI := inv_transposition_le i j k hij hjk hk
  have key := short_arith (k - j) (j - i) (by omega) (by omega) (by omega)
  have e : k - i = (k - j) + (j - i) := by omega
  rw [e]
  omega

/-! ## Generic lower bounds -/

/-- If every allowed operation satisfies `a·Inv β ≤ b·f(β)`, then
`a·Inv π ≤ b·c^M_λ(π)`. -/
theorem le_uDist_inv (m : UModel) (lam α a b : ℕ)
    (hop : ∀ o : UOp n, m.allowed lam o → a * Sec3.Inv o.perm ≤ b * o.len ^ α)
    (π : Equiv.Perm (Fin n))
    (hne : ((uSys n α).sortCosts (m.allowed lam) Sorted π).Nonempty) :
    a * Sec3.Inv π ≤ b * uDist m lam α π := by
  refine (uSys n α).le_distance _ _ Sec3.Inv a b (fun _ h => inv_eq_zero_of_sorted h) ?_ π hne
  intro σ o ho
  have h1 := inv_le_inv_mul_add σ o.perm
  have h2 := hop o ho
  simp only [uSys_act, uSys_cost]
  nlinarith

/-- Same with the entropy potential. -/
theorem le_uDist_ent (m : UModel) (lam α a b : ℕ)
    (hop : ∀ o : UOp n, m.allowed lam o → a * Sec4.Ent o.perm ≤ b * o.len ^ α)
    (π : Equiv.Perm (Fin n))
    (hne : ((uSys n α).sortCosts (m.allowed lam) Sorted π).Nonempty) :
    a * Sec4.Ent π ≤ b * uDist m lam α π := by
  refine (uSys n α).le_distance _ _ Sec4.Ent a b (fun _ h => ent_eq_zero_of_sorted h) ?_ π hne
  intro σ o ho
  have h1 := ent_le_ent_mul_add σ o.perm
  have h2 := hop o ho
  simp only [uSys_act, uSys_cost]
  nlinarith

/-! ## The adjacent-swap witness -/

/-- The super-short operation `ρ(i, i+1) = τ(i, i+1, i+2)` of length 2. -/
def adjOp (i j : Fin n) : UOp n := ⟨reversal i j, 2⟩

theorem adjOp_allowed (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) (i j : Fin n)
    (hadj : i.val + 1 = j.val) : m.allowed lam (adjOp i j) := by
  have hrev : IsRev lam (adjOp i j) :=
    ⟨i, j, Fin.lt_def.mpr (by omega), rfl, by simp [adjOp]; omega, hlam⟩
  have htr : IsTr lam (adjOp i j) := by
    have hk : i.val + 2 ≤ n := by have := j.isLt; omega
    refine ⟨i.val, i.val + 1, i.val + 2, by omega, by omega, hk, ?_, by simp [adjOp], hlam⟩
    rw [transposition_adjacent_eq i.val hk]
    simp only [adjOp]
    congr 1
    exact Fin.ext hadj.symm
  cases m with
  | r => exact hrev
  | t => exact htr
  | rt => exact Or.inl hrev

/-- Lemma 1 + adjacent swap: from any unsorted permutation some allowed
length-2 operation removes exactly one inversion. -/
theorem exists_adj_step (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam)
    (π : Equiv.Perm (Fin n)) (h : Sec3.Inv π ≠ 0) :
    ∃ o : UOp n, m.allowed lam o ∧ o.len = 2 ∧ Sec3.Inv (π * o.perm) + 1 = Sec3.Inv π := by
  obtain ⟨i, j, hadj, hinv⟩ :=
    Sec3.exists_adjacent_inversion_of_inv_pos π (Nat.pos_of_ne_zero h)
  refine ⟨adjOp i j, adjOp_allowed m hlam i j hadj, rfl, ?_⟩
  exact inv_reversal_adjacent π i j hadj hinv.2

/-- **Lemma 5 / Lemma 20.**  Every permutation can be sorted by allowed
length-2 operations with total cost at most `2^α · Inv(π)`. -/
theorem exists_sort_le (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) (α : ℕ)
    (π : Equiv.Perm (Fin n)) :
    ∃ L : List (UOp n), (∀ o ∈ L, m.allowed lam o) ∧ Sorted ((uSys n α).run π L) ∧
      (uSys n α).total L ≤ 2 ^ α * Sec3.Inv π := by
  have := (uSys n α).upper_bound (m.allowed lam) Sec3.Inv 1 (2 ^ α) (by
    intro σ hσ
    obtain ⟨o, ho, hl, hinv⟩ := exists_adj_step m hlam σ hσ
    refine ⟨[o], by simpa using ho, ?_, ?_⟩
    · simp [System.run]; omega
    · simp only [System.total, List.map_cons, List.map_nil, List.sum_cons, List.sum_nil,
        uSys_cost, hl, System.run, List.foldl_cons, List.foldl_nil, uSys_act]
      rw [← hinv]; ring_nf; omega) π
  obtain ⟨L, hL, hz, hc⟩ := this
  exact ⟨L, hL, (Sec3.inv_eq_zero_iff_eq_identity _).mp hz, by simpa using hc⟩

theorem sortCosts_nonempty (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) (α : ℕ)
    (π : Equiv.Perm (Fin n)) :
    ((uSys n α).sortCosts (m.allowed lam) Sorted π).Nonempty := by
  obtain ⟨L, hL, hs, _⟩ := exists_sort_le m hlam α π
  exact ⟨_, L, hL, hs, rfl⟩

/-- A greedy run: each step is a greedy choice (maximising `ΔInv / f`) made
while the permutation is still unsorted, and the run ends sorted. -/
def IsGreedyRun (m : UModel) (lam α : ℕ) (π : Equiv.Perm (Fin n)) (L : List (UOp n)) : Prop :=
  ∀ pre o post, L = pre ++ o :: post →
    Sec3.Inv ((uSys n α).run π pre) ≠ 0 ∧
      (uSys n α).IsGreedy (m.allowed lam) Sec3.Inv ((uSys n α).run π pre) o

/-- **Algorithm 1 (greedy) cost bound.**  Any greedy run costs at most
`2^α · Inv(π)`. -/
theorem greedy_cost_le (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) (α : ℕ)
    (π : Equiv.Perm (Fin n)) (L : List (UOp n)) (hL : IsGreedyRun m lam α π L) :
    (uSys n α).total L ≤ 2 ^ α * Sec3.Inv π := by
  have := (uSys n α).cost_le_of_steps Sec3.Inv 1 (2 ^ α) L π (by
    intro pre o post hsplit
    obtain ⟨hne, hg⟩ := hL pre o post hsplit
    set σ := (uSys n α).run π pre
    obtain ⟨w, hw, hwl, hwinv⟩ := exists_adj_step m hlam σ hne
    have hwpos : 0 < (uSys n α).cost w := by simp [hwl]
    have hgood := (uSys n α).greedy_ge_witness (m.allowed lam) Sec3.Inv 1 (2 ^ α) σ o w hg hw
      hwpos (by
        simp only [System.delta, uSys_act, uSys_cost, hwl]
        rw [← hwinv]; push_cast; ring_nf; omega)
    simp only [System.delta, uSys_act] at hgood
    simp only [uSys_act]
    have : ((1 : ℕ) * (uSys n α).cost o + 2 ^ α * Sec3.Inv (σ * o.perm) : ℤ) ≤
        2 ^ α * Sec3.Inv σ := by push_cast at hgood ⊢; linarith
    exact_mod_cast this)
  omega

end Core
end Miranda2020
