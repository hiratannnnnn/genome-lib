import Mathlib.Data.List.MinMax

set_option linter.style.header false

/-!
# Generic population search: best-of-samples, elitism, genetic algorithms

Paper-independent facts about randomised search heuristics that keep a list
of candidate solutions scored by a fitness `g : ι → β`:

* `bestOf`   : return a candidate of maximum fitness (Random Packings);
* `elitism`  : replace the worst new individual by the best old one when the
  old one is fitter (Genetic Algorithm, step 4);
* `GARun`    : a run of generations `P₀, P₁, …` built with elitism.

The randomness of sampling, selection, crossover and mutation is abstracted
away: the statements hold for *every* outcome of the random choices.
-/

namespace GenomeLib
namespace Search

variable {ι β : Type*} [LinearOrder β] (g : ι → β)

/-! ## Best of a list of samples -/

/-- A candidate of maximum fitness (`none` for the empty list). -/
def bestOf (L : List ι) : Option ι := L.argmax g

theorem bestOf_spec {L : List ι} {b : ι} (h : bestOf g L = some b) :
    b ∈ L ∧ ∀ y ∈ L, g y ≤ g b :=
  ⟨List.argmax_mem h, fun _ hy => List.le_of_mem_argmax hy h⟩

theorem bestOf_isSome {L : List ι} (h : L ≠ []) : ∃ b, bestOf g L = some b := by
  cases hb : bestOf g L with
  | none => exact absurd (List.argmax_eq_none.mp hb) h
  | some b => exact ⟨b, rfl⟩

/-- The selected candidate inherits any property shared by all samples
(e.g. "is a valid cycle packing"). -/
theorem bestOf_prop {L : List ι} {b : ι} (V : ι → Prop) (hV : ∀ y ∈ L, V y)
    (h : bestOf g L = some b) : V b :=
  hV b (bestOf_spec g h).1

/-! ## Elitism -/

variable [DecidableEq ι]

/-- Replace the worst individual of `new` by the best of `old` if the latter is
strictly fitter. -/
def elitism (old new : List ι) : List ι :=
  match old.argmax g, new.argmin g with
  | some b, some w => if g w < g b then b :: new.erase w else new
  | _, _ => new

theorem mem_elitism {old new : List ι} {y : ι} (hy : y ∈ elitism g old new) :
    y ∈ old ∨ y ∈ new := by
  unfold elitism at hy
  split at hy
  · rename_i b w hb hw
    split_ifs at hy
    · rcases List.mem_cons.mp hy with rfl | h
      · exact Or.inl (List.argmax_mem hb)
      · exact Or.inr (List.mem_of_mem_erase h)
    · exact Or.inr hy
  · exact Or.inr hy

theorem length_elitism {old new : List ι} (hnew : new ≠ []) :
    (elitism g old new).length = new.length := by
  unfold elitism
  split
  · rename_i b w hb hw
    split_ifs
    · have hw' := List.argmin_mem hw
      rw [List.length_cons, List.length_erase_of_mem hw']
      have : 0 < new.length := List.length_pos_iff.mpr hnew
      omega
    · rfl
  · rfl

/-- **Elitism keeps the best.** Every old individual is matched or beaten by
some individual of the new population. -/
theorem elitism_keeps_best {old new : List ι} (hnew : new ≠ []) {a : ι} (ha : a ∈ old) :
    ∃ y ∈ elitism g old new, g a ≤ g y := by
  obtain ⟨b, hb⟩ : ∃ b, old.argmax g = some b := by
    cases h : old.argmax g with
    | none => exact absurd (List.argmax_eq_none.mp h) (List.ne_nil_of_mem ha)
    | some b => exact ⟨b, rfl⟩
  obtain ⟨w, hw⟩ : ∃ w, new.argmin g = some w := by
    cases h : new.argmin g with
    | none => exact absurd (List.argmin_eq_none.mp h) hnew
    | some w => exact ⟨w, rfl⟩
  have hab : g a ≤ g b := List.le_of_mem_argmax ha hb
  unfold elitism
  rw [hb, hw]
  dsimp only
  split_ifs with hlt
  · exact ⟨b, List.mem_cons_self, hab⟩
  · exact ⟨w, List.argmin_mem hw, le_trans hab (not_lt.mp hlt)⟩

/-! ## Genetic algorithm runs -/

/-- A run of a genetic algorithm with elitism: generation `i+1` is obtained from
generation `i` and the (arbitrary, randomly produced) offspring `offspring i`. -/
structure GARun where
  pop : ℕ → List ι
  offspring : ℕ → List ι
  step : ∀ i, pop (i + 1) = elitism g (pop i) (offspring i)
  offspring_ne : ∀ i, offspring i ≠ []

namespace GARun

variable {g}

/-- If the initial population and all offspring are valid, so is every
generation. -/
theorem valid (R : GARun g) (V : ι → Prop) (h0 : ∀ y ∈ R.pop 0, V y)
    (hoff : ∀ i, ∀ y ∈ R.offspring i, V y) : ∀ i, ∀ y ∈ R.pop i, V y := by
  intro i
  induction i with
  | zero => exact h0
  | succ i ih =>
      intro y hy
      rw [R.step] at hy
      rcases mem_elitism g hy with h | h
      · exact ih y h
      · exact hoff i y h

/-- Population size is preserved from generation 1 on. -/
theorem length_pop (R : GARun g) (i : ℕ) : (R.pop (i + 1)).length = (R.offspring i).length := by
  rw [R.step]; exact length_elitism g (R.offspring_ne i)

/-- **Monotonicity.** The best fitness never decreases from one generation to a
later one. -/
theorem monotone (R : GARun g) {i j : ℕ} (hij : i ≤ j) {a : ι} (ha : a ∈ R.pop i) :
    ∃ y ∈ R.pop j, g a ≤ g y := by
  induction j, hij using Nat.le_induction with
  | base => exact ⟨a, ha, le_rfl⟩
  | succ j _ ih =>
      obtain ⟨y, hy, hay⟩ := ih
      rw [R.step]
      obtain ⟨z, hz, hyz⟩ := elitism_keeps_best g (R.offspring_ne j) hy
      exact ⟨z, hz, le_trans hay hyz⟩

/-- All individuals of generations `0 … k` (the set `M` of Algorithm 2). -/
def generated (R : GARun g) (k : ℕ) : List ι :=
  (List.range (k + 1)).flatMap R.pop

theorem mem_generated {R : GARun g} {k : ℕ} {a : ι} :
    a ∈ R.generated k ↔ ∃ i ≤ k, a ∈ R.pop i := by
  simp only [generated, List.mem_flatMap, List.mem_range]
  constructor
  · rintro ⟨i, hi, ha⟩; exact ⟨i, by omega, ha⟩
  · rintro ⟨i, hi, ha⟩; exact ⟨i, by omega, ha⟩

/-- Everything generated so far is dominated by the last generation, so
returning the best of `M` is the same as returning the best of `P_k`. -/
theorem last_dominates (R : GARun g) {k : ℕ} {a : ι} (ha : a ∈ R.generated k) :
    ∃ y ∈ R.pop k, g a ≤ g y := by
  obtain ⟨i, hi, ha⟩ := mem_generated.mp ha
  exact R.monotone hi ha

/-- **Algorithm 2 output.** The returned individual is valid and at least as fit
as every individual ever generated, in particular every individual of the
initial (Random Packings) population. -/
theorem result_spec (R : GARun g) (V : ι → Prop) (h0 : ∀ y ∈ R.pop 0, V y)
    (hoff : ∀ i, ∀ y ∈ R.offspring i, V y) {k : ℕ} {b : ι}
    (hb : bestOf g (R.generated k) = some b) :
    V b ∧ (∀ i ≤ k, ∀ a ∈ R.pop i, g a ≤ g b) := by
  obtain ⟨hmem, hmax⟩ := bestOf_spec g hb
  obtain ⟨i, _, hi⟩ := mem_generated.mp hmem
  refine ⟨R.valid V h0 hoff i b hi, ?_⟩
  intro j hj a ha
  exact hmax a (mem_generated.mpr ⟨j, hj, ha⟩)

end GARun
end Search
end GenomeLib
