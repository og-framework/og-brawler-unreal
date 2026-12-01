<!-- SPDX-License-Identifier: MPL-2.0 -->
# Configurability lint (R-P1)

`configurability_lint.ps1` is the structural enforcement of the **configurability
rule** — Synthesis Addendum Correction 5, captured as risk **R-P1** and specified
in `OGBrawlerNetworkModelResearch/arch/risks_and_plan.md §6.1`.

> **The rule:** every tunable value named in the synthesis lives as a field in
> `TimeConfig` and is read from there at runtime. It must **not** be re-declared as
> a magic literal anywhere else — a second source of truth is how defaults silently
> drift apart.

This lint is one of three R-P1 mitigation arms:

| Arm | What it catches | Where |
|---|---|---|
| **This lint** (structural) | A config field re-declared with its magic literal outside its `TimeConfig` home | `tools/lint/configurability_lint.ps1` |
| **Default-drift gate** (runtime) | A `TimeConfig` default silently changed | `TimeConfigDefaultsTest.cpp` (Task 6) |
| **Quarterly audit** (procedural) | New fields added without lint coverage | risks_and_plan §6.3 |

The lint guards against literals leaking *out* of `TimeConfig`; the gate guards
against the defaults *inside* `TimeConfig` silently changing. Both are required.

## Running locally

Requires **PowerShell 7+** (`pwsh`).

```pwsh
pwsh tools/lint/configurability_lint.ps1
```

Options:

| Parameter    | Default                     | Purpose                                  |
| ------------ | --------------------------- | ---------------------------------------- |
| `-RepoRoot`  | two levels above the script | Repo root to resolve scan paths against. |
| `-ScanRoots` | `Plugins`, `Source`         | Top-level dirs to scan (relative).       |

Exit codes: **0** = clean · **1** = one or more violations · **2** = usage/IO error.

On a hit the output is one line per violation, machine-greppable:

```
<file>:<line>: <message> (Synthesis Addendum Correction 5 binding rule)
```

## What it scans

- File types: `*.h`, `*.cpp` under each `ScanRoot`.
- Excluded paths: `Binaries/`, `Intermediate/`, `ThirdParty/`, `glm/`, `.git/`,
  `.vs/`, and any `build*` directory (covers `extern/*/build*` and CMake `build/`
  trees). Task 5 names `Binaries / Intermediate / extern/*/build* / glm`; `ThirdParty/`
  (vendored Jolt) is excluded on the same "vendored code" rationale as `glm`.
- Before matching, each line is **stripped** of `//` and `/* */` comments (including
  multi-line) and `"string"` / `'char'` literals, so documentation that says
  `"100 Hz"` or a log string containing `=15` is never flagged — only *code* matches.

## Design decision — "field-anchored" matching

> Decided 2026-06-20 in discussion between the implementer and the user (project
> owner), who approved the field-anchored design over the alternatives below.

A **violation** is a config *field name* used as a **non-member lvalue** assigned its
magic literal:

```cpp
int32_t rollbackWindowTicks = 12;   // FLAGGED — a second source of truth
redundancyDepthTicks        = 5;    // FLAGGED
```

Legitimate **uses** of the config are *not* flagged, because they assign through a
member access on a `TimeConfig` instance (a negative lookbehind for `.` / `->`
excludes them):

```cpp
cfg.tickFrequency          = 60.0;  // OK — configuring an instance (e.g. a test fixture)
config.rollbackWindowTicks = clamp; // OK
if (drift <= m_config.hardResyncThresholdTicks) ...  // OK
```

This is why the lint needs almost no allow-list: every legitimate runtime/test
assignment to a `TimeConfig` value already goes through `.`/`->`, so it is excluded
generically rather than file by file.

### Known limitation (intentional)

A **keyword-free** magic number is **not** flagged:

```cpp
if (depth > 12) { ... }   // NOT flagged
int32 dummy = 12;         // NOT flagged
```

This is a deliberate trade-off, not an oversight. The R-P1 failure mode most worth
catching *is* the keyword-free literal — but a bare-value lint **cannot run clean on
this tree**. The guarded magic numbers (`12, 20, 60, 100, 5, 3`) appear constantly in
unrelated code: `LatSegs = 12`, `MaxWalkSpeed = 100.f`, `NetUpdateFrequency = 100.0f`,
`StateBufferSize = 60`, dozens of Jolt geometry `= 3`, and so on. A bare-value matcher
produces ~120 false positives on an unmodified checkout, making the "runs clean on
HEAD" criterion impossible. The keyword-free case is instead covered by **code review**
and the **default-drift gate**.

### Alternatives considered (and rejected)

| Option | Why not |
|---|---|
| **Bare-value match** (flag any `= 12` / `= 60` …) | ~120 false positives on clean HEAD; unusable. |
| **Scoped bare-value + allowlist** (netcode dirs only, allowlist legit lines) | Still flags `LatSegs = 12`, `MaxWalkSpeed = 100`; needs a fragile line-level allowlist of *non-config* code that breaks on every unrelated edit. |
| **Hybrid** (field-anchored + scoped bare-value pass) | Best coverage but carries the allowlist-maintenance burden of the scoped pass; deferred unless a real keyword-free regression appears. |

> Note: Task 5's acceptance criterion gives `int32 dummy = 12;` as an example that
> "must fail". Taken literally that requires bare-value matching, which contradicts
> the "runs clean on HEAD" criterion given this codebase. The field-anchored design
> honours the *intent* (a config value re-declared outside `TimeConfig` fails) while
> staying usable; the literal `dummy = 12` example is consciously out of scope.

## BLACKLIST schema — and the contract

The blacklist is the `$Blacklist` array near the top of the script, **one entry per
guarded `TimeConfig` field**:

```pwsh
@{
    Field   = 'rollbackWindowTicks'                              # the field this guards
    Pattern = '(?<![\w.>])rollbackWindowTicks\s*=\s*12\b'       # field-anchored regex
    Allowed = @('TimeConfig.h', 'TimeConfigDefaultsTest.cpp')   # legitimate homes (leaf names)
    Message = 'rollbackWindowTicks default (12) must live only in TimeConfig; ... (R-P1)'
}
```

| Key       | Meaning                                                                  |
| --------- | ----------------------------------------------------------------------- |
| `Field`   | The `TimeConfig` field guarded (for humans + diagnostics).              |
| `Pattern` | .NET regex vs each stripped line. `(?<![\w.>])` excludes member access. |
| `Allowed` | File **leaf names** where the declaration is legitimate. Empty => flagged everywhere. |
| `Message` | Printed on a hit. Names the field and references `R-P1`.                |

### Current entries

| Field                      | Value(s) caught | Allowed homes |
| -------------------------- | --------------- | ------------- |
| `rollbackWindowTicks`      | `12`            | `TimeConfig.h`, `TimeConfigDefaultsTest.cpp` |
| `rollbackWindowHardCap`    | `20`            | `TimeConfig.h`, `TimeConfigDefaultsTest.cpp` |
| `redundancyDepthTicks`     | `3` / `5`       | `TimeConfig.h`, `TimeConfigDefaultsTest.cpp`, `SimNetClientSendAtCaptureTest.cpp` (its `sendConfig()` parameter default, a test input) |
| `tickFrequency`            | `60` / `100`    | `TimeConfig.h`, `NetworkTimeEstimator.cpp` |
| `hardResyncThresholdTicks` | `15` (old default — must not reappear; current is `21`) | *(none)* |

> The `hardResyncThresholdTicks` entry has an **empty** `Allowed` list on purpose, so
> a revert of the `15 → 21` bump (R-D3) is caught even inside `TimeConfig.h`. Test
> fixtures that set `cfg.hardResyncThresholdTicks = 15` are member-access and excluded.

### The contract (READ THIS before changing TimeConfig)

> **Every PR that adds, removes, or renames a `TimeConfig` field MUST update the
> `$Blacklist` in `configurability_lint.ps1` in the same change** — alongside the
> matching assertion in `TimeConfigDefaultsTest.cpp`.

This mirrors risks_and_plan §6.4: every later stage's deliverables must include
*"All new constants are `TimeConfig` fields, not hardcoded literals; lint + Catch2
default-drift updated."*

### Stage-specific extension points

- **Task 14 (Stage 2 100→60 Hz audit)** — if the audit finds the async-physics tick
  setup hard-codes an Hz literal in a file, add that file to the `tickFrequency`
  entry's `Allowed` list (the member-access derive site
  `config.tickFrequency = 1.0/GetAsyncDeltaTime()` is already auto-excluded).
- **Task 15 (flip default 5→3)** — no lint change needed; both `3` and `5` are
  already covered by the `redundancyDepthTicks` entry.

### The knob table arm (og-session-runtime task 35)

og-simulation's `OGSimulation/Config/KnobTable.h` describes a knob as a row
(`KnobRow<Owner, Value>{ .intake = { .section, .key, .role }, .tag, .name, .clamp,
.apply, .stored }`; `KnobTable-rationale.md`). The lint reads every row in the scanned
tree, comments stripped and strings kept, and fails when:

| check | fails when |
|---|---|
| clamp | a row has no `.clamp`, or `.clamp = nullptr` |
| key | a row's key is not found: neither an inline `.intake = { .key = "…" }` nor a `KnobIntake<…> <name>{ .key = "…" }` in the same file that `.intake = <name>` names |
| second intake | a key that has a row is also read as a literal, `readInt/readDouble/readString("<key>")`, anywhere in the scanned tree |
| braces | a row's braces do not close (the lint cannot read it) |

The keys come from the rows, so the lint checks only the keys that have one; the
session's hand-written intake (og-sim-session `SessionKnobs.h`) reads the others.
The compiler also refuses a row without a clamp (`KnobTable-rationale.md` §4); this
arm names the key before a build does.

The output gains one summary line before the result, and each problem prints as
`<file>:<line>: <message>`:

```
Configurability lint: knob table: 7 row(s), 7 key(s): DummyKnobTicks, OtherKnobTicks, RecentreSettleSamples, …
Configurability lint: clean (755 files scanned)
```

The Pester spec `tools/lint/tests/configurability_lint.Tests.ps1` runs each check on
a fixture tree with one poison per case, and counts every kind of problem so a poison
that fires a second check fails; the red case is a row without a clamp. It also keeps
the blacklist arm's `commonLeadTicks = 3.65` entry firing (og-time-dilation task 14
changed it) and quiet in `ClockDilationController.h`, its home:

```pwsh
pwsh -NoProfile -Command "Invoke-Pester tools/lint/tests/configurability_lint.Tests.ps1 -Output Detailed"
```

## CI integration

Both lints in this directory — R-P1 configurability and R-UE1 visualization
isolation (see next section) — are wired into a **single CI step**, `Lint (R-P1
configurability + R-UE1 visualization isolation)`, placed **before** the build:
neither needs submodules fetched or a compiler, just the source tree.

```yaml
      - name: Lint (R-P1 configurability + R-UE1 visualization isolation)
        shell: pwsh
        run: |
          $failed = 0
          pwsh tools/lint/configurability_lint.ps1
          if ($LASTEXITCODE -ne 0) { $failed = 1 }
          pwsh tools/lint/visualization_hitbox_isolation.ps1
          if ($LASTEXITCODE -ne 0) { $failed = 1 }
          exit $failed
```

> The `$failed` accumulator is load-bearing. A bare two-line `run:` block exits with
> the status of the **last** command, so a configurability failure followed by a
> clean visualization run would pass the step silently. Both lints always run (so
> one report shows every violation), and the step fails if either did.

`windows-latest` ships PowerShell 7 (`pwsh`) by default. On a Linux runner, install
PowerShell first or run via the `mcr.microsoft.com/powershell` container. The step
fails the job on exit code `1`, surfacing the offending `file:line` in the CI log.

> ⚠ **CI is currently PARKED.** `.github/workflows/standalone-tests.yml` is renamed
> `.disabled` because the default `GITHUB_TOKEN` cannot fetch the private sibling
> submodules (see that file's header). The step above **is already present in the
> parked workflow** and becomes live the moment the file is renamed back — but until
> then both lints run **manually** / as a local pre-commit step. Run them before any
> PR touching `TimeConfig`, its consumers, or a visualization component.

---

# Visualization/hitbox isolation lint (R-UE1)

`visualization_hitbox_isolation.ps1` is the Stage 5 / D5.5 automated arm of risk
**R-UE1** — *"presentation-only invariant" code-discipline leak into hitbox
calculation* (`risks_and_plan.md` R-UE1; proposal §7.4).

> **The rule:** visualization code never contributes to hitbox math. Hit resolution
> runs against server-authoritative sim state on the server only.

```pwsh
pwsh tools/lint/visualization_hitbox_isolation.ps1
```

It globs `*Visualization*`, `*UEHUD*`, `*Presentation*`, `VizDrawList*`, `VizPalette*` and
`HumanoidTessellation*` (`.h|.cpp`) under **two** roots —
`Plugins/OGBrawler/Source/OGBrawler/og-brawler/OGBrawler/` and
`Source/OGBrawlerUnreal/` — plus every `.h|.cpp` under og-brawler's `OGBrawler/Presentation/`
folder, whatever its name (`-PresentationFolder`, og-brawler-bevy task 33) — and fails on any
`#include` of a hitbox-**resolution** header. Neither root isolates its visualization units in a
`Visualization/` directory, so a filename pattern is the available handle there; `*UEHUD*` is there
because the UE half's only screen-space drawing surface does not carry `Visualization` in its
name, and the last four globs (og-brawler-bevy task 33) match presentation file names (a glob
matches a file's name, never its folder). 36 files today (task 34 added og-brawler's
`Presentation/HumanoidTessellation.h` and `Presentation/BrawlerModel.h`, task 35 its `Presentation/VizDrawList.h` and
`Presentation/BrawlerPresentation.h`), all printed on every run.

> ⚠ **The UE root was added on 2026-08-25.** Before that the lint scanned the
> og-brawler core alone, so a green run said nothing about any UE-side visualization
> unit even when the unit's own name matched the glob. Every configured root must now
> exist **and match at least one file**; a root that matches nothing is exit 2, not a
> quiet pass.

All three parameters (`-VisualizationRoot`, `-FilePattern`, `-PresentationFolder`) are arrays.
`pwsh -File` cannot pass several values: use
`pwsh -Command "& ./tools/lint/visualization_hitbox_isolation.ps1 -VisualizationRoot A,B"`
for several roots; a single root over a scratch tree works under `-File` as before.

Like R-P1, this is one of three mitigation arms, and the lint is the weakest:

| Arm | What it catches | Where |
|---|---|---|
| **`const&` signature** (structural) | Direct mutation of sim state from `visualize(...)` | the type system, at compile time |
| **This lint** (structural) | A visualization TU including the hit resolver | `tools/lint/visualization_hitbox_isolation.ps1` |
| **Review checklist** (procedural) | Side channels — statics, singletons, injected functors | `VISUALIZATION_DISCIPLINE.md` §3 |

The lint sees **direct** `#include` lines only — a transitive include is invisible to
leaf matching by construction — so **a green run is not proof the invariant holds**. The full invariant, the For Honor precedent, the permitted-vs-forbidden
boundary, and the review checklist live in
`Plugins/OGBrawler/Source/OGBrawler/og-brawler/OGBrawler/VISUALIZATION_DISCIPLINE.md`.

**Contract, two halves.** A new header that **resolves** hits gets a blacklist entry in
the same change; a new header that merely **declares** sim state types does not —
visualization reading post-sim state through a `const&` is the design, not an
exception. And a new presentation translation unit is covered **iff its filename
matches a glob**: name it `*Visualization*`, or add its glob in the same change.

---

# Doc-anchor lint (M1)

`doc_anchor_lint.ps1` resolves every machine-checkable claim a **docs tier**
makes about the tree, and reports the ones that do not resolve.

> **The rule:** a document that names a file, a `Class::member`, an `m_member` or
> an identifier is **asserting that thing exists**. Every such assertion must
> resolve against the tree, or be **declared** as an intentional exception with a
> reason.

Ruled in at gate **G2** of the `og-source-doc-extraction` initiative (2026-08-21),
as mechanism **M1**. It exists because the six recorded staleness defects in
`og-netcode-v2-input-relay` were all **broken joins**: one fact asserted in two
places, where the edit that broke it touched one place and could not see the other.

## Running locally

Requires **PowerShell 7+** (`pwsh`).

```pwsh
pwsh tools/lint/doc_anchor_lint.ps1
```

With no arguments it lints **every docs tier** against `Plugins`, `Source`,
`Config`, `docs` and `tools`.

### There is more than one tier, and that is a licence fact

| tier | licence | travels with |
|---|---|---|
| `Plugins/OGSimulation/…/OGSimulation/docs` | MPL-2.0 | the `og-simulation` submodule |
| `Plugins/OGSimulation/…/og-tickdriver/OGTickDriver/docs` | MPL-2.0 | the `og-simulation` submodule (og-tickdriver is a folder in it) |
| `Source/OGBrawlerUnreal/docs` | BUSL-1.1 | this repository |
| `Plugins/OGSimulation/…/OGSimulationUnreal/docs` | MPL-2.0 | the `og-simulation-ue` plugin submodule |
| `Plugins/OGSimulation/…/OGSimulationJolt/docs` | MPL-2.0 | the `og-simulation-jolt` submodule |
| `Plugins/OGSimulation/…/OGSimulationJoltUnreal/docs` | MPL-2.0 | the `og-simulation-ue` plugin submodule |
| `Plugins/OGSimulation/…/og-net/OGNet/docs` | MPL-2.0 | the `og-net` submodule |
| `Plugins/OGSimulation/…/OGNetUnreal/docs` | MPL-2.0 | the `og-simulation-ue` plugin submodule |
| `Plugins/OGSimulation/…/og-sim-net/OGSimNet/docs` | MPL-2.0 | the `og-sim-session` submodule (og-sim-net is a folder in it) |
| `Plugins/OGSimulation/…/og-sim-session/OGSimSession/docs` | MPL-2.0 | the `og-sim-session` submodule (og-sim-session is a folder in it) |

Decision **D9** (2026-08-23) ruled the second tier in: `OGBrawlerUnreal`
documentation cannot live in the MPL-2.0 tier, because that tier ships with a
different repository under a different licence.

> **Why they are both in the DEFAULT and not left to the caller.** A tier nobody
> names on the command line is not reported as unlinted — it is never opened, and
> the run still prints `RESULT: CLEAN` and exits 0. Silence that reads as success
> is this project's signature defect. So every defaulted run prints one
> `present` / `EMPTY` / `ABSENT` line per tier before the counts, and a run where
> **no** tier holds a document is exit 2, not a clean zero.

| Parameter             | Default                          | Purpose |
| --------------------- | -------------------------------- | ------- |
| `-DocPaths`           | every `.md` in every tier below  | Documents to lint. |
| `-DefaultDocDirs`     | the two tiers above              | Tiers discovered when `-DocPaths` is absent; each one's state is printed. |
| `-ScanRoots`          | `Plugins Source Config docs tools` | Where files and symbols are resolved. |
| `-RepoRoot`           | two levels above the script      | Root the relative paths resolve against. |
| `-PathAlias`          | `<core>` → core headers, `<brawler>` → `Source/OGBrawlerUnreal/` | Prefix aliases used inside anchors. |
| `-ExternalNamespaces` | `std Chaos FMath UE TArray …`    | Qualified roots skipped **and enumerated**. |
| `-NoBareIdentifiers`  | off                              | Turns off the identifier/type/snippet rules. |
| `-RustStrict`         | off                              | On a tree with `.rs` files: also the Rust shapes other languages share — see "The Rust arm". |
| `-NoCommentStrip`     | off                              | **Negative control only** — see below. |

Exit codes: **0** = clean · **1** = an unresolved anchor or an unused escape ·
**2** = usage/IO error.

## The anchor grammar

| shape | example | resolves when |
|---|---|---|
| FILE | `` `Network/RemoteInputCache.h` `` | a file whose path suffix matches exists under a scan root |
| FILE:LINE | `` `ResimGatePolicy.h:86` `` | …and the line (or `86-92` range) is inside it |
| PAIR | `` `File.h` :: `symbol` ``, or two adjacent table cells | the symbol occurs in **that** file, on a non-comment line |
| QSYM | `` `StateCorrectionCache::pushPredictionTick` `` | a file declares that type and carries the member in code |
| CASE | `` `Panel.OneFactorScalesBothTheGeometryAndTheText` ``, `` `OGBrawler.InputHistoryDisplay` `` | the exact name appears **inside double quotes** in non-comment code — see below |
| MEMBER | `` `m_pendingResimAnchorTick` `` | it occurs in non-comment code somewhere |
| IDENT / TYPE | `` `collectInputAll` ``, `` `ResimSweepDiagnostics` `` | same, for lowerCamelCase and PascalCase tokens |
| SNIPPET | `` `if (!withinDepth) { ++x; }` `` | every identifier inside the fragment resolves |
| RUST PATH | `` `Chunk::cut_from` ``, `` `layout::TerrainLayout` `` | a `.rs` file **declares** that path (Rust trees only — see below) |

Everything else inside backticks is **counted and printed as UNCHECKED**. That
number is part of the output on every run, clean or not: a lint that hides what it
could not parse is the failure this project keeps repeating, and "clean" must never
be readable as "verified".

## The Rust arm (`.rs`)

Added by og-brawler-bevy task 71: before it, no Rust name could resolve, so a doc about
Rust code carried `lint-anchor-ignore` blocks, which hid its real anchors too.

**It is on only when a scan root holds a `.rs` file** (outside the excluded folders,
which now include cargo's `target`). Every run prints one line about it:
`rust files indexed : 0 (Rust arm off: …)` on a tree without Rust, which then lints
exactly as before — og-brawler-unreal's counts were equal line for line, A/B on one
snapshot (2026-11-30). A `.rs` file's `build*` exclusion reads its folders only, so a
crate's `build.rs` is indexed.

On a Rust tree:

- `.rs` files are lexed as Rust: line, doc and **nested** block comments are removed,
  and a `//` or `{` inside a string or char literal is not code structure. String
  literals stay in the symbol text, as for every other language.
- Their code joins the symbol text of every arm, so a PascalCase TYPE such as
  `` `TerrainProvider` `` resolves against it.
- **QSYM gains the RUST PATH check.** The lint records every item's full path — the
  crate name (`Cargo.toml`'s `name`, `-` read as `_`), the file's module folders and stem
  (no `src`, no final `lib`/`main`/`mod`), any inline `mod`, the item — and a token
  resolves when it is a `::` suffix of one: `` `Chunk::cut_from` ``,
  `` `chunk::Chunk::cut_from` ``, `` `og_terrain::chunk::Chunk::cut_from` ``. Items:
  `fn struct enum union trait const static type mod macro_rules!`; the `fn`/`const`/`type`
  items of a trait, and of an `impl` block under its self type (`impl Trait for X` puts
  them on `X`); enum variants; named struct fields. A leading `crate::` is dropped.
- QSYM's C++ declaration test (a `class X` line plus any mention of the member) skips
  `.rs` files: Rust has the path check, which asks for the member's own declaration.

`-RustStrict` adds the shapes Rust shares with other languages, so they are opt-in: `.rs`
as a FILE and PAIR extension; snake_case and SCREAMING_SNAKE names with at least one `_`
(they must occur in non-comment code, or be an indexed crate's name); `name!` (a
`macro_rules!` name); and both snake shapes inside a SNIPPET. Measured on og-brawler-bevy
(2026-11-30): its build documents name CMake variables (`CMAKE_ARCHIVE_OUTPUT_DIRECTORY`),
CMake commands (`add_compile_options`), environment variables, `println!` and a file a
later task generates in exactly those shapes — 16 hits, none of them a Rust name.

Not indexed: items a macro generates, re-exports (`pub use`), and anything declared
inside a function body. Cite an item under its declaring path.

Read loosely: a string literal is code, as for every language, so `"Chunk::gone"` in a
`.rs` string passes QSYM's literal `A::B` check. Three impl headers (none in
og-brawler-bevy on 2026-11-30): a braced const-generic argument (`impl Arr<{ 3 }>`)
ends the header, so that block's items are not recorded; `impl Tr for for<'a> fn(&'a u8)`
records its items under `for`; and `impl Tr for (A, B)` records them under `A`.

## Dotted registered names — Catch2 case names and console variables

A test-case name and a console variable are **not identifiers**. They exist only as
string literals, so every symbol rule above is structurally blind to them, and until
2026-08-27 a document citing one was **counted as UNCHECKED while the run reported
CLEAN**. That mattered here more than anywhere: this repository's rationale documents
cite case names as their *evidence*, so the sentence "a test pins this" was the one
claim the lint could not check.

The CASE arm closes it. A token resolves when **every segment is PascalCase** and the
**exact name, double quotes included**, occurs in non-comment code:

```
`Panel.OneFactorScalesBothTheGeometryAndTheTextAndTheyCannotDriftApart`
    -> TEST_CASE("Panel.OneFactorScalesBothTheGeometryAndTheTextAndTheyCannotDriftApart", ...)
`OGBrawler.InputHistoryDisplay`
    -> TEXT("OGBrawler.InputHistoryDisplay") in the FAutoConsoleVariableRef registration
```

Three properties are deliberate:

- **The quotes are required.** A bare substring search would pass a citation of
  `Panel.EveryArrowIsTheScreenImageOfTheAngle` against a test actually named
  `…OfTheAngleTheMatcherTested` — and appending words is the most common rename.
- **Comment stripping applies.** A deleted test whose name survives in a HISTORY
  comment does not certify the citation, the same discipline the symbol rules use.
- **A lowercase segment is not a name.** `storage.add`, `decision.landed` and
  `m_reconciliation.wipeAllForResync` are member access written out in prose. They
  stay UNCHECKED, because their owning expression is not something the tree declares.
  Widening the arm to swallow them would make it fire on ordinary prose.

FILE is tried first, so `` `src/CaseNames.cpp` `` is still a path anchor, not a name.
A name that is *supposed* not to resolve takes a `lint-external-ref` declaration like
any other anchor.

## Comment-stripping is load-bearing

Symbol resolution runs against source text with `//`, `/* */` and (in `.ini`) `;`
comments removed — the same discipline as `configurability_lint.ps1`.

Measured, not assumed: `SimulationNetSync::collectInputAll` is a **dead owner** —
the method moved to `SimulationInputResolution` — yet `SimulationNetSync.h` still
mentions `collectInputAll` four times, **all four in comments**. Without the strip,
that anchor resolves and the lint silently passes the single defect the initiative
most wants caught. `-NoCommentStrip` exists **only** to demonstrate that false
negative; the Pester spec pins it.

## Escapes — a lint reads names, not sentences

A document that says *"`m_isResimulated` was retired at item 45"* is correct
**precisely because** the name does not resolve. Three markers declare that:

```markdown
<!-- lint-external-ref: TOKEN -- reason -->            (document-scoped, one token)
<!-- lint-anchor-ignore: reason -->                    (the line it appears on)
<!-- lint-anchor-ignore-begin: reason --> … <!-- lint-anchor-ignore-end -->
```

**Every escape is enumerated with its reason in the output**, and **an escape that
suppresses nothing is itself a violation** — a pattern matching nothing passes every
check, and a stale exemption must not rot quietly. The escape is an attack surface
by construction (a lazy author can silence a real hit with it), which is why the
reasons are printed rather than merely honoured.

**Contract:** a doc that gains an intentionally unresolvable reference gains its
declaration in the same change, and the reason says *why* it cannot resolve.

## Known limitations (intentional)

- **It checks that a name EXISTS; it never checks that a sentence is TRUE.** A
  resolvable anchor on a false claim passes. Live instance on 2026-08-21:
  `SimulationManager.h:26-37`, every symbol resolving, the sentence wrong.
- It cannot see an **omission**, a doc **contradicting itself**, or a move that
  silently **edited** what it copied.
- **String literals are not stripped**, only comments — a symbol surviving only
  inside a log format string resolves.
- A `file:NNN` anchor is checked for **range, not content**: `:371` proves the file
  has 371 lines, not that line 371 still says what the doc claims.
- **A dotted name with a lowercase segment stays UNCHECKED.** `storage.add`,
  `decision.landed`, `m_reconciliation.findInputCache` — 25 distinct such tokens are
  live in the two tiers today. Naming a method through its owner is therefore *not*
  a checked claim; cite the method on its own, or as `Owner::method`, to get one.
- **The FILE arm's extension set is `h hpp cpp ini cs md yml disabled`.** A backticked
  `` `doc_anchor_lint.ps1` `` or `` `CMakeLists.txt` `` matches no arm and is UNCHECKED,
  so a renamed script or build file in a doc is not caught. Both of this directory's
  own lint scripts are cited that way today.
- **`.rs` joins the FILE extensions only under `-RustStrict`**, and `Cargo.toml` never
  does: without the switch a backticked `.rs` path is UNCHECKED.

## Tests

`tools/lint/tests/doc_anchor_lint.Tests.ps1` (Pester 5, pattern per
`tools/og-tools/tests/*.Tests.ps1`). Every context pairs a must-be-silent case with
a must-fire case over the same fixture, so the lint's ability to fail is a test
rather than a claim. The known-bad fixture seeds four real historical defects.
The Rust arm's Context adds a small crate (`src/rcrate`) to its own fixtures only, so
every other Context still runs on a tree without `.rs` files.

```pwsh
pwsh -NoProfile -Command "Invoke-Pester tools/lint/tests -Output Detailed"
```

---

# Palette-legend lint

`palette_legend_lint.ps1` checks that
`docs/InputHistoryDisplay-rationale.md` §7.11's colour-legend tables agree with the
`switch` arms that actually bind a lane colour to its meaning —
`provenanceCellStyleOf`, `machineCellStyleOf` and `delayVerdictStyleOf` in
`BrawlerInputHistoryVisualizationBars.h`.

> **The rule:** those three switches are the ONLY place a name is bound to an RGB
> triple. Nothing else in the tree maps a colour on the frame-meter bars to what it
> means, so §7.11's tables are the human-readable copy of that binding — and a
> hand-typed copy of tuned colour values goes stale silently the first time anyone
> retunes a hue.

```pwsh
pwsh tools/lint/palette_legend_lint.ps1
```

It fails on: an enumerator with a switch arm but no table row; a table row naming an
enumerator no switch has an arm for; an RGB mismatch; a `LaneCellFill` mismatch (a
hole documented as a colour, or a colour documented as a hole); and — new — a mismatch
between a row's `On screen (sRGB hex)` cell and the hex re-derived from that same row's
own RGB floats. Each of the three enumerator tables' row COUNT is checked against that
enumerator's own count constant — `kRowProvenanceSummaryCount`, `kMachineStateCellCount`,
`kInputDelayVerdictCount`, read from their declaring headers, never a literal — so an
enumerator added without a table row fails the same way the existing palette
distinctness sweeps in the Catch2 suite do. A fourth table covers `kLaneElisionColor`
and `kUnnamedLaneColor`, the two colours drawn on the bars that belong to no enumerator
at all; they are checked by value (RGB and hex) but deliberately not counted against
any of the three constants.

**The `On screen (sRGB hex)` column and the `-EmitHex` mode.** §7.11's RGB floats are
LINEAR, not what the screen shows — `meterCellColor` builds an `FLinearColor` straight
from them and lets Unreal gamma-encode it for display, so reading a float as an sRGB
byte gives a materially wrong, always-darker colour. The hex column is the byte value
that actually renders, computed per channel by `s = 12.92·L` when `L ≤ 0.0031308`, else
`s = 1.055·L^(1/2.4) − 0.055`, then `round(s × 255)` clamped to `0..255`. Run

```pwsh
pwsh tools/lint/palette_legend_lint.ps1 -EmitHex
```

to print the GENERATED hex for every switch arm and non-enumerator colour, computed
from `-BarsHeaderPath`'s own floats — this is the source a human pastes the column
FROM; it reads only the header, never the doc, and checks nothing. The ordinary
(non-`-EmitHex`) run then independently re-derives the same hex from the same floats
and compares it against what the doc has written down. Both paths call the SAME
`ConvertTo-SRGB8` / `ConvertTo-SRGBHex` functions — there is exactly one implementation
of the conversion, so it cannot drift from itself. Rounding is round-half-AWAY-FROM-ZERO
(`floor(x + 0.5)`), pinned explicitly because PowerShell's `[math]::Round` defaults to
banker's rounding (half-to-even) instead.

| Parameter          | Default                                                  | Purpose |
| ------------------- | --------------------------------------------------------- | ------- |
| `-RepoRoot`         | two levels above the script                                | Root relative paths resolve against. |
| `-BarsHeaderPath`   | `BrawlerInputHistoryVisualizationBars.h`                    | The header carrying the three switches and the two non-enumerator colours. |
| `-CoreHeaderPath`   | `BrawlerInputHistoryVisualization.h`                        | Declares `kRowProvenanceSummaryCount`. |
| `-LanesHeaderPath`  | `BrawlerInputHistoryVisualizationLanes.h`                   | Declares `kMachineStateCellCount` and `kInputDelayVerdictCount`. |
| `-DocPath`          | `Source/OGBrawlerUnreal/docs/InputHistoryDisplay-rationale.md` | The doc carrying §7.11's four tables. |
| `-EmitHex`          | off                                                        | Prints the generated hex table from the header and exits 0; never opens `-DocPath`'s content. |

Every path is an ordinary parameter (relative paths resolve against `-RepoRoot`; an
absolute path is used as-is), which is what lets a RED probe point the lint at a
SCRATCH COPY without ever seeding a defect in place on a shipped file.

**What this lint does NOT check.** It can verify that a name, an RGB triple, the
derived sRGB hex and a fill kind agree between the header and §7.11. It **cannot**
verify that a row's MEANING sentence, or its plain-English `Colour` word, are true —
both are prose, and nothing here reads either of them. A clean run is not a claim that
any description or colour name in §7.11 is accurate, only that the names, RGB values,
hex and fill kinds it can parse agree with the shipped header. §7.11 states this
plainly too, so a green lint is never read as blessing more than it establishes.

Exit codes: **0** = clean (or, with `-EmitHex`, the generated table printed) · **1** =
at least one mismatch · **2** = usage/IO error (a configured path does not exist, or a
table the lint needs is missing from the doc entirely — never a silent zero).

## Tests

`tools/lint/tests/palette_legend_lint.Tests.ps1` (Pester 5, same shape as
`doc_anchor_lint.Tests.ps1`): a clean fixture pair (a small header + a matching §7.11
fixture, both carrying the hex and Colour columns) alongside the RED mutations this
lint's acceptance criteria name — a perturbed RGB channel, a deleted table row, a table
row naming no arm, the `NoVerdict` hole documented as a colour, a perturbed hex digit,
a deleted hex column, and a linear float changed without regenerating its hex (the
drift case the hex arm exists for) — plus two usage-error cases, an `-EmitHex` output
check, and a round-trip test proving the emitter and the checker call the same
conversion function. Fixtures only; never a shipped file.

```pwsh
pwsh -NoProfile -Command "Invoke-Pester tools/lint/tests/palette_legend_lint.Tests.ps1 -Output Detailed"
```

---

# Sim trigonometry lint (`sim_trig_lint.ps1`)

`sim_trig_lint.ps1` checks that the engine-free simulation trees (og-simulation, og-simulation-jolt's own sources,
og-sim-net, og-sim-session, og-brawler) call no libm trigonometry, so every platform computes the same angles and
rotations (og-input-latency task 22). The sim uses og-simulation's `simTrig` (`SimTrig.h`) instead. The script's header
lists what it flags and the presentation-only files it allows. Implementers and reviewers run it with the other lints.

```pwsh
pwsh -NoProfile -File tools/lint/sim_trig_lint.ps1
pwsh -NoProfile -Command "Invoke-Pester tools/lint/tests/sim_trig_lint.Tests.ps1 -Output Detailed"
```

---

# Module tier lint

`module_tier_lint.ps1` makes the dependency direction between the libraries a gate (og-session-runtime task 19). Each
library sits on a tier; a file may include headers of its own tier or lower, never higher, and never of a library its
row forbids. The engine-free libraries include no engine header. Every source root of the game is classified. Two
report arms make the coupling visible without failing on it: headers a library keeps only for the layers above it, and
classes whose private members other classes name.

```pwsh
pwsh -NoProfile -File tools/lint/module_tier_lint.ps1
pwsh -NoProfile -File tools/lint/module_tier_lint.ps1 -RepoRoot Plugins/OGSimulation -AllowAbsent OGBrawler,DVolume,ProceduralMountainSide,OGBrawlerUnreal
pwsh -NoProfile -Command "Invoke-Pester tools/lint/tests/module_tier_lint.Tests.ps1 -Output Detailed"
```

A run over the game takes about 5 s. Reviewers run it with the other lints.

## The table: `module_tiers.psd1`

The table is keyed by **library**, not by path, so the same file works from the game, from the plugin repository
alone, from a CMake runner tree or from a Godot tree. Every root is a **glob resolved under `-RepoRoot`**: `**` is any
number of directory segments, `*` and `?` stay inside one segment, matching ignores case. A node with no file under its
roots is reported `absent`, and arm A5 fails the run on it unless `-AllowAbsent` names it (below).

| Node | Tier | Engine-free | Roots |
|---|---|---|---|
| `OGNet` | 0 | yes | `**/Source/OGNet`, `**/og-net/OGNet` |
| `OGSimulation` | 0 | yes | `**/Source/OGSimulation`, `**/og-simulation/OGSimulation` |
| `OGTickDriver` | 1 | yes | `**/Source/OGTickDriver`, `**/og-tickdriver/OGTickDriver` |
| `OGSimulationJolt`, `OGSimNet`, `OGBrawler` | 2 | yes | their module folder and their library folder |
| `OGSimSession` | 3 | yes | `**/Source/OGSimulationSession`, `**/og-sim-session/OGSimSession` |
| `OGSimHost`, `OGSimHostStd` | 4 | yes | `**/og-sim-host/OGSimHost`, `**/og-sim-host/OGSimHostStd` (one group, `og-sim-host`) |
| `OGNetUnreal`, `DVolume`, `ProceduralMountainSide` | 4 | no | their module folder |
| `OGSimulationUnreal` | 5 | no | `**/Source/OGSimulationUnreal` |
| `OGSimulationJoltUnreal` | 6 | no | `**/Source/OGSimulationJoltUnreal` |
| `OGBrawlerUnreal` | 7 | no | `**/Source/OGBrawlerUnreal` |

- **A file belongs to the node with the deepest matching root**; at equal depth a node with `Names` wins. Two nodes
  claiming one file at the same depth is a misconfiguration (exit 2).
- **og-tickdriver is its own folder inside the og-simulation repository**, `og-simulation/og-tickdriver/OGTickDriver/`
  (og-session-runtime task 27b; before it, a file set in `og-simulation/OGSimulation/` picked by `Names`). A node may
  still pick files by `Names` (case-sensitive base-name patterns) minus `ExceptNames`; no node does today.
  og-simulation and og-tickdriver share `Group = 'og-simulation'`, which R1 reads as one library.
- `ModuleBoilerplate` names, per engine-free node, the UE module `.cpp` files A2 lets include `Modules/ModuleManager.h`.
- `Unlinted`: source roots outside the graph on purpose, each with its reason (the test modules, the glm wrapper).
- `SourceParents` are the folders whose children A3 checks; `ExcludeSegments` are directory names never walked
  (matched **case-sensitively**, so `ThirdParty` does not prune a Godot tree's `thirdparty/` holding the libraries);
  tests, docs and tools folders are excluded, so a library's own tests may include any tier.
- `EngineHeaders`: the include patterns A2 treats as engine headers (`CoreMinimal.h`, `Engine/*`, `*.generated.h`, …).
- `MayNotInclude`: the nodes a node must not include although the tier order allows it (A4, below).
- `Passengers`, `Watch` and `ReachClasses` configure R1 and R2 (below).

A new library is a new row. An unknown key, a missing tier, a `MayNotInclude` or report entry naming no node, or a
repository root under which no node root resolves to a file exits 2.

### The forbidden pairs (`MayNotInclude`)

A tier order cannot say "og-sim-net uses the core but not the tick driver", so the target graph's other rules are listed
per node. Each comes from the graph (the arrows and their notes) or from its type-ownership rule that og-net's wire,
connection, lane and budget types are borrowed by og-sim-net only.

| Node | May not include | Why |
|---|---|---|
| `OGNet` | `OGSimulation` | og-net depends on nothing of ours |
| `OGSimulation` | `OGNet` | og-net's types are borrowed by og-sim-net only |
| `OGTickDriver` | `OGNet` | the same |
| `OGSimulationJolt` | `OGNet`, `OGSimNet`, `OGBrawler` | it builds on the core and the tick driver only |
| `OGSimNet` | `OGTickDriver`, `OGSimulationJolt`, `OGBrawler` | it uses the core's port and og-sim's vocabulary headers, not the tick driver |
| `OGBrawler` | `OGNet`, `OGTickDriver`, `OGSimulationJolt`, `OGSimNet` | the game's sims use the core only |
| `OGSimSession` | `OGNet`, `OGSimulationJolt`, `OGBrawler`, every engine node | templated on the engine traits (no og-sim-jolt) and on the game's traits; og-net only through og-sim-net |
| `OGSimHost` | `OGNet`, `OGSimulationJolt`, `OGBrawler`, every engine node | og-sim-host's core: Unreal will include it, so it reaches neither og-net (not even through OGNetUnreal) nor Jolt (the engine traits are a template parameter) nor a game |
| `OGSimHostStd` | `OGSimulationJolt`, `OGBrawler`, every engine node | og-sim-host's Std port: it adds og-net to the core, and stays game-, backend- and engine-free |
| `OGSimulationUnreal` | `OGNet`, `OGSimHostStd` | og-net only through OGNetUnreal and og-sim-net (og-session-runtime SR5); the Std port is for engines without their own threads and sockets, and stays out of Unreal |
| `OGBrawlerUnreal` | `OGTickDriver` | og-sim-session's `SessionTickGame` is the tick driver's game (og-session-runtime task 26); the game module only links the OGTickDriver module, for the session templates it instantiates |

The session's engine entries repeat what A1 already enforces (every engine node has a higher tier than tier 3); they are
listed so the row states the rule whole. og-sim-host's two rows need theirs: `OGNetUnreal`, `DVolume` and
`ProceduralMountainSide` share their tier 4, and A1 fires only on a higher tier, so without the list an og-sim-host header
could include an Unreal module of its own tier (og-brawler-bevy task 3's review, F1). The
target-state rule for the game module (OGBrawlerUnreal stops including og-sim-net) is not in the
table yet: today's tree still has those includes, and the task that removes them adds the row.

## How an include is resolved

Comments are blanked first (keeping every line and column), then every `#include` at the start of a line is read.
An include resolves, in order, to the file next to the includer (`"X.h"`, `"../X.h"`), else to the node files whose
path ends with it (any case), preferring the includer's own node. An include matching files of several other nodes
prints an `[ModuleTier.Ambiguous]` line and counts against each. An include that matches no node file is external
(the standard library, a third party, the engine) and only A2 looks at it.

## The arms

| Arm | Kind | Fires when |
|---|---|---|
| **A1** | gate | a file includes a header of a node with a **higher tier** |
| **A2** | gate | a file of an engine-free node includes an `EngineHeaders` match (its `ModuleBoilerplate` aside) |
| **A3** | gate | a code file under a `SourceParents` child belongs to no node and no `Unlinted` root (one finding per source root) |
| **A4** | gate | a file includes a header of a node its `MayNotInclude` names (an include A1 already reports is not reported again) |
| **A5** | gate | a node of the table has no file under its roots other than its `ModuleBoilerplate`, and `-AllowAbsent` does not name it (one finding per node) |
| **R1** | report | an **orphan header**: files of other groups include it, and no file of its own group does, other than its own `.cpp` and other orphans |
| **R2** | report | `x.m_member` or `x->m_member` where `x` is declared in the same file as a reference or pointer to a `ReachClasses` class (or one of its aliases), outside the class's own file |

R1 also prints two lists:
- **Passengers** (`[ModuleTier.R1.Passengers]`): headers of the `Passengers.Of` nodes that only the `Riders` reach,
  directly or through other headers of those nodes, and that nothing else needs. These are the headers that would
  leave the core with og-sim-net and the session. They are meaningful only from a root holding every node: from the
  plugin repository alone the game is absent and the list grows.
- **Watch** (`[ModuleTier.R1.Watch]`): every file of `From` that includes a header of `To`
  (`OGSimSession -> OGSimNet`), or `none`, or `absent`.

A5 exists because a root glob that no longer matches is otherwise silent: when og-sim-net moved into the og-sim-session
submodule (og-brawler-bevy task 63), a root written for the old place left `OGSimNet` reported `present, 1 files`, its
module `.cpp` alone. A5 does not count `ModuleBoilerplate`, so it names the node. A tree that holds only some libraries on
purpose (a fixture, a Godot or CMake tree) passes `-AllowAbsent <node>,<node>` for the nodes it lacks; a name that is not a
node exits 2.

Exit **0** = A1, A2, A3, A4 and A5 at zero (R1 and R2 may report). **1** = a gate arm fired. **2** = misconfiguration: the
table, the repository root, `-AllowAbsent`, or a fixture.

## `-Poison`, the fixtures and `-ListFiles`

`-Poison A1|A2|A3|A4|A5|R1|R2` expands the fixtures into a temporary folder, checks that every arm is at zero there, plants
one violation of that arm, and runs again. The nodes the fixtures lack before planting count as allowed absent; A5's plant
removes the files of the highest-tier node present, other than its `ModuleBoilerplate`. It exits **1** when that arm fired and every other arm stayed at zero
(`POISON ARM FIRED`), and **2** when the arm did not fire, another arm moved too, or the fixture was not clean before
planting. The temporary folder is removed on every exit.

The fixtures are text bundles, `tests/fixtures/module_tier/*.tree.txt`: a line `>>> <path>` starts a file and the
lines after it are its content. They are bundles and not `.h` files because `doc_anchor_lint.ps1` resolves documents
against `tools/`: a fixture header named like a real one would keep a stale claim about the real one green.
`-FixturesPath a,b -ExpandTo <dir>` writes them out, later bundles replacing earlier files; `clean.tree.txt` is the
clean tree and each other bundle is one change to it, except two: `absent_node.tree.txt` is the clean tree in the
og-sim-session layout with the submodule not checked out (no og-sim-net or og-sim-session file, their module `.cpp` files
kept), and `new_layout.tree.txt` checks it out (the same files as the clean tree's, under
`Plugins/OGSimulation/Source/og-sim-session/`).

`-ListFiles` prints `node<TAB>path` for every classified file, then the unlinted and uncovered ones.

## Known limitations

- A4 works per node, not per header: a rule such as "OGSimulationUnreal includes og-sim-net's link but not its session
  headers" cannot be written as a row.
- `EngineHeaders` is a list: an engine header it does not name passes A2.
- Includes inside `#if 0`, or built by a macro, are read as written or not at all.
- A3 checks only the `SourceParents` children (the Unreal layout); a Godot or CMake tree has none.
- R2 is textual: a reference declared in another file, or through a type name not in the table, is not seen.
- R2 does not see a declaration whose type is namespace-qualified (`ns::UESimulationSession<T>& x`): its pattern
  requires the class name not to follow `::`. The tree has no such declaration today.
- The `-Poison` leak check (`POISON LEAKED`) has no fixture that makes it fire.

## Tests

`tests/module_tier_lint.Tests.ps1` (Pester 5): the clean fixture is silent on every arm; each arm fires on its own
bundle and leaves the other six at zero; the og-sim-session layout is clean with the clean tree's node counts, A5 fires
once per node on the absent-node bundle, a root written for the old place fires A5 and A3 there, and `-AllowAbsent`
lets a node be absent and refuses a name that is not a node; the two upward include lines og-session-runtime task 18 removed from
`ClockDilationController.h` make A1 fire twice, and the og-sim-net line it removed makes A4 fire; an upward include
whose target the includer's `MayNotInclude` also names is A1 only; passengers follow og-sim headers (a header the game
reaches through another one is not a passenger, a header only a passenger includes is one); `-Poison` fires each
arm alone and refuses a dirty fixture; a Godot-shaped tree resolves with the same table and gates there too; seven
misconfigurations exit 2.

---

# Bandwidth measurement (`measure_bandwidth.ps1`)

`measure_bandwidth.ps1` is the Phase 2a (`og-netcode-v1-impl` Task 19) measurement
harness — a sibling of `configurability_lint.ps1` in the same `tools/lint/` tree
(parent repo, not a submodule). It drives **one** `MaxClientRate` cap-ramp run at
one of the four T18-locked product-target topologies, on the **post-Stage-2 60 Hz
runtime**, and captures the engine network/timing stats for that run.

> Requires **PowerShell 7+** (`pwsh`) and a built UE 5.6 editor at `C:\dev\UnrealEngine`
> (override with `-EngineDir`). It launches `UnrealEditor.exe -game` clients against
> a `UnrealEditor.exe -server`, the same launch model as `playtest_client.bat` /
> `playtest_server.bat`.

## What the script does

```pwsh
pwsh tools/lint/measure_bandwidth.ps1 -MaxClientRate 100000 -Topology 1x3 `
    -OutputPath impl/ramp_100000_1x3.txt -DurationSec 60
```

| Parameter        | Required | Default              | Purpose |
| ---------------- | -------- | -------------------- | ------- |
| `-MaxClientRate` | yes      | —                    | Per-client server-side cap (B/s) written ephemerally into the section of the live net-driver class, the class the project's `GameNetDriver` definition names: `[/Script/OGNetUnreal.OGNetDriver]` since og-input-latency task P4-8 (see binding-section note). |
| `-Topology`      | yes      | —                    | One of `1x3`, `3x1`, `2x3`, `6x1` (validated set). See matrix below. |
| `-OutputPath`    | yes      | —                    | File the run capture is written to (parent dir must exist). |
| `-NetworkProfile`| no       | `none`               | `none` = no link emulation (T19 behaviour). `cellular` = prepend UE net-emulation to the client `-ExecCmds` (see "Cellular profile" below). |
| `-DurationSec`   | no       | `60`                 | Seconds to hold under load before teardown. |
| `-RepoRoot`      | no       | two levels above script | Repo root used to resolve the INI / project / `Saved/`. |
| `-EngineDir`     | no       | `C:\dev\UnrealEngine`| UE 5.6 source-build root. |
| `-Port`          | no       | `7777`               | Dedicated-server UDP port. |

Run flow: snapshot the INI → ephemeral edit → launch 1 dedicated server +
*clients* clients (each spawning *LPs* local players) → hold `DurationSec` → tear
the processes down → assemble the capture file → **restore the INI (always)**.

Extra local players per client are added via `JoinLocalPlayer` — the
`UFUNCTION(Exec)` on `AOGBrawlerPlayerController` from the
OGBrawlerMultiPlayerPerClient initiative — issued `LPs - 1` times through the
client's startup `-ExecCmds`. (The generic engine `debug.CreatePlayer` is **not**
used; `OGBrawlerUEGameMode` force-disables splitscreen, which no-ops it.)

Exit codes: **0** = run done + INI restored & verified · **1** = run error (INI
still restored in `finally`) · **2** = usage/IO error *or* — critically — restore
verification failed and the `.bak` was left for manual recovery.

## `-Topology` argument matrix (the four T18-locked scenarios)

These are the **fixed scenario set** locked in T18 §1 — do not vary them.

| `-Topology` | clients × LPs | Tier | Stress axis |
| ----------- | ------------- | ---- | ----------- |
| `1x3` | 1 client × 3 LPs   | Tier 1 | densest (one connection carries all 3 chars) |
| `3x1` | 3 clients × 1 LP   | Tier 1 | most-connections |
| `2x3` | 2 clients × 3 LPs  | Tier 2 | densest |
| `6x1` | 6 clients × 1 LP   | Tier 2 | most-connections |

T19 measures **6 caps × 4 topologies = 24 runs** at 60 Hz LAN; T20 extends the same
script with `-NetworkProfile cellular` for the cellular matrix.

## Cellular profile (`-NetworkProfile cellular`) — T20

`-NetworkProfile cellular` measures the same cap × topology matrix under an emulated
Android **cellular** link instead of the LAN profile. When set, the script **prepends**
UE's built-in network-emulation console commands to **every client's** `-ExecCmds`
(ahead of the `JoinLocalPlayer` / `open` commands), leaving the dedicated server
un-emulated:

```text
NetEmulation.PktLag 150, NetEmulation.PktLagVariance 30, NetEmulation.PktLoss 5, NetEmulation.PktIncomingLoss 5
```

| `NetEmulation.*` command | Value | Direction | Meaning (UE units)            | C.2 tier-3 cellular |
| ------------------------ | ----- | --------- | ----------------------------- | ------------------- |
| `PktLag`                 | 150   | outgoing  | one-way added latency, **ms** | ~150 ms RTT (R-A1)  |
| `PktLagVariance`         | 30    | outgoing  | latency jitter, **ms**        | 30 ms jitter (R-A2) |
| `PktLoss`                | 5     | outgoing  | uplink packet drop, **%**     | 5 % loss (R-A3)     |
| `PktIncomingLoss`        | 5     | incoming  | downlink packet drop, **%**   | 5 % loss (R-A3)     |

These numbers are the **C.2 tier-3 cellular profile** per
`OGBrawlerNetworkModelResearch/arch/risks_and_plan.md §1` (R-A1 = 150 ms RTT,
R-A2 = 30 ms jitter, R-A3 = 5 % packet loss).

> **⚠ Two mechanism corrections vs the Backlog literal `Net PktLag=150 ...`** (validated
> empirically in T20 — see `impl/impl_notes_phase2a_task20.md`):
>
> 1. **`NetEmulation.*`, not `Net Pkt*`.** The UE4-era `Net Pkt*` exec form routes through
>    `UNetDriver::Exec` and needs a *live* net driver; it fires from the client's frame-1
>    `-ExecCmds` ~30 frames before the connection exists (and the multi-LP densest
>    topologies boot *standalone*, with no client net driver until the `open` travel), so it
>    **silently no-ops** (a validation `1x3` run with the literal form read 0 % loss / 10 ms
>    ping, identical to LAN). The modern `NetEmulation.*` commands store into the engine-global
>    **`PersistentPacketSimulationSettings`** (`DO_ENABLE_NET_TEST` dev builds), which
>    `UNetDriver` re-applies to every connection created later — so emulation set at frame 1
>    survives the standalone→`open` travel.
> 2. **`PktIncomingLoss` added for the downlink.** `PktLag`/`PktLoss` are *outgoing-only*
>    (the connection send path), i.e. on a client they degrade only the **uplink**. The task
>    measures the cellular **downstream** ceiling (the bandwidth-heavy server→client
>    broadcast), so a 4th knob `PktIncomingLoss 5` degrades the **downlink** by 5 % too. Lag
>    is kept one-way (RTT ≈ 150 ms per R-A1, not doubled); loss is applied to **both**
>    directions at 5 % each (R-A3) — one bad cellular link modelled entirely client-side.
>
> Since og-input-latency task P4-8 the client's driver is og-net's `OGNetDriver`: it reads
> the same engine settings (the persistent ones included) when it starts, maps them into
> og-net's emulator and turns the engine's own emulation off, so the profile still shapes
> the link, through og-net. T19/T20's numbers were measured on IpNetDriver.

Because emulation runs **client-side**, the client CSV's `Replication/InPacketsLost` /
`InLostPacketsFoundPerFrame` counters become meaningful (they read ~0 on the lossless LAN
profile), and the **client-received** downstream (`Replication/InRate`) can be compared
against the **lossless LAN demand** (the T19 plateau at the same cap × topology, i.e. what
the server attempts to send) — the gap is the cellular link's downlink drop.

The cellular matrix is **5 caps × 4 topologies = 20 runs**
(caps `{15000, 60000, 120000, 250000, 500000}` — `30000` is dropped vs T19's six;
interpolation is sufficient at that low end). Output capture files are named
`impl/ramp_<cap>_<topology>_cellular.txt`. The ephemeral-cap edit + SHA256 restore core
is **identical** to the LAN profile — `-NetworkProfile` only changes the client
`-ExecCmds`, never the `DefaultEngine.ini` edit/restore path.

## Restore-at-end discipline (the safety contract)

The script makes the **only** `DefaultEngine.ini` state change internal to itself
and reverts it before returning:

1. **Before any edit**, the original file's SHA256 is captured into a script-local
   variable **and** the verbatim original bytes are written to
   `Config/DefaultEngine.ini.measure_bandwidth.bak`. The backup is itself
   hash-checked against the original before proceeding.
2. The **live driver class's** section gets the cap: `Set-MeasureBandwidthCap` reads
   the class from the project's `+NetDriverDefinitions=(DefName="GameNetDriver",…)`
   line (BaseEngine.ini's IpNetDriver when the project defines none) and replaces that
   section's `MaxClientRate` and `MaxInternetClientRate` lines in place, under a
   one-line `EPHEMERAL EDIT` marker. Since og-input-latency task P4-8 that is
   `[/Script/OGNetUnreal.OGNetDriver]`; the `IpNetDriver` section, which the project
   keeps equal to it for the beacon definition and the switch back, is left alone. A
   missing section, or a rate key that is not there exactly once, aborts the run
   rather than guess at merge semantics.
   **⚠ Binding-section correction (T19):** the cap MUST go in the driver's
   *class* section, NOT the `[/Script/Engine.GameNetDriver]` *DefName* section the
   Backlog literal named — the latter is inert (there is no `UGameNetDriver` class),
   so a cap written there does not bind (proven: a 15000-cap run still pushed
   ~40 KB/s). A net driver reads `MaxClientRate` from its own class section.
3. The run happens inside a `try`.
4. A `finally` block (runs on success, PIE crash, Ctrl-C, or any throw) copies the
   `.bak` back over the INI and recomputes the SHA256:
   - **match** → the `.bak` is deleted; the tree is provably clean.
   - **mismatch** → the script **aborts loudly (exit 2) and LEAVES the `.bak` in
     place** for manual recovery — it never deletes a backup it could not verify.

## ⚠ Measurement-mechanism note (read before trusting the capture)

`stat net` and `stat unit` render to the **in-viewport overlay** — they do **not**
print their KB/s / frame-ms numbers to stdout or the log. The dispatch-prescribed
`-ExecCmds="stat unit, stat net"` is still issued so the overlay is on screen for
manual observation, but to make the capture file carry real numbers the script also:

- enables `-LogCmds="LogNet Verbose, LogNetTraffic Verbose"` (per-bunch byte counts
  land in the log/stdout), and
- starts the **CSV profiler** (`csvprofile start`), whose Net category emits
  parseable `InBytes`/`OutBytes`/`Ping` columns to `Saved/Profiling/CSV/*.csv` (the
  capture header points at that directory).

The per-client downstream/upstream/server-aggregate KB/s for the ramp tables are
extracted from the **CSV profiler Net columns**, not from the `stat net` overlay.
This is flagged in `impl/impl_notes_phase2a_task19.md` for user review before the
full 24-run matrix is authorised.

## ⚠ No-git rule (initiative-binding)

`measure_bandwidth.ps1` edits `Config/DefaultEngine.ini` **ephemerally** and restores
it. **Implementers MUST NOT commit any `Config/DefaultEngine.ini` change** — the file
must be in its pre-task state (and the `.bak` gone) at end of task. Per the initiative
git policy, the user owns all state-changing git operations; agents only modify the
working tree. If a run aborts and leaves a `.bak`, recover the INI from it manually and
do **not** stage either file.
