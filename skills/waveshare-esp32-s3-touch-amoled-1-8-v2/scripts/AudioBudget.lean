import Std

namespace AudioBudget

/-- Whole-block admission to a bounded PCM queue. Units are bytes. -/
def queued (capacity used incoming : Nat) : Nat :=
  if used ≤ capacity ∧ incoming ≤ capacity - used then used + incoming else used

theorem bounded (capacity used incoming : Nat) (valid : used ≤ capacity) :
    queued capacity used incoming ≤ capacity := by
  unfold queued
  split <;> omega

theorem accepts_fitting (capacity used incoming : Nat)
    (fits : used + incoming ≤ capacity) :
    queued capacity used incoming = used + incoming := by
  unfold queued
  split <;> omega

theorem rejects_overflow (capacity used incoming : Nat)
    (tooLarge : capacity < used + incoming) :
    queued capacity used incoming = used := by
  unfold queued
  split <;> omega

-- Example configuration: mono 16-bit PCM at 16 kHz, in 20 ms blocks.
def pcmBytes := 16000 * 20 / 1000 * 1 * 2
def ringBytes := 12 * pcmBytes
def displayBytes := 2 * 368 * 16 * 2   -- two RGB565 strips, 16 rows each
theorem block_bytes : pcmBytes = 640 := by decide
theorem ring_bytes : ringBytes = 7680 := by decide
theorem live_payload : ringBytes + displayBytes = 31232 := by decide
theorem fits_u32 (capacity used incoming : Nat) (valid : used ≤ capacity)
    (word : capacity ≤ 4294967295) : queued capacity used incoming ≤ 4294967295 :=
  Nat.le_trans (bounded _ _ _ valid) word

end AudioBudget

def main : IO Unit := do
  let maxWord : Nat := 4294967295
  for cap in [0, 1, 640, AudioBudget.ringBytes, maxWord] do
    for used in [0, 1, cap / 2, cap - 1, cap, min maxWord (cap + 1), maxWord] do
      for incoming in [0, 1, 640, cap - used, min maxWord (cap - used + 1), maxWord] do
        IO.println s!"{cap} {used} {incoming} {AudioBudget.queued cap used incoming}"
