<!-- SPDX-License-Identifier: BUSL-1.1 -->
# `BrawlerCompositionUImpl.h` — guards

Prohibitions with a tagged site in `Source/OGBrawlerUnreal/BrawlerCompositionUImpl.h`
(og-simulationscheduler-withjolt task 81). Ids are opaque, stable, and retired rather than reused. The
reasoning lives in `BrawlerCompositionUImpl-rationale.md`.

**If this file and the source disagree, the source is authoritative and this file is stale.**

The file has no live guard since og-brawler-bevy task 1: its one guard moved with the alias chain to og-brawler's
`BrawlerComposition-guards.md` G-01 (§R). The header's own rules are compile-time checks and need no entry: Unreal's
instantiation is the composition spelled out as it was before that task (three `static_assert`s, on `Systems`, `SystemsExec`
and `Manager`; rationale §5). Detection before routing is the `firesBefore` `static_assert` in og-brawler's
`BrawlerComposition.h`, and the identity of the session's manager type with the composition's `Manager` is asserted by
og-sim-session's `SessionRuntime::compositionContractsHold` (rationale §3).

---

## §R (moved) — G-01's text as it stood before its retirement

### G-01 (retired) — the composition aliases live inside the struct, and `Simulatables` is their single source of truth

**Tag site:** `BrawlerCompositionUImpl.h`, directly above `using Simulatables = SimulatableList<SimulatableBrawler>;`, first of the alias chain.

**Predecessor.** `OGBrawlerSimulationManager-guards.md` G-18 (*"The simulatable-pack aliases are
CLASS-scoped"*), retired by task 81 when the chain moved here. Its fence, verbatim — the bytes it
occupied in `OGBrawlerSimulationManager.h` before that header's task 11:

<!-- header lines 1032-1035 at b9f6d81 -->
```
// ---- SIMULATABLE-PACK ALIAS CHAIN -------------------------------------
//
// Single source of truth: widen this one alias and every type below inherits it.
// ⛔ CLASS-scoped so these names cannot leak to global scope from an adapter header. §2
```

**The prohibition.** ⛔ Do not hoist the aliases out of `struct BrawlerCompositionUImpl` to file scope,
and do not spell the simulatable pack anywhere but `Simulatables`: every other alias here derives from
it.

**What breaks if the edit is made.**
* **File scope.** The OGSim core lives in the global namespace, and so would the hoisted names:
  `Storage`, `NetSync`, `Manager`, `SystemsExec` and the rest are far more generic than the
  Brawler-prefixed names G-18 protected. `OGBrawlerSimulationManager.h` includes this header, and 12 of
  the module's 29 `.cpp` files include that one directly; task 83's backend host includes this header
  too. Every one of them would see the names at global scope. Only the struct name is meant to reach
  file scope.
* **A second spelling of the pack.** Widen `Simulatables` and the storage, the three peers, the
  integration executor, the systems executor and the manager all follow. An alias that names
  `SimulatableBrawler` itself does not follow, and the composition then disagrees with itself about
  which simulatables exist.

*R0, og-brawler-bevy task 1:* the text above is the entry as it stood; its file-scope paragraph's counts are task 81's and
were not re-taken. The successor states the consequence for og-brawler's header.

---

## §R — Retired ids

⛔ **An id is never reused.** A retired id may be named in prose; it may never again appear as a `⛔G-nn` tag.

### G-01 — RETIRED by og-brawler-bevy task 1 (2026-11-29): moved to og-brawler's `BrawlerComposition-guards.md` G-01

**Was:** *"the composition aliases live inside the struct, and `Simulatables` is their single source of truth"* (the text
above). Its tag sat in `BrawlerCompositionUImpl.h`, directly above `using Simulatables = SimulatableList<SimulatableBrawler>;`.

**Why it retired.** The alias chain moved to og-brawler's `OGBrawler/BrawlerComposition.h` (step (a) of the task moved it with
this file's tag; step (b) made it the class template `BrawlerComposition<EngineTraitsT>` and gave it og-brawler's own guards
file). `BrawlerCompositionUImpl` is `BrawlerComposition<EngineTraits>`, and the prohibition, its consequence and why it is
still a tag are og-brawler's G-01 there.
