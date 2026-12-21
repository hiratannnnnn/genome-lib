import GenomeLib.Flanks

set_option linter.style.header false

/-!
# Insertions are gaps: a variational formula for the reversal + indel distance

A run of `n` insertions does not depend on the order of the insertions, only on
the string it produces: `n` insertions take `S` to `T` exactly when `T` is `S`
with `n` blocks of insertable genes slipped into its gaps (`Gaps`,
`path_ins_iff_gaps`).  A deletion is an insertion read backwards (`Step.dual`,
`Path.dual`), so `n` deletions take `T` to `P` exactly when `T` is `P` with `n`
blocks slipped in.

Together with the normal form this gives a **variational formula**
(`path_iff_gaps`, `path_gaps`): a solution with `a` insertions, `b` reversals and
`c` deletions exists iff there are strings `S₁`, `S₂` with

* `S₁` = `S` with `a` blocks inserted,
* `S₂` = `P` with `c` blocks inserted,
* `S₁` sorted into `S₂` by `b` reversals (no indels).

So `d(S, P) = min over S₁, S₂ of gaps(S, S₁) + d_rev(S₁, S₂) + gaps(P, S₂)`.
An algorithm for the distance chooses `S₁` and `S₂`: a "merged insertion of `k`
runs" is one block of `S₁` that contains `k` runs of `P`
(`docs/sequeira/findings_rid.md`, Section 9).
-/

namespace GenomeLib
namespace SString

variable {ι δ ι' δ' : ℕ → Prop}

/-! ## Gaps -/

/-- `Gaps ι S T n`: `T` is `S` with `n` blocks of genes whose labels satisfy `ι`
inserted between (or around) its genes.  Blocks may be empty or adjacent. -/
inductive Gaps (ι : ℕ → Prop) : SString → SString → ℕ → Prop
  | nil : Gaps ι [] [] 0
  | keep (g : SGene) {S T : SString} {n : ℕ} : Gaps ι S T n → Gaps ι (g :: S) (g :: T) n
  | block (Q : SString) {S T : SString} {n : ℕ} :
      (∀ g ∈ Q, ι g.label) → Gaps ι S T n → Gaps ι S (Q ++ T) (n + 1)

namespace Gaps

theorem refl (S : SString) : Gaps ι S S 0 := by
  induction S with
  | nil => exact .nil
  | cons g S ih => exact .keep g ih

/-- An empty block may be added anywhere. -/
theorem succ {S T : SString} {n : ℕ} (h : Gaps ι S T n) : Gaps ι S T (n + 1) := by
  simpa using Gaps.block [] (by simp) h

theorem mono {S T : SString} {m n : ℕ} (h : Gaps ι S T m) (hmn : m ≤ n) : Gaps ι S T n := by
  induction hmn with
  | refl => exact h
  | step _ ih => exact ih.succ

/-- One more insertion is one more block: a block slipped into an inserted
block is merged with it (and an empty block pads the count). -/
theorem insert {S T : SString} {n : ℕ} (h : Gaps ι S T n) {A Q C : SString}
    (hT : T = A ++ C) (hQ : ∀ g ∈ Q, ι g.label) : Gaps ι S (A ++ Q ++ C) (n + 1) := by
  induction h generalizing A C with
  | nil =>
      obtain ⟨rfl, rfl⟩ := List.append_eq_nil_iff.mp hT.symm
      simpa using Gaps.block Q hQ .nil
  | keep g h ih =>
      rcases A with _ | ⟨a, A⟩
      · subst hT
        simpa using Gaps.block Q hQ (Gaps.keep g h)
      · simp only [List.cons_append, List.cons.injEq] at hT
        obtain ⟨rfl, hT⟩ := hT
        simpa using Gaps.keep g (ih hT)
  | @block Q₀ S T n hQ₀ h ih =>
      rcases List.append_eq_append_iff.mp hT.symm with ⟨a', hQ₀a, hC⟩ | ⟨c', hA, hTc⟩
      · subst hQ₀a hC
        have hB : ∀ g ∈ A ++ Q ++ a', ι g.label := by
          intro g hg
          simp only [List.mem_append] at hg
          rcases hg with (hg | hg) | hg
          · exact hQ₀ g (List.mem_append_left _ hg)
          · exact hQ g hg
          · exact hQ₀ g (List.mem_append_right _ hg)
        simpa using (Gaps.block (A ++ Q ++ a') hB h).succ
      · subst hA
        simpa using Gaps.block Q₀ hQ₀ (ih hTc)

/-- Every insertable gene of `T` comes from a block. -/
theorem labels_sub {S T : SString} {n : ℕ} (h : Gaps ι S T n) {g : SGene} (hg : g ∈ T) :
    g ∈ S ∨ ι g.label := by
  induction h with
  | nil => simp at hg
  | keep a _ ih =>
      rcases List.mem_cons.mp hg with rfl | hg
      · exact .inl (by simp)
      · exact (ih hg).imp_left (by simp [·])
  | block Q hQ _ ih =>
      rcases List.mem_append.mp hg with hg | hg
      · exact .inr (hQ g hg)
      · exact ih hg

end Gaps

/-! ## Counting the blocks -/

/-- The number of maximal segments of genes with `q` in a string; the flag says
whether the previous gene had `q`. -/
def segsFrom (q : ℕ → Bool) : Bool → SString → ℕ
  | _, [] => 0
  | b, g :: T => (if q g.label && !b then 1 else 0) + segsFrom q (q g.label) T

/-- The number of maximal segments of genes with `q`. -/
def segs (q : ℕ → Bool) (T : SString) : ℕ := segsFrom q false T

theorem segsFrom_true_le (q : ℕ → Bool) (T : SString) :
    segsFrom q true T ≤ segsFrom q false T := by
  cases T with
  | nil => simp [segsFrom]
  | cons g T => cases h : q g.label <;> simp [segsFrom, h]

/-- An all-`q` prefix glued to an open segment adds nothing. -/
theorem segsFrom_true_append {q : ℕ → Bool} {Q : SString} (hQ : ∀ g ∈ Q, q g.label)
    (T : SString) : segsFrom q true (Q ++ T) ≤ segsFrom q false T := by
  induction Q with
  | nil => exact segsFrom_true_le q T
  | cons x Q ih =>
      have hx : q x.label = true := hQ x (by simp)
      simpa [segsFrom, hx] using ih fun g hg => hQ g (by simp [hg])

theorem segsFrom_append_le {q : ℕ → Bool} {Q : SString} (hQ : ∀ g ∈ Q, q g.label)
    (b : Bool) (T : SString) : segsFrom q b (Q ++ T) ≤ segsFrom q false T + 1 := by
  cases Q with
  | nil =>
      cases b
      · simp
      · exact (segsFrom_true_le q T).trans (Nat.le_succ _)
  | cons x Q =>
      have hx : q x.label = true := hQ x (by simp)
      have := segsFrom_true_append (fun g hg => hQ g (List.mem_cons_of_mem x hg)) T
      simp only [List.cons_append, segsFrom, hx]
      split_ifs <;> omega

/-- **Blocks are segments.**  If no gene of `S` may be inserted, `T` is `S` with
`n` insertable blocks slipped in iff erasing the insertable genes of `T` gives
`S` and `T` has at most `n` maximal segments of insertable genes.  So the least
number of insertions taking `S` to `T` is the number of these segments. -/
theorem gaps_iff_segs {q : ℕ → Bool} {S T : SString} (hS : ∀ g ∈ S, q g.label = false)
    {n : ℕ} :
    Gaps (fun l => q l = true) S T n ↔ keep (fun l => !q l) T = S ∧ segs q T ≤ n := by
  constructor
  · intro h
    induction h with
    | nil => simp [keep, segs, segsFrom]
    | keep g _ ih =>
        have hg : q g.label = false := hS g (by simp)
        obtain ⟨h₁, h₂⟩ := ih fun x hx => hS x (by simp [hx])
        refine ⟨?_, ?_⟩
        · simp only [keep, List.filter_cons, hg, Bool.not_false, if_true] at h₁ ⊢
          rw [h₁]
        · simpa [segs, segsFrom, hg] using h₂
    | @block Q S T n hQ _ ih =>
        obtain ⟨h₁, h₂⟩ := ih hS
        refine ⟨?_, ?_⟩
        · rw [keep_append, keep_eq_nil (fun g hg => by simp [hQ g hg]), h₁, List.nil_append]
        · exact (segsFrom_append_le hQ false T).trans (by simpa [segs] using h₂)
  · rintro ⟨rfl, hn⟩
    suffices key : ∀ T : SString, Gaps (fun l => q l = true) (keep (fun l => !q l) T) T
        (segs q T) ∧ ∀ Q : SString, Q ≠ [] → (∀ g ∈ Q, q g.label) →
          Gaps (fun l => q l = true) (keep (fun l => !q l) T) (Q ++ T)
            (segsFrom q true T + 1) from (key T).1.mono hn
    intro T
    induction T with
    | nil => exact ⟨.nil, fun Q _ hQ => by simpa using Gaps.block Q hQ .nil⟩
    | cons g T ih =>
        cases hg : q g.label
        · have hk : keep (fun l => !q l) (g :: T) = g :: keep (fun l => !q l) T := by
            simp [keep, hg]
          have h₀ : Gaps (fun l => q l = true) (keep (fun l => !q l) (g :: T)) (g :: T)
              (segs q T) := hk ▸ Gaps.keep g ih.1
          refine ⟨by simpa [segs, segsFrom, hg] using h₀, fun Q _ hQ => ?_⟩
          simpa [segsFrom, hg, segs] using Gaps.block Q hQ h₀
        · have hk : keep (fun l => !q l) (g :: T) = keep (fun l => !q l) T := by
            simp [keep, hg]
          rw [hk]
          refine ⟨?_, fun Q _ hQ => ?_⟩
          · have := ih.2 [g] (by simp) (by simp [hg])
            simpa [segs, segsFrom, hg, Nat.add_comm] using this
          · have := ih.2 (Q ++ [g]) (by simp) (by
              intro x hx
              rcases List.mem_append.mp hx with hx | hx
              · exact hQ x hx
              · rw [List.mem_singleton.mp hx]; exact hg)
            simpa [segsFrom, hg] using this

/-! ## Insertions are gaps -/

theorem Path.ins_of_gaps {S T : SString} {n : ℕ} (h : Gaps ι S T n) :
    Path ι δ (List.replicate n .ins) S T := by
  induction h with
  | nil => exact .nil _
  | keep g _ ih => simpa using ih.frame [g] []
  | @block Q S T n hQ _ ih =>
      rw [List.replicate_succ']
      exact ih.append (.cons ⟨[], Q, T, rfl, rfl, hQ⟩ (.nil _))

theorem Path.gaps_of_ins {n : ℕ} {S T : SString} (h : Path ι δ (List.replicate n .ins) S T) :
    Gaps ι S T n := by
  induction n generalizing T with
  | zero => exact (Path.nil_inv h) ▸ Gaps.refl S
  | succ n ih =>
      rw [List.replicate_succ'] at h
      obtain ⟨U, hU, hT⟩ := h.split
      obtain ⟨V, ⟨A, Q, C, rfl, rfl, hQ⟩, hV⟩ := hT.cons_inv
      rw [← Path.nil_inv hV]
      exact (ih hU).insert rfl hQ

/-- **Insertions are gaps.**  `n` insertions take `S` to `T` iff `T` is `S` with
`n` blocks of insertable genes slipped in: the order of the insertions is
irrelevant. -/
theorem path_ins_iff_gaps {n : ℕ} {S T : SString} :
    Path ι δ (List.replicate n .ins) S T ↔ Gaps ι S T n :=
  ⟨Path.gaps_of_ins, Path.ins_of_gaps⟩

/-! ## Reading a solution backwards -/

/-- Insertions and deletions trade places when time runs backwards. -/
def Kind.dual : Kind → Kind
  | .ins => .del
  | .rev => .rev
  | .del => .ins

theorem Step.dual {k : Kind} {S T : SString} (h : Step ι δ k S T) : Step δ ι k.dual T S := by
  cases k
  · obtain ⟨A, Q, C, rfl, rfl, hQ⟩ := h
    exact ⟨A, Q, C, rfl, rfl, hQ⟩
  · obtain ⟨A, B, C, rfl, rfl⟩ := h
    exact ⟨A, rv B, C, rfl, by simp⟩
  · obtain ⟨A, D, C, rfl, rfl, hD⟩ := h
    exact ⟨A, D, C, rfl, rfl, hD⟩

/-- A solution read backwards solves the reversed instance, with the roles of
the insertable and deletable labels exchanged. -/
theorem Path.dual {ks : List Kind} {S T : SString} (h : Path ι δ ks S T) :
    Path δ ι (ks.reverse.map Kind.dual) T S := by
  induction h with
  | nil S => exact .nil S
  | cons hs _ ih => simpa using ih.append (.cons hs.dual (.nil _))

theorem Path.del_iff_gaps {n : ℕ} {T P : SString} :
    Path ι δ (List.replicate n .del) T P ↔ Gaps δ P T n := by
  rw [← path_ins_iff_gaps (δ := ι)]
  constructor
  · intro h
    simpa [Kind.dual] using h.dual
  · intro h
    simpa [Kind.dual] using h.dual

/-- Reversals ignore which labels may be inserted or deleted. -/
theorem Path.rev_any {b : ℕ} {S T : SString} (h : Path ι δ (List.replicate b .rev) S T) :
    Path ι' δ' (List.replicate b .rev) S T := by
  induction b generalizing S with
  | zero => exact (Path.nil_inv h) ▸ .nil _
  | succ b ih =>
      obtain ⟨U, hs, hU⟩ := h.cons_inv
      exact .cons hs (ih hU)

/-! ## The variational formula -/

/-- **Variational formula.**  `a` insertions, then `b` reversals, then `c`
deletions take `S` to `P` iff some `S₁` (`S` with `a` blocks inserted) is sorted
by `b` pure reversals into some `S₂` (`P` with `c` blocks inserted). -/
theorem path_iff_gaps {a b c : ℕ} {S P : SString} :
    Path ι δ (List.replicate a .ins ++ List.replicate b .rev ++ List.replicate c .del) S P ↔
      ∃ S₁ S₂, Gaps ι S S₁ a ∧ Path NoIndel NoIndel (List.replicate b .rev) S₁ S₂ ∧
        Gaps δ P S₂ c := by
  constructor
  · intro h
    obtain ⟨S₂, h₁, h₃⟩ := h.split
    obtain ⟨S₁, h₁, h₂⟩ := h₁.split
    exact ⟨S₁, S₂, h₁.gaps_of_ins, h₂.rev_any, Path.del_iff_gaps.mp h₃⟩
  · rintro ⟨S₁, S₂, h₁, h₂, h₃⟩
    exact ((Path.ins_of_gaps h₁).append h₂.rev_any).append (Path.del_iff_gaps.mpr h₃)

/-- Every solution, in any order, gives such a pair `S₁`, `S₂` with the same
numbers of insertions, reversals and deletions. -/
theorem path_gaps {ks : List Kind} {S P : SString} (h : Path ι δ ks S P) :
    ∃ S₁ S₂, Gaps ι S S₁ (ks.count .ins) ∧
      Path NoIndel NoIndel (List.replicate (ks.count .rev) .rev) S₁ S₂ ∧
      Gaps δ P S₂ (ks.count .del) :=
  path_iff_gaps.mp (normal_form h)

/-! ## The reversal + indel distance -/

/-- The insertable labels as a Boolean test. -/
def ridInsB (S P : SString) (l : ℕ) : Bool := decide (l ∈ labels P ∧ l ∉ labels S)

theorem ridIns_eq (S P : SString) : ridIns S P = fun l => ridInsB S P l = true := by
  funext l
  simp [ridIns, ridInsB]

theorem ridInsB_of_mem {S P : SString} {g : SGene} (hg : g ∈ S) : ridInsB S P g.label = false := by
  simp [ridInsB, label_mem_labels hg]

/-- **Variational formula for the reversal + indel distance.**  `a` insertions,
`b` reversals and `c` deletions (in any order) take `S` to `P` iff there are
`S₁ ⊇ S` and `S₂ ⊇ P`, each obtained by slipping only allowed genes in, with at
most `a` (resp. `c`) maximal segments of slipped-in genes, and `S₁` sorts into
`S₂` with `b` reversals.  Hence

`d(S, P) = min_{S₁, S₂} segs(S₁) + d_rev(S₁, S₂) + segs(S₂)`. -/
theorem rid_iff_segs {a b c : ℕ} {S P : SString} :
    Path (ridIns S P) (ridDel S P)
        (List.replicate a .ins ++ List.replicate b .rev ++ List.replicate c .del) S P ↔
      ∃ S₁ S₂, keep (fun l => !ridInsB S P l) S₁ = S ∧ segs (ridInsB S P) S₁ ≤ a ∧
        Path NoIndel NoIndel (List.replicate b .rev) S₁ S₂ ∧
        keep (fun l => !ridInsB P S l) S₂ = P ∧ segs (ridInsB P S) S₂ ≤ c := by
  rw [path_iff_gaps, ridDel_eq, ridIns_eq S P, ridIns_eq P S]
  simp only [gaps_iff_segs (fun g hg => ridInsB_of_mem hg)]
  constructor
  · rintro ⟨S₁, S₂, ⟨h₁, h₂⟩, h₃, h₄, h₅⟩
    exact ⟨S₁, S₂, h₁, h₂, h₃, h₄, h₅⟩
  · rintro ⟨S₁, S₂, h₁, h₂, h₃, h₄, h₅⟩
    exact ⟨S₁, S₂, ⟨h₁, h₂⟩, h₃, h₄, h₅⟩

end SString
end GenomeLib
