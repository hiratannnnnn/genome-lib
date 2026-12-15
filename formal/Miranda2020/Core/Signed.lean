import Miranda2020.Core.Unsigned
import Miranda2020.Sec5.Signed

set_option linter.style.header false

/-!
# Signed rearrangement models

A signed operation acts on the absolute values by a position permutation and
additionally flips the signs on some positions:

`(π · β).abs p = π.abs (β p)`,  `(π · β).pos p = π.pos (β p) xor flip p`.

* signed reversal `ρ̄(i, j)` (`i ≤ j`): reverse `[i, j]` and flip all its signs;
* transposition `τ(i, j, k)`: exchange blocks, no sign change.

The quantity `E(π) = |E⁻_even(π)| + |E⁺_odd(π)|` is handled through the single
predicate `Bad π p :↔ (π_p < 0 ↔ ent(π_p) even)`.
-/

namespace Miranda2020
namespace Core

open GenomeLib

open Finset Sec5

variable {n : Nat}

/-- A signed rearrangement. -/
structure SOp (n : ℕ) where
  perm : Equiv.Perm (Fin n)
  flip : Fin n → Bool
  len : ℕ

/-- Action of a signed operation. -/
def sAct (π : SignedPerm n) (o : SOp n) : SignedPerm n where
  abs := π.abs * o.perm
  pos p := xor (π.pos (o.perm p)) (o.flip p)

/-- The signed rearrangement system with cost `|β|^α`. -/
def sSys (n α : ℕ) : System (SignedPerm n) (SOp n) where
  act := sAct
  cost o := o.len ^ α

@[simp] theorem sSys_act (α : ℕ) (π : SignedPerm n) (o : SOp n) :
    (sSys n α).act π o = sAct π o := rfl

@[simp] theorem sSys_cost (α : ℕ) (o : SOp n) : (sSys n α).cost o = o.len ^ α := rfl

@[simp] theorem sAct_abs (π : SignedPerm n) (o : SOp n) : (sAct π o).abs = π.abs * o.perm := rfl

/-- The signed reversal `ρ̄(i, j)`. -/
def srev (i j : Fin n) : SOp n where
  perm := reversal i j
  flip p := decide (i ≤ p ∧ p ≤ j)
  len := j.val - i.val + 1

/-- The (unsigned) transposition acting on a signed permutation. -/
noncomputable def str (i j k : ℕ) (hij : i < j) (hjk : j < k) (hk : k ≤ n) : SOp n where
  perm := transposition i j k hij hjk hk
  flip _ := false
  len := k - i

def IsSRev (lam : ℕ) (o : SOp n) : Prop :=
  ∃ i j : Fin n, i ≤ j ∧ o = srev i j ∧ o.len ≤ lam

def IsSTr (lam : ℕ) (o : SOp n) : Prop :=
  ∃ (i j k : ℕ) (hij : i < j) (hjk : j < k) (hk : k ≤ n), o = str i j k hij hjk hk ∧ o.len ≤ lam

/-- The signed models SbR̄ and SbR̄T. -/
inductive SModel where
  | rbar
  | rbart
  deriving DecidableEq, Repr

def SModel.allowed : SModel → ℕ → SOp n → Prop
  | .rbar, lam, o => IsSRev lam o
  | .rbart, lam, o => IsSRev lam o ∨ IsSTr lam o

def SSorted (π : SignedPerm n) : Prop := π = SignedPerm.identity n

/-- The signed `λ`-rearrangement distance with cost `|β|^α`. -/
noncomputable def sDist (m : SModel) (lam α : ℕ) (π : SignedPerm n) : ℕ :=
  (sSys n α).distance (m.allowed lam) SSorted π

/-! ## The `E` potential -/

/-- `π_p ∈ E⁻_even ∪ E⁺_odd`. -/
def Bad (π : SignedPerm n) (p : Fin n) : Prop :=
  (π.pos p = false ∧ Even (π.elemEnt p)) ∨ (π.pos p = true ∧ ¬ Even (π.elemEnt p))

instance (π : SignedPerm n) (p : Fin n) : Decidable (Bad π p) := by
  unfold Bad; infer_instance

def badSet (π : SignedPerm n) : Finset (Fin n) := univ.filter (Bad π)

/-- `E(π) = |E⁻_even(π)| + |E⁺_odd(π)|`. -/
def E (π : SignedPerm n) : ℕ := (badSet π).card

theorem E_eq (π : SignedPerm n) : E π = π.EMinusEven.card + π.EPlusOdd.card := by
  classical
  have hdisj : Disjoint π.EMinusEven π.EPlusOdd := by
    rw [disjoint_left]
    intro p h1 h2
    simp only [SignedPerm.EMinusEven, SignedPerm.EPlusOdd, mem_filter, mem_univ,
      true_and] at h1 h2
    exact absurd (h1.1.symm.trans h2.1) (by decide)
  rw [← card_union_of_disjoint hdisj, E]
  congr 1
  ext p
  simp [badSet, Bad, SignedPerm.EMinusEven, SignedPerm.EPlusOdd, Nat.not_even_iff_odd]

/-- The `φ` potential `2·Inv + E`, equal to Section 5's `PhiPotential`. -/
def Phi (π : SignedPerm n) : ℕ := 2 * Sec3.Inv π.abs + E π

theorem Phi_eq (π : SignedPerm n) : Phi π = π.PhiPotential := by
  rw [Phi, SignedPerm.PhiPotential, E_eq, SignedPerm.Inv]; ring

theorem sSorted_iff (π : SignedPerm n) : SSorted π ↔ Sec3.Inv π.abs = 0 ∧ E π = 0 := by
  rw [SSorted, ← SignedPerm.phiPotential_eq_zero_iff_eq_identity, ← Phi_eq, Phi]
  omega

/-- The positions touched by an operation. -/
def touched (o : SOp n) : Finset (Fin n) := univ.filter fun p => o.perm p ≠ p ∨ o.flip p = true

theorem bad_iff_of_not_touched (π : SignedPerm n) (o : SOp n) (p : Fin n) (hp : p ∉ touched o) :
    Bad (sAct π o) p ↔ Bad π p := by
  simp only [touched, mem_filter, mem_univ, true_and, not_or, ne_eq, not_not,
    Bool.not_eq_true] at hp
  simp only [Bad, SignedPerm.elemEnt, Sec4.elemEnt, sAct, Equiv.Perm.mul_apply, hp.1, hp.2,
    Bool.xor_false]

/-- An operation changes `E` by at most the number of touched positions. -/
theorem E_le (π : SignedPerm n) (o : SOp n) : E π ≤ E (sAct π o) + (touched o).card := by
  refine le_trans (card_le_card ?_) (card_union_le _ _)
  intro p hp
  rw [mem_union]
  by_cases ht : p ∈ touched o
  · exact Or.inr ht
  · left
    simp only [badSet, mem_filter, mem_univ, true_and] at hp ⊢
    exact (bad_iff_of_not_touched π o p ht).mpr hp

theorem touched_srev_le (i j : Fin n) : (touched (srev i j)).card ≤ j.val - i.val + 1 := by
  refine le_trans (card_le_card (t := window n i.val (j.val + 1)) ?_) ?_
  · intro p hp
    simp only [touched, srev, mem_filter, mem_univ, true_and, decide_eq_true_eq] at hp
    rw [mem_window]
    rcases hp with h | h
    · by_contra hc
      apply h
      apply Fin.ext
      rw [reversal_val]
      split_ifs <;> omega
    · rw [Fin.le_def, Fin.le_def] at h; omega
  · have := card_window_le (n := n) i.val (j.val + 1); omega

theorem touched_str_le (i j k : ℕ) (hij : i < j) (hjk : j < k) (hk : k ≤ n) :
    (touched (str i j k hij hjk hk)).card ≤ k - i := by
  refine le_trans (card_le_card (t := window n i k) ?_) (card_window_le i k)
  intro p hp
  simp only [touched, str, mem_filter, mem_univ, true_and] at hp
  rw [mem_window]
  rcases hp with h | h
  · by_contra hc
    apply h
    apply Fin.ext
    rw [transposition_val]
    split_ifs <;> omega
  · simp at h

/-- Every allowed signed operation has `1 ≤ L ≤ λ`, `2·Inv β ≤ L(L−1)`, and
touches at most `L` positions. -/
theorem s_allowed_bounds {m : SModel} {lam : ℕ} {o : SOp n} (h : m.allowed lam o) :
    1 ≤ o.len ∧ o.len ≤ lam ∧ 2 * Sec3.Inv o.perm ≤ o.len * (o.len - 1) ∧
      (touched o).card ≤ o.len := by
  have hrev : IsSRev lam o → 1 ≤ o.len ∧ o.len ≤ lam ∧
      2 * Sec3.Inv o.perm ≤ o.len * (o.len - 1) ∧ (touched o).card ≤ o.len := by
    rintro ⟨i, j, hij, rfl, hlam⟩
    exact ⟨by simp [srev], hlam, by simpa [srev] using two_mul_inv_reversal_le i j hij,
      touched_srev_le i j⟩
  have htr : IsSTr lam o → 1 ≤ o.len ∧ o.len ≤ lam ∧
      2 * Sec3.Inv o.perm ≤ o.len * (o.len - 1) ∧ (touched o).card ≤ o.len := by
    rintro ⟨i, j, k, hij, hjk, hk, rfl, hlam⟩
    have hI := inv_transposition_le i j k hij hjk hk
    have hE := ent_transposition_le i j k hij hjk hk
    have e : k - i = (k - j) + (j - i) := by omega
    have := tr_arith (k - j) (j - i) _ _ (by omega) (by omega) hI hE
    refine ⟨by simp [str]; omega, hlam, ?_, touched_str_le i j k hij hjk hk⟩
    simp only [str]; rw [e]; exact this.1
  cases m with
  | rbar => exact hrev h
  | rbart => exact h.elim hrev htr

/-! ## Lemma 2 (Galvão et al. 2015) -/

theorem even_dist_adj (v a b : ℕ) (h : a + 1 = b ∨ b + 1 = a) :
    Even (Nat.dist v a) ↔ ¬ Even (Nat.dist v b) := by
  have : Nat.dist v a + 1 = Nat.dist v b ∨ Nat.dist v b + 1 = Nat.dist v a := by
    unfold Nat.dist; omega
  rcases this with h' | h'
  · rw [← h', Nat.even_add_one, not_not]
  · rw [← h', Nat.even_add_one]

theorem bad_flip_iff (b : Bool) (e e' : Prop) (he : e ↔ ¬ e') :
    ((xor b true = false ∧ e) ∨ (xor b true = true ∧ ¬ e)) ↔
      ((b = false ∧ e') ∨ (b = true ∧ ¬ e')) := by
  cases b <;> simp [he]

/-- **Lemma 2.** A length-2 signed reversal does not change
`|E⁻_even| + |E⁺_odd|`. -/
theorem lemma2 (π : SignedPerm n) (i j : Fin n) (hadj : i.val + 1 = j.val) :
    E (sAct π (srev i j)) = E π := by
  have hinvol : ∀ p, reversal i j (reversal i j p) = p := fun p => revFun_involutive i j p
  have key : ∀ p, Bad (sAct π (srev i j)) p ↔ Bad π (reversal i j p) := by
    intro p
    by_cases hp : i ≤ p ∧ p ≤ j
    · have hfl : (srev i j).flip p = true := by
        simp only [srev, decide_eq_true_eq]; exact hp
      simp only [Bad, sAct, hfl, SignedPerm.elemEnt, Sec4.elemEnt, Equiv.Perm.mul_apply]
      apply bad_flip_iff
      apply even_dist_adj
      rw [Fin.le_def, Fin.le_def] at hp
      show p.val + 1 = (reversal i j p).val ∨ (reversal i j p).val + 1 = p.val
      rw [reversal_val]
      split_ifs; omega
    · have hfl : (srev i j).flip p = false := by
        simp only [srev, decide_eq_false_iff_not]; exact hp
      have hfix : (srev i j).perm p = p := by
        apply Fin.ext; show (reversal i j p).val = p.val; rw [reversal_val]
        rw [Fin.le_def, Fin.le_def] at hp
        split_ifs; omega
      have hfix' : reversal i j p = p := hfix
      simp only [Bad, sAct, hfl, hfix, hfix', SignedPerm.elemEnt, Sec4.elemEnt,
        Equiv.Perm.mul_apply, Bool.xor_false]
  refine card_nbij' (reversal i j) (reversal i j) ?_ ?_ ?_ ?_
  · intro p hp
    simp only [badSet, coe_filter, Set.mem_setOf_eq, mem_univ, true_and] at hp ⊢
    exact (key p).mp hp
  · intro p hp
    simp only [badSet, coe_filter, Set.mem_setOf_eq, mem_univ, true_and] at hp ⊢
    exact (key _).mpr (by rw [hinvol]; exact hp)
  · intro p _; exact hinvol p
  · intro p _; exact hinvol p

/-! ## Lemma 12: an efficient super-short step always exists -/

/-- Case `Inv > 0`: a length-2 signed reversal removes one inversion and keeps `E`. -/
theorem exists_srev_adj (π : SignedPerm n) (h : Sec3.Inv π.abs ≠ 0) :
    ∃ i j : Fin n, i.val + 1 = j.val ∧
      Sec3.Inv (sAct π (srev i j)).abs + 1 = Sec3.Inv π.abs ∧ E (sAct π (srev i j)) = E π := by
  obtain ⟨i, j, hadj, hinv⟩ :=
    Sec3.exists_adjacent_inversion_of_inv_pos π.abs (Nat.pos_of_ne_zero h)
  exact ⟨i, j, hadj, inv_reversal_adjacent π.abs i j hadj hinv.2, lemma2 π i j hadj⟩

/-- Case `Inv = 0`, `π ≠ ι`: a length-1 reversal fixes one sign and lowers `E` by 1. -/
theorem exists_srev_one (π : SignedPerm n) (h0 : Sec3.Inv π.abs = 0) (hE : E π ≠ 0) :
    ∃ p : Fin n, Sec3.Inv (sAct π (srev p p)).abs = 0 ∧ E (sAct π (srev p p)) + 1 = E π := by
  have habs : π.abs = Sec3.ι n := (Sec3.inv_eq_zero_iff_eq_identity _).mp h0
  have hent : ∀ q, π.elemEnt q = 0 := by
    intro q; rw [SignedPerm.elemEnt, habs]; exact Sec4.elemEnt_identity_eq_zero q
  obtain ⟨p, hp⟩ := card_pos.mp (Nat.pos_of_ne_zero hE)
  have hpbad : Bad π p := by simpa [badSet] using hp
  have hneg : π.pos p = false := by
    rcases hpbad with h | h
    · exact h.1
    · exact absurd (by rw [hent p]; exact ⟨0, rfl⟩) h.2
  have hperm : (srev p p).perm = 1 := reversal_self p
  refine ⟨p, ?_, ?_⟩
  · rw [sAct_abs, hperm, mul_one]; exact h0
  · have hset : badSet π = insert p (badSet (sAct π (srev p p))) := by
      ext q
      simp only [badSet, mem_insert, mem_filter, mem_univ, true_and]
      by_cases hq : q = p
      · subst hq; simp [hpbad]
      · simp only [hq, false_or]
        have hfl : (srev p p).flip q = false := by
          simp only [srev, decide_eq_false_iff_not]
          intro hc; exact hq (le_antisymm hc.2 hc.1)
        simp only [Bad, sAct, hperm, hfl, SignedPerm.elemEnt, Sec4.elemEnt,
          Equiv.Perm.one_apply, Bool.xor_false, mul_one]
    have hnot : p ∉ badSet (sAct π (srev p p)) := by
      simp only [badSet, mem_filter, mem_univ, true_and, Bad, sAct, hperm,
        SignedPerm.elemEnt, Sec4.elemEnt, Equiv.Perm.one_apply, mul_one]
      have hfl : (srev p p).flip p = true := by simp [srev]
      have h0' : Nat.dist (π.abs p).val p.val = 0 := hent p
      simp [hfl, hneg, h0']
    rw [E, E, hset, card_insert_of_notMem hnot]

theorem srev_allowed (m : SModel) {lam : ℕ} (i j : Fin n) (hij : i ≤ j)
    (hlen : j.val - i.val + 1 ≤ lam) : m.allowed lam (srev i j) := by
  have : IsSRev lam (srev i j) := ⟨i, j, hij, rfl, hlen⟩
  cases m with
  | rbar => exact this
  | rbart => exact Or.inl this

/-- **Lemma 12 / 22 / Theorem 11 algorithm.**  Every signed permutation can be
sorted by super-short signed reversals with total cost at most
`2^α·Inv(π) + E(π)`. -/
theorem s_exists_sort_le (m : SModel) {lam : ℕ} (hlam : 2 ≤ lam) (α : ℕ) (π : SignedPerm n) :
    ∃ L : List (SOp n), (∀ o ∈ L, m.allowed lam o) ∧ SSorted ((sSys n α).run π L) ∧
      (sSys n α).total L ≤ 2 ^ α * Sec3.Inv π.abs + E π := by
  have hpow : 0 < 2 ^ α := by positivity
  have := (sSys n α).upper_bound (m.allowed lam)
    (fun σ => 2 ^ α * Sec3.Inv σ.abs + E σ) 1 1 (by
    intro σ hσ
    dsimp only at hσ ⊢
    by_cases h0 : Sec3.Inv σ.abs = 0
    · have hE : E σ ≠ 0 := by rw [h0] at hσ; simpa using hσ
      obtain ⟨p, hi, he⟩ := exists_srev_one σ h0 hE
      have hl : (srev p p).len = 1 := by simp [srev]
      refine ⟨[srev p p], by simpa using srev_allowed m p p le_rfl (by omega), ?_, ?_⟩
      · rw [System.run_single, sSys_act, hi, h0]; omega
      · rw [System.run_single, System.total_single, sSys_act, sSys_cost, hi, h0, hl]; simp; omega
    · obtain ⟨i, j, hadj, hi, he⟩ := exists_srev_adj σ h0
      have hl : (srev i j).len = 2 := by simp [srev]; omega
      have hij : i ≤ j := Fin.le_def.mpr (by omega)
      refine ⟨[srev i j], by simpa using srev_allowed m i j hij (by omega), ?_, ?_⟩
      · rw [System.run_single, sSys_act, he, ← hi]; nlinarith
      · rw [System.run_single, System.total_single, sSys_act, sSys_cost, he, hl, ← hi]
        ring_nf; omega) π
  obtain ⟨L, hL, hz, hc⟩ := this
  refine ⟨L, hL, ?_, by simpa using hc⟩
  rw [sSorted_iff]
  constructor
  · by_contra hc'; have := Nat.pos_of_ne_zero hc'; nlinarith
  · omega

theorem s_sortCosts_nonempty (m : SModel) {lam : ℕ} (hlam : 2 ≤ lam) (α : ℕ) (π : SignedPerm n) :
    ((sSys n α).sortCosts (m.allowed lam) SSorted π).Nonempty := by
  obtain ⟨L, hL, hs, _⟩ := s_exists_sort_le m hlam α π
  exact ⟨_, L, hL, hs, rfl⟩

theorem zero_of_sSorted {P : SignedPerm n → ℕ} (hP : ∀ σ, Sec3.Inv σ.abs = 0 → E σ = 0 → P σ = 0)
    (σ : SignedPerm n) (h : SSorted σ) : P σ = 0 := by
  rw [sSorted_iff] at h; exact hP σ h.1 h.2

/-- A greedy run of Algorithm 3 (maximising `ΔΦ / f`), made while unsorted. -/
def IsSGreedyRun (m : SModel) (lam α : ℕ) (π : SignedPerm n) (L : List (SOp n)) : Prop :=
  ∀ pre o post, L = pre ++ o :: post →
    ¬ SSorted ((sSys n α).run π pre) ∧
      (sSys n α).IsGreedy (m.allowed lam) Phi ((sSys n α).run π pre) o

/-- Lemma 12/22 in witness form: from any unsorted `σ` some allowed
super-short signed reversal `w` (length 1 or 2) has `ΔΦ = |w|`. -/
theorem s_witness (m : SModel) {lam : ℕ} (hlam : 2 ≤ lam) (σ : SignedPerm n)
    (hσ : ¬ SSorted σ) :
    ∃ w : SOp n, m.allowed lam w ∧ 1 ≤ w.len ∧ w.len ≤ 2 ∧
      Phi (sAct σ w) + w.len = Phi σ := by
  rw [sSorted_iff] at hσ
  by_cases h0 : Sec3.Inv σ.abs = 0
  · have hE : E σ ≠ 0 := fun h => hσ ⟨h0, h⟩
    obtain ⟨p, hi, he⟩ := exists_srev_one σ h0 hE
    have hl : (srev p p).len = 1 := by simp [srev]
    refine ⟨srev p p, srev_allowed m p p le_rfl (by omega), by omega, by omega, ?_⟩
    rw [Phi, Phi, hi, h0, hl]; omega
  · obtain ⟨i, j, hadj, hi, he⟩ := exists_srev_adj σ h0
    have hl : (srev i j).len = 2 := by simp [srev]; omega
    refine ⟨srev i j, srev_allowed m i j (Fin.le_def.mpr (by omega)) (by omega),
      by omega, by omega, ?_⟩
    rw [Phi, Phi, he, hl, ← hi]; ring

/-- **Algorithm 3 cost bound.**  If super-short steps satisfy
`c·L^α ≤ d·L` (`L ∈ {1, 2}`), then every greedy run has `c·f(S) ≤ d·Φ(π)`.
For `α = 1` take `c = d = 1` (Theorem 3); for general `α` take `c = 1`,
`d = 2^α` (Lemma 22). -/
theorem s_greedy_cost_le (m : SModel) {lam : ℕ} (hlam : 2 ≤ lam) (α : ℕ) (c d : ℕ)
    (hcd : ∀ L : ℕ, 1 ≤ L → L ≤ 2 → c * L ^ α ≤ d * L)
    (π : SignedPerm n) (L : List (SOp n)) (hL : IsSGreedyRun m lam α π L) :
    c * (sSys n α).total L ≤ d * Phi π := by
  have := (sSys n α).cost_le_of_steps Phi c d L π (by
    intro pre o post hsplit
    obtain ⟨hne, hg⟩ := hL pre o post hsplit
    set σ := (sSys n α).run π pre
    obtain ⟨w, hw, hwl1, hwl2, hwphi⟩ := s_witness m hlam σ hne
    have hwpos : 0 < (sSys n α).cost w := by rw [sSys_cost]; positivity
    have hdelta : (sSys n α).delta Phi σ w = w.len := by
      simp only [System.delta, sSys_act]; rw [← hwphi]; push_cast; ring
    have hgood := (sSys n α).greedy_ge_witness (m.allowed lam) Phi c d σ o w hg hw hwpos (by
      rw [hdelta, sSys_cost]; exact_mod_cast hcd w.len hwl1 hwl2)
    simp only [System.delta, sSys_act] at hgood
    simp only [sSys_act]
    have : ((c * (sSys n α).cost o + d * Phi (sAct σ o) : ℕ) : ℤ) ≤ (d * Phi σ : ℕ) := by
      push_cast at hgood ⊢; linarith
    exact_mod_cast this)
  omega

end Core
end Miranda2020
