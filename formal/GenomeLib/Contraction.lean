import GenomeLib.NormalForm

set_option linter.style.header false

/-!
# Contracting glued blocks

Two string homomorphisms move sequences of reversals, insertions and deletions
from one instance to another **without changing the kinds of the operations**:

* `keep p` erases every gene whose label fails `p` (`Step.restrict`,
  `Path.restrict`);
* a substitution `σ` replaces each gene by a block, compatibly with reading
  backwards (`σ (−g) = rv (σ g)`) (`Step.subst`, `Path.subst`).

If `S` and `P` are both fixed by "erase, then substitute back", the two maps are
inverse on the instance, so the instance and its contraction admit exactly the
same sequences of operation kinds (`path_iff_contract`).  Moreover every path can
be replaced by one, with the same kinds, all of whose strings are substitution
images (`path_glued`): the substituted blocks are never cut.

The main instance is a block `W = h :: W'` with distinct labels whose labels
occur, in each of `S` and `P`, either nowhere or exactly as one contiguous copy of
`W` or `rv W` (`HasBlock`, `Avoids`).  For the reversal + indel distance
(`ridIns`, `ridDel`: insert only genes missing from `S`, delete only genes
missing from `P`) `W` may be replaced by its first gene (`rid_block_iff`,
`rid_block_glued`).  Two cases matter (`docs/sequeira/findings_rid.md`):

* a run of `P` (a block of genes absent from `S`) can be treated as one gene:
  some optimal solution inserts it whole and never splits it;
* a block contiguous in both genomes (a conserved adjacency, in either
  orientation) is never cut by some optimal solution.

Labels outside `W` may be repeated.
-/

namespace GenomeLib

namespace SGene

theorem neg_ne_self (g : SGene) : g.neg ≠ g := by
  cases g with
  | mk l b => cases b <;> simp [neg]

end SGene

namespace SString

/-! ## Labels -/

/-- The labels of a string. -/
def labels (W : SString) : List ℕ := W.map SGene.label

@[simp] theorem labels_append (X Y : SString) : labels (X ++ Y) = labels X ++ labels Y := by
  simp [labels]

@[simp] theorem labels_rv (X : SString) : labels (rv X) = (labels X).reverse := by
  simp [labels, rv, List.map_reverse, Function.comp_def]

theorem label_mem_labels {g : SGene} {X : SString} (h : g ∈ X) : g.label ∈ labels X :=
  List.mem_map_of_mem h

/-! ## Erasing labels -/

/-- Keep the genes whose label satisfies `p`. -/
def keep (p : ℕ → Bool) (S : SString) : SString := S.filter fun g => p g.label

@[simp] theorem keep_append (p : ℕ → Bool) (X Y : SString) :
    keep p (X ++ Y) = keep p X ++ keep p Y := by
  simp [keep, List.filter_append]

@[simp] theorem keep_rv (p : ℕ → Bool) (X : SString) : keep p (rv X) = rv (keep p X) := by
  simp [keep, rv, List.filter_map, List.filter_reverse, Function.comp_def]

theorem mem_keep {p : ℕ → Bool} {g : SGene} {X : SString} :
    g ∈ keep p X ↔ g ∈ X ∧ p g.label := by
  simp [keep]

theorem mem_labels_keep {p : ℕ → Bool} {l : ℕ} {X : SString} :
    l ∈ labels (keep p X) ↔ l ∈ labels X ∧ p l := by
  simp only [labels, List.mem_map, mem_keep]
  constructor
  · rintro ⟨g, ⟨hg, hp⟩, rfl⟩
    exact ⟨⟨g, hg, rfl⟩, hp⟩
  · rintro ⟨⟨g, hg, rfl⟩, hp⟩
    exact ⟨g, ⟨hg, hp⟩, rfl⟩

theorem keep_of_forall {p : ℕ → Bool} {X : SString} (h : ∀ g ∈ X, p g.label) :
    keep p X = X :=
  List.filter_eq_self.mpr h

theorem keep_eq_nil {p : ℕ → Bool} {X : SString} (h : ∀ g ∈ X, p g.label = false) :
    keep p X = [] :=
  List.filter_eq_nil_iff.mpr fun g hg => by simp [h g hg]

variable {ι δ ι' δ' : ℕ → Prop}

/-- Erasing labels maps a step to a step of the same kind (possibly an empty
one); the erased model may be any one that allows the surviving labels. -/
theorem Step.restrict (p : ℕ → Bool) (hι : ∀ l, p l → ι l → ι' l) (hδ : ∀ l, p l → δ l → δ' l)
    {k : Kind} {S T : SString} (h : Step ι δ k S T) :
    Step ι' δ' k (keep p S) (keep p T) := by
  cases k
  · obtain ⟨A, Q, C, rfl, rfl, hQ⟩ := h
    exact ⟨keep p A, keep p Q, keep p C, by simp, by simp, fun g hg =>
      hι _ (mem_keep.mp hg).2 (hQ g (mem_keep.mp hg).1)⟩
  · obtain ⟨A, B, C, rfl, rfl⟩ := h
    exact ⟨keep p A, keep p B, keep p C, by simp, by simp⟩
  · obtain ⟨A, D, C, rfl, rfl, hD⟩ := h
    exact ⟨keep p A, keep p D, keep p C, by simp, by simp, fun g hg =>
      hδ _ (mem_keep.mp hg).2 (hD g (mem_keep.mp hg).1)⟩

theorem Path.restrict (p : ℕ → Bool) (hι : ∀ l, p l → ι l → ι' l)
    (hδ : ∀ l, p l → δ l → δ' l) {ks : List Kind} {S T : SString} (h : Path ι δ ks S T) :
    Path ι' δ' ks (keep p S) (keep p T) := by
  induction h with
  | nil S => exact .nil _
  | cons hs _ ih => exact .cons (hs.restrict p hι hδ) ih

/-! ## Substituting blocks for genes -/

/-- A substitution of a block for each gene that commutes with reading
backwards. -/
structure Subst where
  f : SGene → SString
  f_neg : ∀ g, f g.neg = rv (f g)

namespace Subst

variable (σ : Subst)

/-- Apply the substitution to every gene. -/
def app (S : SString) : SString := S.flatMap σ.f

/-- Genes allowed by `ι'` are replaced by blocks allowed by `ι`. -/
def Maps (ι' ι : ℕ → Prop) : Prop := ∀ g, ι' g.label → ∀ x ∈ σ.f g, ι x.label

@[simp] theorem app_nil : σ.app [] = [] := rfl

@[simp] theorem app_cons (g : SGene) (X : SString) : σ.app (g :: X) = σ.f g ++ σ.app X := by
  simp [app]

@[simp] theorem app_append (X Y : SString) : σ.app (X ++ Y) = σ.app X ++ σ.app Y := by
  simp [app, List.flatMap_append]

@[simp] theorem app_rv (X : SString) : σ.app (rv X) = rv (σ.app X) := by
  induction X with
  | nil => rfl
  | cons g X ih =>
      have h : rv (g :: X) = rv X ++ [g.neg] := by simp [rv]
      rw [h, app_append, ih]
      simp [σ.f_neg]

theorem maps_app {σ : Subst} {ι' ι : ℕ → Prop} (hm : σ.Maps ι' ι) {Q : SString}
    (hQ : ∀ g ∈ Q, ι' g.label) : ∀ x ∈ σ.app Q, ι x.label := by
  intro x hx
  obtain ⟨g, hg, hx⟩ := List.mem_flatMap.mp hx
  exact hm g (hQ g hg) x hx

end Subst

theorem Step.subst (σ : Subst) (hι : σ.Maps ι' ι) (hδ : σ.Maps δ' δ) {k : Kind}
    {S T : SString} (h : Step ι' δ' k S T) : Step ι δ k (σ.app S) (σ.app T) := by
  cases k
  · obtain ⟨A, Q, C, rfl, rfl, hQ⟩ := h
    exact ⟨σ.app A, σ.app Q, σ.app C, by simp, by simp, Subst.maps_app hι hQ⟩
  · obtain ⟨A, B, C, rfl, rfl⟩ := h
    exact ⟨σ.app A, σ.app B, σ.app C, by simp, by simp⟩
  · obtain ⟨A, D, C, rfl, rfl, hD⟩ := h
    exact ⟨σ.app A, σ.app D, σ.app C, by simp, by simp, Subst.maps_app hδ hD⟩

theorem Path.subst (σ : Subst) (hι : σ.Maps ι' ι) (hδ : σ.Maps δ' δ) {ks : List Kind}
    {S T : SString} (h : Path ι' δ' ks S T) : Path ι δ ks (σ.app S) (σ.app T) := by
  induction h with
  | nil S => exact .nil _
  | cons hs _ ih => exact .cons (hs.subst σ hι hδ) ih

/-! ## Paths through a set of strings -/

/-- A path all of whose strings (including both ends) satisfy `R`. -/
inductive PathIn (ι δ : ℕ → Prop) (R : SString → Prop) : List Kind → SString → SString → Prop
  | nil {S : SString} : R S → PathIn ι δ R [] S S
  | cons {k : Kind} {ks : List Kind} {S T U : SString} :
      R S → Step ι δ k S T → PathIn ι δ R ks T U → PathIn ι δ R (k :: ks) S U

theorem PathIn.toPath {R : SString → Prop} {ks : List Kind} {S T : SString}
    (h : PathIn ι δ R ks S T) : Path ι δ ks S T := by
  induction h with
  | nil _ => exact .nil _
  | cons _ hs _ ih => exact .cons hs ih

/-- Erasing and substituting moves a path onto substitution images. -/
theorem Path.toGlued (σ : Subst) (p : ℕ → Bool) (hι : ∀ l, p l → ι l → ι' l)
    (hδ : ∀ l, p l → δ l → δ' l) (mι : σ.Maps ι' ι) (mδ : σ.Maps δ' δ) {ks : List Kind}
    {S T : SString} (h : Path ι δ ks S T) :
    PathIn ι δ (fun U => ∃ V, U = σ.app V) ks (σ.app (keep p S)) (σ.app (keep p T)) := by
  induction h with
  | nil S => exact .nil ⟨_, rfl⟩
  | cons hs _ ih => exact .cons ⟨_, rfl⟩ ((hs.restrict p hι hδ).subst σ mι mδ) ih

/-! ## Contraction -/

/-- If erasing the labels outside `p` and substituting back fixes `S` and `P`,
and the two maps respect the allowed indel labels, the instance and its
contraction admit exactly the same operation sequences. -/
theorem path_iff_contract (σ : Subst) (p : ℕ → Bool) (hι : ∀ l, p l → ι l → ι' l)
    (hδ : ∀ l, p l → δ l → δ' l) (mι : σ.Maps ι' ι) (mδ : σ.Maps δ' δ) {S P : SString}
    (hS : σ.app (keep p S) = S) (hP : σ.app (keep p P) = P) (ks : List Kind) :
    Path ι δ ks S P ↔ Path ι' δ' ks (keep p S) (keep p P) := by
  constructor
  · exact Path.restrict p hι hδ
  · intro h
    have := h.subst σ mι mδ
    rwa [hS, hP] at this

/-- Under the same hypotheses every path can be replaced by one with the same
kinds whose strings are all substitution images: the blocks are never cut. -/
theorem path_glued (σ : Subst) (p : ℕ → Bool) (hι : ∀ l, p l → ι l → ι' l)
    (hδ : ∀ l, p l → δ l → δ' l) (mι : σ.Maps ι' ι) (mδ : σ.Maps δ' δ) {S P : SString}
    (hS : σ.app (keep p S) = S) (hP : σ.app (keep p P) = P) {ks : List Kind}
    (h : Path ι δ ks S P) : PathIn ι δ (fun U => ∃ V, U = σ.app V) ks S P := by
  have := h.toGlued σ p hι hδ mι mδ
  rwa [hS, hP] at this

/-! ## Gluing one block to a gene -/

/-- Substitute `h :: W'` for `h` (and `rv (h :: W')` for `−h`). -/
def glue (h : SGene) (W' : SString) : Subst where
  f g := if g = h then h :: W' else if g = h.neg then rv (h :: W') else [g]
  f_neg g := by
    by_cases h₁ : g = h
    · subst h₁
      simp [SGene.neg_ne_self]
    · by_cases h₂ : g = h.neg
      · subst h₂
        simp [SGene.neg_ne_self]
      · have h₃ : g.neg ≠ h := fun e => h₂ (by rw [← e, SGene.neg_neg])
        have h₄ : g.neg ≠ h.neg := fun e => h₁ (by
          rw [← SGene.neg_neg g, e, SGene.neg_neg])
        simp [h₁, h₂, h₃, h₄, rv]

/-- A gene of a glued block is `h`'s block, or the gene itself. -/
theorem mem_glue {h g x : SGene} {W' : SString} (hx : x ∈ (glue h W').f g) :
    (g.label = h.label ∧ x.label ∈ labels (h :: W')) ∨ x = g := by
  simp only [glue] at hx
  split_ifs at hx with h₁ h₂
  · subst h₁
    exact .inl ⟨rfl, label_mem_labels hx⟩
  · subst h₂
    refine .inl ⟨rfl, ?_⟩
    have := label_mem_labels hx
    simpa using this
  · exact .inr (List.mem_singleton.mp hx)

/-- Keep every label except those of `W'`. -/
def notIn (W' : SString) (l : ℕ) : Bool := decide (l ∉ labels W')

/-- The labels of `W` occur nowhere in `S`. -/
def Avoids (W S : SString) : Prop := ∀ g ∈ S, g.label ∉ labels W

/-- `S` contains `W` (or `rv W`) as one contiguous block, and the labels of `W`
occur nowhere else. -/
def HasBlock (W S : SString) : Prop :=
  ∃ A X C, S = A ++ X ++ C ∧ (X = W ∨ X = rv W) ∧ Avoids W (A ++ C)

theorem app_glue_of_avoids {h : SGene} {W' X : SString} (hX : Avoids (h :: W') X) :
    (glue h W').app X = X := by
  induction X with
  | nil => rfl
  | cons g X ih =>
      have hg : g.label ∉ labels (h :: W') := hX g (by simp)
      have h₁ : g ≠ h := fun e => hg (by simp [labels, e])
      have h₂ : g ≠ h.neg := fun e => hg (by simp [labels, e])
      rw [Subst.app_cons, ih (fun x hx => hX x (by simp [hx]))]
      simp [glue, h₁, h₂]

theorem keep_of_avoids {h : SGene} {W' X : SString} (hX : Avoids (h :: W') X) :
    keep (notIn W') X = X :=
  keep_of_forall fun g hg => by
    have := hX g hg
    simp only [labels, List.map_cons, List.mem_cons, not_or] at this
    simpa [notIn, labels] using this.2

theorem keep_block {h : SGene} {W' : SString} (hn : (labels (h :: W')).Nodup) :
    keep (notIn W') (h :: W') = [h] := by
  simp only [labels, List.map_cons, List.nodup_cons] at hn
  have hW : keep (notIn W') W' = [] :=
    keep_eq_nil fun g hg => by simp [notIn, labels, List.mem_map_of_mem hg]
  have hh : notIn W' h.label = true := by simpa [notIn, labels] using hn.1
  simp only [keep, List.filter_cons, hh, if_true] at hW ⊢
  rw [hW]

/-- Both cases of a block-compatible string are fixed by erase-then-glue. -/
theorem glue_keep_fixed {h : SGene} {W' S : SString} (hn : (labels (h :: W')).Nodup)
    (hS : HasBlock (h :: W') S ∨ Avoids (h :: W') S) :
    (glue h W').app (keep (notIn W') S) = S := by
  rcases hS with ⟨A, X, C, rfl, hX, hAC⟩ | hS
  · have hA : Avoids (h :: W') A := fun g hg => hAC g (by simp [hg])
    have hC : Avoids (h :: W') C := fun g hg => hAC g (by simp [hg])
    simp only [keep_append, Subst.app_append, keep_of_avoids hA, keep_of_avoids hC,
      app_glue_of_avoids hA, app_glue_of_avoids hC]
    rcases hX with rfl | rfl
    · rw [keep_block hn]
      simp [glue]
    · rw [keep_rv, keep_block hn]
      simp [glue, rv, SGene.neg_ne_self]
  · rw [keep_of_avoids hS, app_glue_of_avoids hS]

theorem labels_of_hasBlock {W S : SString} (h : HasBlock W S) {l : ℕ} (hl : l ∈ labels W) :
    l ∈ labels S := by
  obtain ⟨A, X, C, rfl, hX, -⟩ := h
  rcases hX with rfl | rfl <;> simp [hl]

/-- A block-compatible string contains the first label iff it has the block. -/
theorem hasBlock_of_mem {h : SGene} {W' S : SString}
    (hS : HasBlock (h :: W') S ∨ Avoids (h :: W') S) (hm : h.label ∈ labels S) :
    HasBlock (h :: W') S := by
  rcases hS with hS | hS
  · exact hS
  · exfalso
    obtain ⟨g, hg, he⟩ := List.mem_map.mp hm
    exact hS g hg (by simp [labels, he])

theorem avoids_of_not_mem {h : SGene} {W' S : SString}
    (hS : HasBlock (h :: W') S ∨ Avoids (h :: W') S) (hm : h.label ∉ labels S) :
    Avoids (h :: W') S := by
  rcases hS with hS | hS
  · exact absurd (labels_of_hasBlock hS (by simp [labels])) hm
  · exact hS

/-! ## The reversal + indel model -/

/-- Labels that may be inserted: in `P`, not in `S`. -/
def ridIns (S P : SString) (l : ℕ) : Prop := l ∈ labels P ∧ l ∉ labels S

/-- Labels that may be deleted: in `S`, not in `P`. -/
def ridDel (S P : SString) (l : ℕ) : Prop := l ∈ labels S ∧ l ∉ labels P

theorem ridIns_keep {p : ℕ → Bool} {S P : SString} {l : ℕ} :
    ridIns (keep p S) (keep p P) l ↔ p l ∧ ridIns S P l := by
  simp only [ridIns, mem_labels_keep]
  constructor
  · rintro ⟨⟨h₁, h₂⟩, h₃⟩
    exact ⟨h₂, h₁, fun h => h₃ ⟨h, h₂⟩⟩
  · rintro ⟨h₂, h₁, h₃⟩
    exact ⟨⟨h₁, h₂⟩, fun h => h₃ h.1⟩

theorem ridDel_eq (S P : SString) : ridDel S P = ridIns P S := rfl

theorem ridDel_keep {p : ℕ → Bool} {S P : SString} {l : ℕ} :
    ridDel (keep p S) (keep p P) l ↔ p l ∧ ridDel S P l := by
  rw [ridDel_eq, ridDel_eq]
  exact ridIns_keep

/-- In the reversal + indel model a block-compatible gene `h` is replaced only by
blocks that may be inserted whenever `h` may. -/
theorem glue_maps_rid {h : SGene} {W' S P : SString}
    (hS : HasBlock (h :: W') S ∨ Avoids (h :: W') S)
    (hP : HasBlock (h :: W') P ∨ Avoids (h :: W') P) :
    (glue h W').Maps (ridIns (keep (notIn W') S) (keep (notIn W') P)) (ridIns S P) := by
  intro g hg x hx
  have hg' := (ridIns_keep.mp hg).2
  rcases mem_glue hx with ⟨he, hxW⟩ | rfl
  · rw [he] at hg'
    obtain ⟨hInP, hNotS⟩ := hg'
    exact ⟨labels_of_hasBlock (hasBlock_of_mem hP hInP) hxW, fun hxS => by
      obtain ⟨y, hy, hyl⟩ := List.mem_map.mp hxS
      exact avoids_of_not_mem hS hNotS y hy (hyl ▸ hxW)⟩
  · exact hg'

/-- **Block contraction for the reversal + indel distance.**  Let `W = h :: W'`
have distinct labels, and let each of `S`, `P` either avoid the labels of `W` or
contain `W` (or `rv W`) as one block with no other occurrence of its labels.
Then erasing `W'` (so that the block becomes the single gene `h` or `−h`) keeps
exactly the same sequences of operation kinds; in particular the distance does
not change. -/
theorem rid_block_iff {h : SGene} {W' S P : SString} (hn : (labels (h :: W')).Nodup)
    (hS : HasBlock (h :: W') S ∨ Avoids (h :: W') S)
    (hP : HasBlock (h :: W') P ∨ Avoids (h :: W') P) (ks : List Kind) :
    Path (ridIns S P) (ridDel S P) ks S P ↔
      Path (ridIns (keep (notIn W') S) (keep (notIn W') P))
        (ridDel (keep (notIn W') S) (keep (notIn W') P)) ks
        (keep (notIn W') S) (keep (notIn W') P) := by
  refine path_iff_contract (glue h W') (notIn W') (fun _ hp hl => ridIns_keep.mpr ⟨hp, hl⟩)
    (fun _ hp hl => ridDel_keep.mpr ⟨hp, hl⟩) (glue_maps_rid hS hP) ?_
    (glue_keep_fixed hn hS) (glue_keep_fixed hn hP) ks
  rw [ridDel_eq, ridDel_eq]
  exact glue_maps_rid hP hS

/-- …and every solution can be replaced by one with the same kinds of
operations whose strings are all images of the glue substitution, so the block
`W` is never cut (a run is inserted whole; a conserved block is never broken). -/
theorem rid_block_glued {h : SGene} {W' S P : SString} (hn : (labels (h :: W')).Nodup)
    (hS : HasBlock (h :: W') S ∨ Avoids (h :: W') S)
    (hP : HasBlock (h :: W') P ∨ Avoids (h :: W') P) {ks : List Kind}
    (hp : Path (ridIns S P) (ridDel S P) ks S P) :
    PathIn (ridIns S P) (ridDel S P) (fun U => ∃ V, U = (glue h W').app V) ks S P := by
  refine path_glued (glue h W') (notIn W') (fun _ hp hl => ridIns_keep.mpr ⟨hp, hl⟩)
    (fun _ hp hl => ridDel_keep.mpr ⟨hp, hl⟩) (glue_maps_rid hS hP) ?_
    (glue_keep_fixed hn hS) (glue_keep_fixed hn hP) hp
  rw [ridDel_eq, ridDel_eq]
  exact glue_maps_rid hP hS

/-- Substituting maps a path onto substitution images. -/
theorem Path.substGlued (σ : Subst) (mι : σ.Maps ι' ι) (mδ : σ.Maps δ' δ) {ks : List Kind}
    {S T : SString} (h : Path ι' δ' ks S T) :
    PathIn ι δ (fun U => ∃ V, U = σ.app V) ks (σ.app S) (σ.app T) := by
  induction h with
  | nil S => exact .nil ⟨_, rfl⟩
  | cons hs _ ih => exact .cons ⟨_, rfl⟩ (hs.subst σ mι mδ) ih

/-- **Normal form that never cuts a glued block.**  Under the hypotheses of
`rid_block_iff`, every solution with operation kinds `ks` can be replaced by one
with kinds `normalize ks` (insertions, then reversals, then deletions, the same
number of each) all of whose strings are images of the glue substitution. -/
theorem rid_block_normal_glued {h : SGene} {W' S P : SString} (hn : (labels (h :: W')).Nodup)
    (hS : HasBlock (h :: W') S ∨ Avoids (h :: W') S)
    (hP : HasBlock (h :: W') P ∨ Avoids (h :: W') P) {ks : List Kind}
    (hp : Path (ridIns S P) (ridDel S P) ks S P) :
    PathIn (ridIns S P) (ridDel S P) (fun U => ∃ V, U = (glue h W').app V)
      (normalize ks) S P := by
  have hc := normal_form ((rid_block_iff hn hS hP ks).mp hp)
  have mδ : (glue h W').Maps (ridDel (keep (notIn W') S) (keep (notIn W') P))
      (ridDel S P) := by
    rw [ridDel_eq, ridDel_eq]
    exact glue_maps_rid hP hS
  have := hc.substGlued (glue h W') (glue_maps_rid hS hP) mδ
  rwa [glue_keep_fixed hn hS, glue_keep_fixed hn hP] at this

/-- Erasing labels never lengthens a solution: the distance of a restricted
instance is at most the distance of the instance. -/
theorem rid_restrict (p : ℕ → Bool) {ks : List Kind} {S P : SString}
    (h : Path (ridIns S P) (ridDel S P) ks S P) :
    Path (ridIns (keep p S) (keep p P)) (ridDel (keep p S) (keep p P)) ks
      (keep p S) (keep p P) :=
  h.restrict p (fun _ hp hl => ridIns_keep.mpr ⟨hp, hl⟩)
    (fun _ hp hl => ridDel_keep.mpr ⟨hp, hl⟩)

end SString
end GenomeLib

namespace GenomeLib
namespace SString

/-- No label may be inserted or deleted. -/
def NoIndel : ℕ → Prop := fun _ => False

/-- Keep the labels common to `S` and `P`. -/
def commonP (S P : SString) (l : ℕ) : Bool := decide (l ∈ labels S ∧ l ∈ labels P)

/-- Without allowed indel labels, insertions and deletions are empty: only the
reversals remain. -/
theorem Path.onlyRev {ks : List Kind} {S T : SString} (h : Path NoIndel NoIndel ks S T) :
    Path NoIndel NoIndel (List.replicate (ks.count .rev) .rev) S T := by
  induction h with
  | nil S => exact .nil S
  | @cons k ks S T U hs _ ih =>
      cases k
      · obtain ⟨A, Q, C, rfl, rfl, hQ⟩ := hs
        have : Q = [] := List.eq_nil_iff_forall_not_mem.mpr fun g hg => hQ g hg
        subst this
        simpa using ih
      · rw [List.count_cons_self, List.replicate_succ]
        exact .cons hs ih
      · obtain ⟨A, D, C, rfl, rfl, hD⟩ := hs
        have : D = [] := List.eq_nil_iff_forall_not_mem.mpr fun g hg => hD g hg
        subst this
        simpa using ih

/-- **Reversal lower bound.**  Every reversal + indel solution with kinds `ks`
contains at least as many reversals as are needed to sort the common genes:
the restrictions of `S` and `P` to their common labels are joined by
`ks.count .rev` reversals. -/
theorem rid_reversals_common {ks : List Kind} {S P : SString}
    (h : Path (ridIns S P) (ridDel S P) ks S P) :
    Path NoIndel NoIndel (List.replicate (ks.count .rev) .rev)
      (keep (commonP S P) S) (keep (commonP S P) P) := by
  refine (h.restrict (commonP S P) ?_ ?_).onlyRev
  · intro l hp hl
    simp only [commonP, decide_eq_true_eq] at hp
    exact hl.2 hp.1
  · intro l hp hl
    simp only [commonP, decide_eq_true_eq] at hp
    exact hl.2 hp.2

end SString
end GenomeLib
