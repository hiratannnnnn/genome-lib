import Mathlib.Algebra.BigOperators.Group.List.Basic
import Mathlib.Algebra.Order.Group.Nat
import Mathlib.Data.Int.Basic
import Mathlib.Order.Bounds.Basic
import Mathlib.Data.Nat.Lattice
import Mathlib.Tactic.Linarith
import Mathlib.Tactic.Ring
import Mathlib.Tactic.Positivity

set_option linter.style.header false

/-!
# The potential-function method

Sections 3, 4, 5 and 8 of Miranda (2020) all follow the same pattern.

* A potential `P` (inversions, entropy, or the `φ` potential) vanishes exactly
  on the sorted permutation.
* **Lower bound.** No allowed operation decreases `P` too much per unit of
  cost: `a * P s ≤ a * P (s · β) + b * f β`.  Hence every sorting sequence has
  `a * P π ≤ b * f(S)`.
* **Upper bound.** From every unsorted state some allowed sequence decreases
  `P` with good efficiency: `c * f(S) ≤ d * (P s - P (s · S))`.  Hence a sorting
  sequence with `c * f(S) ≤ d * P π` exists.

Ratios are kept as pairs of natural numbers (`b / a`, `d / c`) so that all
statements stay in `ℕ`.  This file proves the abstract versions once; each
section then only has to supply the two one-step inequalities.
-/

namespace GenomeLib

universe u v

variable {S : Type u} {O : Type v}

/-- An abstract rearrangement system: states, operations acting on states, and
an operation cost. -/
structure System (S : Type u) (O : Type v) where
  act : S → O → S
  cost : O → ℕ

namespace System

variable (M : System S O)

/-- Apply a list of operations from left to right: `s · β₁ · β₂ ⋯`. -/
def run (s : S) (L : List O) : S :=
  L.foldl M.act s

/-- Total cost `f(S) = Σ f(βᵢ)`. -/
def total (L : List O) : ℕ :=
  (L.map M.cost).sum

@[simp] theorem run_nil (s : S) : M.run s [] = s := rfl

@[simp] theorem run_cons (s : S) (o : O) (L : List O) :
    M.run s (o :: L) = M.run (M.act s o) L := rfl

@[simp] theorem run_single (s : S) (o : O) : M.run s [o] = M.act s o := rfl

@[simp] theorem total_single (o : O) : M.total [o] = M.cost o := by simp [total]

theorem run_append (s : S) (L₁ L₂ : List O) :
    M.run s (L₁ ++ L₂) = M.run (M.run s L₁) L₂ := by
  simp [run, List.foldl_append]

@[simp] theorem total_nil : M.total [] = 0 := rfl

@[simp] theorem total_cons (o : O) (L : List O) :
    M.total (o :: L) = M.cost o + M.total L := by
  simp [total]

theorem total_append (L₁ L₂ : List O) :
    M.total (L₁ ++ L₂) = M.total L₁ + M.total L₂ := by
  simp [total, List.map_append, List.sum_append]

/-! ## Lower bound -/

/-- **Generic lower bound.**  If every allowed operation satisfies
`a * P s ≤ a * P (s · β) + b * f β`, then so does every allowed sequence. -/
theorem lower_bound_seq (allowed : O → Prop) (P : S → ℕ) (a b : ℕ)
    (hstep : ∀ s o, allowed o → a * P s ≤ a * P (M.act s o) + b * M.cost o) :
    ∀ (L : List O) (s : S), (∀ o ∈ L, allowed o) →
      a * P s ≤ a * P (M.run s L) + b * M.total L := by
  intro L
  induction L with
  | nil => intro s _; simp
  | cons o L ih =>
      intro s hL
      have h1 := hstep s o (hL o List.mem_cons_self)
      have h2 := ih (M.act s o) (fun o' ho' => hL o' (List.mem_cons_of_mem o ho'))
      simp only [run_cons, total_cons]
      nlinarith

/-- Lower bound for sorting sequences: if the sequence ends at a state of
potential zero, then `a * P s ≤ b * f(S)`. -/
theorem lower_bound (allowed : O → Prop) (P : S → ℕ) (a b : ℕ)
    (hstep : ∀ s o, allowed o → a * P s ≤ a * P (M.act s o) + b * M.cost o)
    (L : List O) (s : S) (hL : ∀ o ∈ L, allowed o) (hsorted : P (M.run s L) = 0) :
    a * P s ≤ b * M.total L := by
  have := M.lower_bound_seq allowed P a b hstep L s hL
  simpa [hsorted] using this

/-! ## Upper bound -/

/-- **Generic upper bound.**  If from every state of positive potential there is
an allowed sequence that strictly decreases `P` and satisfies
`c * f(S) ≤ d * (P s - P (s · S))`, then from every state there is an allowed
sequence reaching potential zero with `c * f(S) ≤ d * P s`. -/
theorem upper_bound (allowed : O → Prop) (P : S → ℕ) (c d : ℕ)
    (hstep : ∀ s, P s ≠ 0 → ∃ L : List O, (∀ o ∈ L, allowed o) ∧
      P (M.run s L) < P s ∧ c * M.total L + d * P (M.run s L) ≤ d * P s) :
    ∀ s, ∃ L : List O, (∀ o ∈ L, allowed o) ∧ P (M.run s L) = 0 ∧
      c * M.total L ≤ d * P s := by
  intro s
  induction hk : P s using Nat.strong_induction_on generalizing s with
  | _ k ih =>
      by_cases h0 : P s = 0
      · exact ⟨[], by simp, by simpa using h0, by simp⟩
      · obtain ⟨L₁, hL₁, hlt, hcost₁⟩ := hstep s h0
        obtain ⟨L₂, hL₂, hzero, hcost₂⟩ :=
          ih (P (M.run s L₁)) (hk ▸ hlt) (M.run s L₁) rfl
        refine ⟨L₁ ++ L₂, ?_, ?_, ?_⟩
        · intro o ho
          rcases List.mem_append.mp ho with h | h
          · exact hL₁ o h
          · exact hL₂ o h
        · rw [run_append]; exact hzero
        · rw [total_append, ← hk]; nlinarith

/-- **Step-wise accounting.**  Any sorting run in which every single step
satisfies `c * f β ≤ d * (P s - P (s · β))` costs at most `d * P s / c`.
This covers greedy algorithms: they only need each chosen step to be good. -/
theorem cost_le_of_steps (P : S → ℕ) (c d : ℕ) :
    ∀ (L : List O) (s : S),
      (∀ (pre : List O) (o : O) (post : List O), L = pre ++ o :: post →
        c * M.cost o + d * P (M.act (M.run s pre) o) ≤ d * P (M.run s pre)) →
      c * M.total L + d * P (M.run s L) ≤ d * P s := by
  intro L
  induction L with
  | nil => intro s _; simp
  | cons o L ih =>
      intro s hgood
      have h1 := hgood [] o L rfl
      have h2 := ih (M.act s o) (by
        intro pre o' post hL
        have := hgood (o :: pre) o' post (by simp [hL])
        simpa using this)
      simp only [run_cons, total_cons, run_nil] at h1 ⊢
      nlinarith

/-! ## Greedy choice -/

/-- The potential decrease `ΔP(s, β) = P s - P (s · β)`, as an integer. -/
def delta (P : S → ℕ) (s : S) (o : O) : ℤ :=
  (P s : ℤ) - P (M.act s o)

/-- `β` is a greedy choice at `s` among the allowed operations: it maximises
`ΔP(s, β) / f(β)`. Written multiplicatively to avoid division. -/
def IsGreedy (allowed : O → Prop) (P : S → ℕ) (s : S) (o : O) : Prop :=
  allowed o ∧ ∀ o', allowed o' →
    M.delta P s o' * M.cost o ≤ M.delta P s o * M.cost o'

/-- A greedy choice is at least as efficient as any witness:
if some allowed `w` with `f w > 0` has `c * f w ≤ d * ΔP(s,w)`, then every
greedy choice `β` also has `c * f β ≤ d * ΔP(s,β)`. -/
theorem greedy_ge_witness (allowed : O → Prop) (P : S → ℕ) (c d : ℕ) (s : S)
    (o w : O) (hgreedy : M.IsGreedy allowed P s o) (hw : allowed w)
    (hwpos : 0 < M.cost w)
    (hwgood : (c : ℤ) * M.cost w ≤ d * M.delta P s w) :
    (c : ℤ) * M.cost o ≤ d * M.delta P s o := by
  have hcmp := hgreedy.2 w hw
  have hpos : (0 : ℤ) < M.cost w := by exact_mod_cast hwpos
  have hd : (0 : ℤ) ≤ d := by positivity
  have key : ((c : ℤ) * M.cost o) * M.cost w ≤ (d * M.delta P s o) * M.cost w := by
    calc ((c : ℤ) * M.cost o) * M.cost w = ((c : ℤ) * M.cost w) * M.cost o := by ring
      _ ≤ (d * M.delta P s w) * M.cost o := by
          exact mul_le_mul_of_nonneg_right hwgood (by positivity)
      _ = d * (M.delta P s w * M.cost o) := by ring
      _ ≤ d * (M.delta P s o * M.cost w) := mul_le_mul_of_nonneg_left hcmp hd
      _ = (d * M.delta P s o) * M.cost w := by ring
  exact le_of_mul_le_mul_right key hpos

/-! ## Distance -/

/-- The set of costs of allowed sequences taking `s` into `goal`. -/
def sortCosts (allowed : O → Prop) (goal : S → Prop) (s : S) : Set ℕ :=
  {k | ∃ L : List O, (∀ o ∈ L, allowed o) ∧ goal (M.run s L) ∧ M.total L = k}

/-- The rearrangement distance `c^M(π)`: the minimum cost of an allowed sorting
sequence (`0` by convention if none exists). -/
noncomputable def distance (allowed : O → Prop) (goal : S → Prop) (s : S) : ℕ :=
  sInf (M.sortCosts allowed goal s)

/-- The distance is attained whenever some sorting sequence exists. -/
theorem distance_mem (allowed : O → Prop) (goal : S → Prop) (s : S)
    (h : (M.sortCosts allowed goal s).Nonempty) :
    M.distance allowed goal s ∈ M.sortCosts allowed goal s :=
  Nat.sInf_mem h

/-- The distance is at most the cost of any sorting sequence. -/
theorem distance_le (allowed : O → Prop) (goal : S → Prop) (s : S) (L : List O)
    (hL : ∀ o ∈ L, allowed o) (hgoal : goal (M.run s L)) :
    M.distance allowed goal s ≤ M.total L :=
  Nat.sInf_le ⟨L, hL, hgoal, rfl⟩

/-- Lower bounds transfer to the distance. -/
theorem le_distance (allowed : O → Prop) (goal : S → Prop) (P : S → ℕ) (a b : ℕ)
    (hgoal : ∀ s, goal s → P s = 0)
    (hstep : ∀ s o, allowed o → a * P s ≤ a * P (M.act s o) + b * M.cost o)
    (s : S) (hne : (M.sortCosts allowed goal s).Nonempty) :
    a * P s ≤ b * M.distance allowed goal s := by
  obtain ⟨L, hL, hg, hc⟩ := M.distance_mem allowed goal s hne
  rw [← hc]
  exact M.lower_bound allowed P a b hstep L s hL (hgoal _ hg)

/-- A smaller model has a larger distance (Lemma 13 pattern): if every
`allowed₁` operation is `allowed₂`, then `c^{M₂}(s) ≤ c^{M₁}(s)`. -/
theorem distance_anti (allowed₁ allowed₂ : O → Prop) (goal : S → Prop) (s : S)
    (hsub : ∀ o, allowed₁ o → allowed₂ o)
    (hne : (M.sortCosts allowed₁ goal s).Nonempty) :
    M.distance allowed₂ goal s ≤ M.distance allowed₁ goal s := by
  obtain ⟨L, hL, hg, hc⟩ := M.distance_mem allowed₁ goal s hne
  rw [← hc]
  exact M.distance_le allowed₂ goal s L (fun o ho => hsub o (hL o ho)) hg

end System
end GenomeLib
