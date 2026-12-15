import Miranda2020.Sec4.Entropy
import Mathlib.Algebra.Group.End
import Mathlib.Algebra.BigOperators.Group.Finset.Basic

set_option linter.style.header false

/-!
# Triangle inequalities for inversions and entropy

The action of a rearrangement `β` on a permutation `π` (both as maps from
positions to values) is composition `π · β = π * β`, i.e. `(π · β) p = π (β p)`.

The two key facts used throughout the paper's upper bounds on `ΔInv` and
`Δent` (Lemmas 3, 6, 10, 11, 18, 21) are

* `Inv π ≤ Inv (π · β) + Inv β`   (Kendall-tau triangle inequality),
* `ent π ≤ ent (π · β) + ent β`   (Spearman-footrule triangle inequality).

So a single operation can remove at most `Inv β` inversions and at most
`ent β` entropy, and it remains to count these for each kind of operation.
-/

namespace Miranda2020
namespace Core

open Finset

variable {n : Nat}

/-- Ordered pairs of positions on which `σ` and `τ` induce opposite orders. -/
def disagree (σ τ : Equiv.Perm (Fin n)) : Finset (Fin n × Fin n) :=
  univ.filter fun p => σ p.1 < σ p.2 ∧ τ p.2 < τ p.1

theorem mem_disagree {σ τ : Equiv.Perm (Fin n)} {p : Fin n × Fin n} :
    p ∈ disagree σ τ ↔ σ p.1 < σ p.2 ∧ τ p.2 < τ p.1 := by
  simp [disagree]

/-- `Inv π` counts the pairs on which `π` disagrees with the identity. -/
theorem inversionPairs_eq_disagree (π : Equiv.Perm (Fin n)) :
    Sec3.inversionPairs π = disagree 1 π := by
  ext p
  simp [Sec3.inversionPairs, Sec3.IsInversion, disagree]

theorem inv_eq_card_disagree (π : Equiv.Perm (Fin n)) :
    Sec3.Inv π = (disagree 1 π).card := by
  rw [Sec3.Inv, inversionPairs_eq_disagree]

/-- Triangle inequality for the disagreement count. -/
theorem card_disagree_triangle (σ τ ρ : Equiv.Perm (Fin n)) :
    (disagree σ ρ).card ≤ (disagree σ τ).card + (disagree τ ρ).card := by
  refine le_trans (card_le_card ?_) (card_union_le _ _)
  intro p hp
  rw [mem_disagree] at hp
  rw [mem_union, mem_disagree, mem_disagree]
  have hne : p.1 ≠ p.2 := by
    intro h; rw [h] at hp; exact lt_irrefl _ hp.1
  have hτ : τ p.1 ≠ τ p.2 := fun h => hne (τ.injective h)
  rcases lt_or_gt_of_ne hτ with h | h
  · exact Or.inr ⟨h, hp.2⟩
  · exact Or.inl ⟨hp.1, h⟩

/-- The disagreement count is invariant under relabelling positions. -/
theorem card_disagree_mul_right (σ τ β : Equiv.Perm (Fin n)) :
    (disagree (σ * β) (τ * β)).card = (disagree σ τ).card := by
  refine card_bij (fun p _ => (β p.1, β p.2)) ?_ ?_ ?_
  · intro p hp
    simpa [mem_disagree] using hp
  · intro p _ q _ h
    simp only [Prod.mk.injEq] at h
    exact Prod.ext (β.injective h.1) (β.injective h.2)
  · intro q hq
    refine ⟨(β.symm q.1, β.symm q.2), ?_, ?_⟩
    · simpa [mem_disagree] using hq
    · simp

/-- The disagreement count is symmetric. -/
theorem card_disagree_comm (σ τ : Equiv.Perm (Fin n)) :
    (disagree σ τ).card = (disagree τ σ).card := by
  refine card_bij (fun p _ => (p.2, p.1)) ?_ ?_ ?_
  · intro p hp
    rw [mem_disagree] at hp ⊢
    exact ⟨hp.2, hp.1⟩
  · intro p _ q _ h
    simp only [Prod.mk.injEq] at h
    exact Prod.ext h.2 h.1
  · intro q hq
    refine ⟨(q.2, q.1), ?_, rfl⟩
    rw [mem_disagree] at hq ⊢
    exact ⟨hq.2, hq.1⟩

/-- `Inv (π · β)` is the disagreement between `β⁻¹` and `π`. -/
theorem inv_mul_eq (π β : Equiv.Perm (Fin n)) :
    Sec3.Inv (π * β) = (disagree β⁻¹ π).card := by
  rw [inv_eq_card_disagree, ← card_disagree_mul_right β⁻¹ π β]
  simp

/-- `Inv β⁻¹ = Inv β`. -/
theorem inv_inv_eq (β : Equiv.Perm (Fin n)) :
    Sec3.Inv β⁻¹ = Sec3.Inv β := by
  rw [inv_eq_card_disagree, inv_eq_card_disagree, ← card_disagree_mul_right 1 β⁻¹ β]
  simp [card_disagree_comm]

/-- **Kendall triangle inequality**: one operation `β` removes at most
`Inv β` inversions. -/
theorem inv_le_inv_mul_add (π β : Equiv.Perm (Fin n)) :
    Sec3.Inv π ≤ Sec3.Inv (π * β) + Sec3.Inv β := by
  have h := card_disagree_triangle (1 : Equiv.Perm (Fin n)) β⁻¹ π
  rw [← inv_eq_card_disagree, ← inv_eq_card_disagree, inv_inv_eq, ← inv_mul_eq] at h
  omega

/-- If all inversion pairs of `β` lie in a finite set `T`, then `Inv β ≤ |T|`. -/
theorem inv_le_card_of_subset (β : Equiv.Perm (Fin n)) (T : Finset (Fin n × Fin n))
    (h : ∀ x y : Fin n, x < y → β y < β x → (x, y) ∈ T) :
    Sec3.Inv β ≤ T.card := by
  rw [inv_eq_card_disagree]
  apply card_le_card
  intro p hp
  rw [mem_disagree] at hp
  exact h p.1 p.2 (by simpa using hp.1) hp.2

/-- **Footrule triangle inequality**: one operation `β` removes at most
`ent β` entropy. -/
theorem ent_le_ent_mul_add (π β : Equiv.Perm (Fin n)) :
    Sec4.Ent π ≤ Sec4.Ent (π * β) + Sec4.Ent β := by
  unfold Sec4.Ent Sec4.elemEnt
  have hre : ∑ i : Fin n, Nat.dist (π i).val i.val =
      ∑ i : Fin n, Nat.dist (π (β i)).val (β i).val :=
    (Equiv.sum_comp β (fun i => Nat.dist (π i).val i.val)).symm
  rw [hre, ← sum_add_distrib]
  apply sum_le_sum
  intro i _
  have := Nat.dist.triangle_inequality (π (β i)).val i.val (β i).val
  simpa [Equiv.Perm.mul_apply, Nat.dist_comm i.val] using this

/-- If `β` moves each position `p` by at most `w p`, then `ent β ≤ Σ w`. -/
theorem ent_le_sum_of_le (β : Equiv.Perm (Fin n)) (w : Fin n → ℕ)
    (h : ∀ p, Nat.dist (β p).val p.val ≤ w p) :
    Sec4.Ent β ≤ ∑ p, w p := by
  unfold Sec4.Ent Sec4.elemEnt
  exact sum_le_sum fun p _ => h p

end Core
end Miranda2020
