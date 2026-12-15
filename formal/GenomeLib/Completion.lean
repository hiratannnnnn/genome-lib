import Mathlib.Logic.Relation
import Mathlib.Order.Basic
import Mathlib.Order.WellFounded
import Mathlib.Order.RelClasses

set_option linter.style.header false

/-!
# Completing partial solutions step by step

Many constructive heuristics grow a *partial* solution until it becomes a
*complete* one: BFS_PACK adds alternating cycles to a partial cycle packing,
crossover copies pieces of two parents and then completes, mutation removes
pieces and then completes.  This file abstracts that pattern.

A `PartialSystem` provides
* predicates `Partial` and `Complete`,
* an extension preorder `le` (`a ≤ b`: `b` keeps all decisions of `a`),
* a measure `uncovered` (e.g. number of uncovered vertices),
* the key property `step`: every partial but incomplete solution has a partial
  extension with strictly fewer uncovered elements.

From this alone: every maximal run of (arbitrary, e.g. random) steps
terminates, ends in a complete solution, and extends the starting point.
-/

namespace GenomeLib

/-- An abstract partial-solution system. -/
structure PartialSystem (α : Type*) where
  Partial : α → Prop
  Complete : α → Prop
  le : α → α → Prop
  le_refl : ∀ a, le a a
  le_trans : ∀ a b c, le a b → le b c → le a c
  uncovered : α → ℕ
  complete_partial : ∀ a, Complete a → Partial a
  step : ∀ a, Partial a → ¬ Complete a →
    ∃ b, Partial b ∧ le a b ∧ uncovered b < uncovered a

namespace PartialSystem

variable {α : Type*} (Sys : PartialSystem α)

/-- One step of a completion procedure such as BFS_PACK. -/
def Step (a b : α) : Prop :=
  Sys.Partial a ∧ ¬ Sys.Complete a ∧ Sys.Partial b ∧ Sys.le a b ∧ Sys.uncovered b < Sys.uncovered a

/-- A run of the procedure from `a` to `b`. -/
abbrev Run : α → α → Prop := Relation.ReflTransGen Sys.Step

/-- **Termination.** There is no infinite sequence of steps, whatever choices
are made. -/
theorem wellFounded : WellFounded (flip Sys.Step) := by
  refine Subrelation.wf (r := InvImage (· < ·) Sys.uncovered) ?_ (InvImage.wf _ wellFounded_lt)
  intro a b h
  exact h.2.2.2.2

theorem run_le {a b : α} (h : Sys.Run a b) : Sys.le a b := by
  induction h with
  | refl => exact Sys.le_refl a
  | tail _ hs ih => exact Sys.le_trans _ _ _ ih hs.2.2.2.1

theorem run_partial {a b : α} (ha : Sys.Partial a) (h : Sys.Run a b) : Sys.Partial b := by
  induction h with
  | refl => exact ha
  | tail _ hs _ => exact hs.2.2.1

/-- **Never stuck.** A partial solution with no possible step is complete. -/
theorem complete_of_stuck {a : α} (ha : Sys.Partial a) (hstuck : ∀ b, ¬ Sys.Step a b) :
    Sys.Complete a := by
  by_contra hc
  obtain ⟨b, hb, hle, hlt⟩ := Sys.step a ha hc
  exact hstuck b ⟨ha, hc, hb, hle, hlt⟩

/-- **Correctness of any completion run (BFS_PACK).** Every maximal run from a
partial solution ends in a complete solution extending it. -/
theorem run_spec {a b : α} (ha : Sys.Partial a) (h : Sys.Run a b) (hmax : ∀ c, ¬ Sys.Step b c) :
    Sys.Complete b ∧ Sys.le a b :=
  ⟨Sys.complete_of_stuck (Sys.run_partial ha h) hmax, Sys.run_le h⟩

/-- Some complete extension is always reached. -/
theorem exists_completion {a : α} (ha : Sys.Partial a) :
    ∃ b, Sys.Run a b ∧ Sys.Complete b := by
  induction ha' : Sys.uncovered a using Nat.strong_induction_on generalizing a with
  | _ k ih =>
      by_cases hc : Sys.Complete a
      · exact ⟨a, Relation.ReflTransGen.refl, hc⟩
      · obtain ⟨b, hb, hle, hlt⟩ := Sys.step a ha hc
        obtain ⟨c, hrun, hcc⟩ := ih _ (ha' ▸ hlt) hb rfl
        exact ⟨c, Relation.ReflTransGen.head ⟨ha, hc, hb, hle, hlt⟩ hrun, hcc⟩

/-! ## Greedy insertion of pieces (crossover) -/

/-- Try to add each piece in order, keeping it only if the result stays partial.
This is the first phase of the crossover of Siqueira et al. (2024): cycles of
the two parents are offered in a random interleaving. -/
def greedyAdd {π : Type*} (add : α → π → α) [DecidablePred Sys.Partial] (a : α) (pieces : List π) :
    α :=
  pieces.foldl (fun a p => if Sys.Partial (add a p) then add a p else a) a

theorem greedyAdd_partial {π : Type*} (add : α → π → α) [DecidablePred Sys.Partial] :
    ∀ (pieces : List π) (a : α), Sys.Partial a → Sys.Partial (Sys.greedyAdd add a pieces) := by
  intro pieces
  induction pieces with
  | nil => intro a ha; exact ha
  | cons p ps ih =>
      intro a ha
      simp only [greedyAdd, List.foldl_cons]
      split_ifs with h
      · exact ih _ h
      · exact ih _ ha

/-- **Crossover output.** Greedy insertion followed by any maximal completion
run yields a complete solution. -/
theorem crossover_spec {π : Type*} (add : α → π → α) [DecidablePred Sys.Partial]
    {start : α} (hstart : Sys.Partial start) (pieces : List π) {child : α}
    (hrun : Sys.Run (Sys.greedyAdd add start pieces) child) (hmax : ∀ c, ¬ Sys.Step child c) :
    Sys.Complete child :=
  (Sys.run_spec (Sys.greedyAdd_partial add pieces start hstart) hrun hmax).1

/-- **Mutation output.** If removing pieces from a complete solution leaves a
partial one, then completing it yields a complete solution. -/
theorem mutation_spec {remove : α → α} (hremove : ∀ a, Sys.Complete a → Sys.Partial (remove a))
    {a child : α} (ha : Sys.Complete a) (hrun : Sys.Run (remove a) child)
    (hmax : ∀ c, ¬ Sys.Step child c) : Sys.Complete child :=
  (Sys.run_spec (hremove a ha) hrun hmax).1

end PartialSystem
end GenomeLib
