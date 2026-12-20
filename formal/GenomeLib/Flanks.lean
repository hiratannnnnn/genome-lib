import GenomeLib.Contraction

set_option linter.style.header false

/-!
# Common flanks and several glued blocks

Two consequences of the contraction machinery of `GenomeLib.Contraction` for the
reversal + indel distance (`docs/sequeira/findings_rid.md`, Section 8.3):

* **Common flanks** (`rid_flanks`): if `S` and `P` begin with the same block `X`
  and end with the same block `Y`, whose labels occur nowhere else, then `X` and
  `Y` can be dropped without changing the sequences of operation kinds.  In the
  capped model of Hannenhalli–Pevzner (string ends are the caps) this says that a
  conserved adjacency with a cap is never broken: some optimal solution keeps
  `X` at the front and `Y` at the end and never inserts between a cap and them.
* **Several blocks** (`rid_blocks_iff`): blocks with pairwise disjoint labels can
  be contracted one after another; the contraction of each keeps the hypotheses
  of the others.  Hence every instance has the same distance as its canonical
  contraction in which every block of the list is a single gene.
-/

namespace GenomeLib
namespace SString

variable {ι δ ι' δ' : ℕ → Prop}

/-! ## Monotonicity and framing -/

theorem Step.mono (hι : ∀ l, ι l → ι' l) (hδ : ∀ l, δ l → δ' l) {k : Kind} {S T : SString}
    (h : Step ι δ k S T) : Step ι' δ' k S T := by
  cases k
  · obtain ⟨A, Q, C, rfl, rfl, hQ⟩ := h
    exact ⟨A, Q, C, rfl, rfl, fun g hg => hι _ (hQ g hg)⟩
  · exact h
  · obtain ⟨A, D, C, rfl, rfl, hD⟩ := h
    exact ⟨A, D, C, rfl, rfl, fun g hg => hδ _ (hD g hg)⟩

theorem Path.mono (hι : ∀ l, ι l → ι' l) (hδ : ∀ l, δ l → δ' l) {ks : List Kind}
    {S T : SString} (h : Path ι δ ks S T) : Path ι' δ' ks S T := by
  induction h with
  | nil S => exact .nil _
  | cons hs _ ih => exact .cons (hs.mono hι hδ) ih

theorem PathIn.mono {R : SString → Prop} (hι : ∀ l, ι l → ι' l) (hδ : ∀ l, δ l → δ' l)
    {ks : List Kind} {S T : SString} (h : PathIn ι δ R ks S T) : PathIn ι' δ' R ks S T := by
  induction h with
  | nil hr => exact .nil hr
  | cons hr hs _ ih => exact .cons hr (hs.mono hι hδ) ih

/-- An operation on `S` is an operation of the same kind on `X ++ S ++ Y`. -/
theorem Step.frame (X Y : SString) {k : Kind} {S T : SString} (h : Step ι δ k S T) :
    Step ι δ k (X ++ S ++ Y) (X ++ T ++ Y) := by
  cases k
  · obtain ⟨A, Q, C, rfl, rfl, hQ⟩ := h
    exact ⟨X ++ A, Q, C ++ Y, by simp, by simp, hQ⟩
  · obtain ⟨A, B, C, rfl, rfl⟩ := h
    exact ⟨X ++ A, B, C ++ Y, by simp, by simp⟩
  · obtain ⟨A, D, C, rfl, rfl, hD⟩ := h
    exact ⟨X ++ A, D, C ++ Y, by simp, by simp, hD⟩

theorem Path.frame (X Y : SString) {ks : List Kind} {S T : SString} (h : Path ι δ ks S T) :
    Path ι δ ks (X ++ S ++ Y) (X ++ T ++ Y) := by
  induction h with
  | nil S => exact .nil _
  | cons hs _ ih => exact .cons (hs.frame X Y) ih

/-! ## Common flanks -/

/-- Keep the labels that do not occur in `F`. -/
def outside (F : SString) (l : ℕ) : Bool := decide (l ∉ labels F)

theorem ridIns_frame {X Y S P : SString} (hP : Avoids (X ++ Y) P) {l : ℕ}
    (hl : ridIns S P l) : ridIns (X ++ S ++ Y) (X ++ P ++ Y) l := by
  obtain ⟨hlP, hlS⟩ := hl
  obtain ⟨g, hg, rfl⟩ := List.mem_map.mp hlP
  have hXY := hP g hg
  simp only [labels_append, List.mem_append, not_or] at hXY
  refine ⟨by simp [hlP], ?_⟩
  simp only [labels_append, List.mem_append, not_or]
  exact ⟨⟨hXY.1, hlS⟩, hXY.2⟩

/-- **Common flanks.**  If `S` and `P` both begin with `X` and end with `Y`, and
the labels of `X ++ Y` occur in neither middle part, then dropping the flanks
keeps exactly the same sequences of operation kinds.  With the string ends as
the caps of the linear model, a cap adjacency conserved in both genomes is never
broken by some optimal solution: solve the middle and frame it. -/
theorem rid_flanks {X Y S P : SString} (hS : Avoids (X ++ Y) S) (hP : Avoids (X ++ Y) P)
    (ks : List Kind) :
    Path (ridIns (X ++ S ++ Y) (X ++ P ++ Y)) (ridDel (X ++ S ++ Y) (X ++ P ++ Y)) ks
        (X ++ S ++ Y) (X ++ P ++ Y) ↔
      Path (ridIns S P) (ridDel S P) ks S P := by
  have hF : ∀ Z : SString, Avoids (X ++ Y) Z →
      keep (outside (X ++ Y)) (X ++ Z ++ Y) = Z := by
    intro Z hZ
    have hX : keep (outside (X ++ Y)) X = [] :=
      keep_eq_nil fun g hg => by simp [outside, labels, List.mem_map_of_mem hg]
    have hY : keep (outside (X ++ Y)) Y = [] :=
      keep_eq_nil fun g hg => by simp [outside, labels, List.mem_map_of_mem hg]
    have hZ' : keep (outside (X ++ Y)) Z = Z :=
      keep_of_forall fun g hg => by simpa [outside] using hZ g hg
    simp [hX, hY, hZ']
  constructor
  · intro h
    have := rid_restrict (outside (X ++ Y)) h
    rwa [hF S hS, hF P hP] at this
  · intro h
    refine (h.frame X Y).mono (fun _ hl => ridIns_frame hP hl) ?_
    intro l hl
    rw [ridDel_eq] at hl ⊢
    exact ridIns_frame hS hl

/-- Framing maps a path onto strings that begin with `X` and end with `Y`. -/
theorem Path.frameIn (X Y : SString) {ks : List Kind} {S T : SString} (h : Path ι δ ks S T) :
    PathIn ι δ (fun U => ∃ Z, U = X ++ Z ++ Y) ks (X ++ S ++ Y) (X ++ T ++ Y) := by
  induction h with
  | nil S => exact .nil ⟨_, rfl⟩
  | cons hs _ ih => exact .cons ⟨_, rfl⟩ (hs.frame X Y) ih

/-- …and every solution of the framed instance can be replaced by one with the
same kinds all of whose strings begin with `X` and end with `Y`: no operation
touches the flanks, in particular nothing is inserted between a cap and them. -/
theorem rid_flanks_fixed {X Y S P : SString} (hS : Avoids (X ++ Y) S)
    (hP : Avoids (X ++ Y) P) {ks : List Kind}
    (h : Path (ridIns (X ++ S ++ Y) (X ++ P ++ Y)) (ridDel (X ++ S ++ Y) (X ++ P ++ Y)) ks
      (X ++ S ++ Y) (X ++ P ++ Y)) :
    PathIn (ridIns (X ++ S ++ Y) (X ++ P ++ Y)) (ridDel (X ++ S ++ Y) (X ++ P ++ Y))
      (fun U => ∃ Z, U = X ++ Z ++ Y) ks (X ++ S ++ Y) (X ++ P ++ Y) := by
  have hm := (((rid_flanks hS hP ks).mp h).frameIn X Y)
  have hι : ∀ l, ridIns S P l → ridIns (X ++ S ++ Y) (X ++ P ++ Y) l :=
    fun _ hl => ridIns_frame hP hl
  have hδ : ∀ l, ridDel S P l → ridDel (X ++ S ++ Y) (X ++ P ++ Y) l := by
    intro l hl
    rw [ridDel_eq] at hl ⊢
    exact ridIns_frame hS hl
  exact hm.mono hι hδ

/-! ## Several blocks -/

/-- `W` is one block of `S`, or its labels are absent from `S`. -/
def Compatible (W S : SString) : Prop := HasBlock W S ∨ Avoids W S

/-- Erasing labels disjoint from `W` keeps `W` compatible. -/
theorem Compatible.keep_notIn {W W' S : SString} (hd : ∀ l ∈ labels W, l ∉ labels W')
    (hS : Compatible W S) : Compatible W (keep (notIn W') S) := by
  have hW : keep (notIn W') W = W :=
    keep_of_forall fun g hg => by simpa [notIn] using hd _ (label_mem_labels hg)
  rcases hS with ⟨A, X, C, rfl, hX, hAC⟩ | hS
  · refine .inl ⟨keep (notIn W') A, X, keep (notIn W') C, ?_, hX, ?_⟩
    · rcases hX with rfl | rfl <;> simp [hW]
    · intro g hg
      rw [← keep_append] at hg
      exact hAC g (mem_keep.mp hg).1
  · exact .inr fun g hg => hS g (mem_keep.mp hg).1

/-- Erase the tails of the listed blocks, one after another. -/
def contractAll : List (SGene × SString) → SString → SString
  | [], S => S
  | w :: Ws, S => contractAll Ws (keep (notIn w.2) S)

/-- The full block `h :: W'` of a list entry. -/
def block (w : SGene × SString) : SString := w.1 :: w.2

/-- **Several blocks at once.**  Blocks with distinct labels, pairwise disjoint,
each compatible with `S` and with `P`, can all be contracted to their first genes
without changing the sequences of operation kinds. -/
theorem rid_blocks_iff (Ws : List (SGene × SString))
    (hn : ∀ w ∈ Ws, (labels (block w)).Nodup)
    (hd : Ws.Pairwise fun a b => ∀ l ∈ labels (block a), l ∉ labels (block b))
    {S P : SString} (hS : ∀ w ∈ Ws, Compatible (block w) S)
    (hP : ∀ w ∈ Ws, Compatible (block w) P) (ks : List Kind) :
    Path (ridIns S P) (ridDel S P) ks S P ↔
      Path (ridIns (contractAll Ws S) (contractAll Ws P))
        (ridDel (contractAll Ws S) (contractAll Ws P)) ks
        (contractAll Ws S) (contractAll Ws P) := by
  induction Ws generalizing S P with
  | nil => exact Iff.rfl
  | cons w Ws ih =>
      obtain ⟨h, W'⟩ := w
      rw [List.pairwise_cons] at hd
      have hdis : ∀ v ∈ Ws, ∀ l ∈ labels (block v), l ∉ labels W' := by
        intro v hv l hl hl'
        refine hd.1 v hv l ?_ hl
        simp only [block, labels, List.map_cons, List.mem_cons]
        exact .inr hl'
      refine (rid_block_iff (hn (h, W') List.mem_cons_self) (hS (h, W') List.mem_cons_self)
        (hP (h, W') List.mem_cons_self) ks).trans ?_
      exact ih (fun v hv => hn v (by simp [hv])) hd.2
        (fun v hv => (hS v (by simp [hv])).keep_notIn (hdis v hv))
        (fun v hv => (hP v (by simp [hv])).keep_notIn (hdis v hv))

end SString
end GenomeLib
