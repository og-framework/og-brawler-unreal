<!-- SPDX-License-Identifier: BUSL-1.1 -->
<!-- lint-external-ref: FPlatformTime::Seconds -- Unreal Engine function, outside every scan root -->
<!-- lint-external-ref: BadChildConnectionIndex -- Unreal Engine ENetCloseResult enumerator (NetCloseResult.h), outside every scan root -->
# The brawler player controller — rationale

Source: `Source/OGBrawlerUnreal/OGBrawlerPlayerController.h` and `OGBrawlerPlayerController.cpp`. The
prohibitions are in `OGBrawlerPlayerController-guards.md`; this file carries the reasoning.

`AOGBrawlerPlayerController` is the game's player controller (`AOGBrawlerUEGameMode` sets it; the
front-end map uses the engine's plain controller). It does four things: it adds and removes local players
on a client (local co-op), it chooses each local player's view (its own brawler, or the shared isometric
camera when the client has two or more local brawlers), it binds the local co-op keys, and in dev builds it
runs the agent lever `og.test.localPlayerScript` (§7).

The local co-op reasoning is shared with the join screen and is in `JoinScreen-rationale.md` §14 (adding,
removing, the engine facts) and §15 (the admission caps). The solo camera's re-seed at the iso angle is in
`OGBrawlerUECharacter-rationale.md` §14.

---

## 1. The conversion (og-brawler-bevy task 59, 2026-11-30)

The two files had comments in the old convention and no docs. Task 59 added the lever (§7) and converted
both files: every comment moved here or into the guards file, after a check against the tree and the
engine source (UE 5.6, `C:\dev\UnrealEngine`). Four comments were wrong or half right; the corrections are
in the guards entries and in §3 and §4:

* "`computeDesiredViewTarget` is pure, no side effects": it is not. With two or more local brawlers it
  calls `findOrSpawnSharedCamera`, which spawns the shared camera the first time, and it sets the camera's
  owning world (§2).
* "AcknowledgePossession's direct PCM->SetViewTarget(P)": APlayerController::AcknowledgePossession makes
  no camera call in this engine (G-02, §3).
* "SetPawn / APawn::PossessedBy invoking AutoManage": SetPawn does, only for a null pawn; PossessedBy does
  not (G-01).
* "Belt-and-suspenders splitscreen disable" in `JoinLocalPlayer`: on a network client it is the only
  disable. The other one is in `AOGBrawlerUEGameMode::BeginPlay`, and a client has no GameMode (§4).

## 2. The view-target policy

`computeDesiredViewTarget` returns the view target this controller should have now: null when the
controller is not local or the world has no locally controlled brawler yet; the one local brawler when
there is one; the shared isometric camera when there are two or more (og-brawler's
`brawlerCameraDirector::viewFor`, since og-brawler-bevy task 48). It counts locally controlled
`AOGBrawlerUECharacter`s in the world, so on a client it counts the client's own local players, whoever
they are.

`refreshViewTarget` applies it. It resolves the desired target and returns when there is none (no local
brawler yet: the next possession hook calls it again). It sets the camera manager's pawn-fallback filter
(§3), re-seeds the solo camera on the iso-to-solo transition (og-brawler's
`brawlerCameraDirector::reseedsSoloCamera`, its `BrawlerCameraDirector-guards.md` G-02; this file's G-09 until
og-brawler-bevy task 48), and then calls `SetViewTargetWithBlend` with `m_viewTargetBlendSeconds`
(`brawlerCameraDirector::kViewBlendSeconds`, 0.25 s, by default).

**The fan-out.** `fanOutRefreshToSiblings` calls `refreshViewTarget` on every other local controller of
the same game instance. It runs after this controller's own refresh in `BeginPlayingState`, `OnPossess`,
`OnUnPossess` and `OnRep_Pawn`. When a late joiner's brawler is finally possessed, the count changes for
every local player, so every local controller must re-evaluate its view, not only the joiner's.
`JoinLocalPlayer` and `LeaveLocalPlayer` refresh every local controller (themselves included) for the same
reason.

## 3. Two layers against the engine's own view-target calls

The original diagnosis is in the OGBrawlerRefactorMoveInputCollection initiative's notes for its phase D
tasks 9 and 10 (outside this repository). The engine sets a player's view target to its pawn, with no
blend, from several possession and restart paths. Inside the camera manager, a view-target call whose target
is already the current view target clears any pending blend. So an engine call that re-asserts the pawn
cancels a 0.25 s blend toward the shared camera, and the view stays on one brawler.

* **Layer 1** is `bAutoManageActiveCameraTarget = false` in the constructor (G-01). Every engine caller of
  APlayerController::AutoManageActiveCameraTarget tests that flag, so none of them runs.
  `refreshViewTarget` does the work those calls would have done.
* **Layer 2** is the camera manager's filter (`AOGBrawlerPlayerCameraManager::setSuppressPawnFallback`).
  While it is set, a `SetViewTarget` call to the owning controller's pawn with a zero blend is dropped.
  `refreshViewTarget` sets it exactly when the desired target is not the pawn (the shared camera is
  wanted), and clears it otherwise, so engine calls that agree with the policy pass. The constructor
  installs the class (G-02).

The earlier diagnosis measured the second clobber (a same-target call after `OnPossess`'s refresh) and
named APlayerController::AcknowledgePossession as its source, marking the call site as inferred. In UE 5.6
that function makes no camera call. With Layer 1 in place every engine path found in this check goes
through the gated function, so the filter may now catch nothing; it is kept because it is the one place
that would catch such a call from any other path (a future engine version, a plugin).

## 4. Joining a local player

`JoinLocalPlayer` is a console command (`UFUNCTION(Exec)`) and the handler of the add key. It calls
`UGameplayStatics::CreatePlayer` with controller id −1 and a controller to spawn, and the engine does the
rest: on a network client it sends the server a split-player join, and the server spawns the new player's
controller and brawler. The limit notice and why the count decides are in G-03 and
`JoinScreen-rationale.md` §14.

It then disables splitscreen on the game viewport (`SetForceDisableSplitscreen(true)` and
`UpdateActiveSplitscreenType`): the game draws one full-screen view, the shared isometric camera, for all
local players. `AOGBrawlerUEGameMode::BeginPlay` does the same, but the GameMode exists only where the
world has authority. On a network client the controller's call is therefore the only one, and it runs at
every join, after the engine has added the local player.

## 5. Leaving a local player

`LeaveLocalPlayer` is a console command and the handler of the leave key. It removes the client's last local
player (G-04), whichever local controller received the key, and never local player 0 (user ruling
2026-09-29). With only local player 0 it logs
`OGJoinScreen: leave local player: no other local player to remove; local player 0 stays` and returns. With
a last player whose controller has not arrived yet from the server it logs
`... the last local player has no controller yet; nothing removed` and returns.

On a network client the leaving controller first sends `ServerLeaveLocalPlayer` (G-06), then
`UGameplayStatics::RemovePlayer` drops the local player. `ServerLeaveLocalPlayer_Implementation` runs on the
server: it accepts only the last child connection of its parent (G-05), removes it from the parent's
children, and cleans it up, which destroys the controller and its brawler and logs the player out of the
GameMode. The server's `left` line and the ring-out slot release follow from that logout. The key history
(Insert, then BackSpace, then End) and the measured sessions are in `JoinScreen-rationale.md` §14.

## 6. The local co-op keys

`SetupInputComponent` binds the add key to `JoinLocalPlayer` and the leave key to `LeaveLocalPlayer`, as
hard keys on the controller's input component, so local co-op does not depend on the console. The keys come
from `joinScreenUImpl::localCoopAddPlayerKey` and `joinScreenUImpl::localCoopRemovePlayerKey`, built from
og-brawler's `brawlerJoinScreen::kLocalCoopKeyNames`, the constant the join screen's hint is written from
(og-brawler `BrawlerJoinScreen-guards.md` G-01, `JoinScreen-rationale.md` §7). A name that is not an
engine key fails a `checkf` the first time a controller sets up its input.

## 7. The agent lever: `og.test.localPlayerScript` (og-brawler-bevy task 59)

The user (2026-11-29): "you need to be able to do this without me, agents have been able to add local
players without me before". Before this lever an agent could add local players only at connect: boot the
client standalone, run `JoinLocalPlayer` N−1 times from `-ExecCmds`, then `open` the server
(og-netcode-v1-impl phase 2a, tasks 19 and 20). That cannot drop in or out mid-session: start-up
`-ExecCmds` run before a network client's controller exists, Shipping strips them, and og-brawler's named
pipe only sets tweakables.

### 7.1 What it does

The console variable holds a script of steps, for example `join@10;join@15;leave@30`: each step is `join`
or `leave` and a time in seconds. The grammar, its limits and its refusals are og-brawler's
`brawlerLocalPlayerScript::parse` (`LocalPlayerScript-rationale.md` in og-brawler's docs).

The primary local controller (local player 0's) runs it from `PlayerTick`, through `tickLocalPlayerScript`:

1. **At its first tick it reads the variable once** and parses it. A refused script logs one Warning and
   runs no step:
   `OGJoinScreen: local player script refused: token 2 "jion@15" is UnknownOp; script "join@10;jion@15"; no step runs`.
   The token number counts from 1. An empty variable is off: nothing is logged and nothing runs. An
   accepted script logs `OGJoinScreen: local player script armed: steps=3 script "join@10;join@15;leave@30"`.
2. **It waits for the primary brawler's session registration.** Each tick it looks for its pawn's
   `UOGBrawlerSimulatableComponent` among the session's registered components
   (`registeredSimIdOfPawn`). When it is there it logs
   `OGJoinScreen: local player script started: the primary brawler registered as sim id <id>` and starts
   the clock (`FPlatformTime::Seconds`).
3. **Each tick, at most one step falls due** (`brawlerLocalPlayerScript::dueStep`). The step is logged,
   `OGJoinScreen: local player script step 1 of 3: join, due at 10.000 s, run at 10.000 s` (as measured, §8), and run
   through `JoinLocalPlayer` or `LeaveLocalPlayer` (G-07). A `leave` with no other local player takes
   `LeaveLocalPlayer`'s own path: it logs `no other local player to remove; local player 0 stays` and
   removes nothing.

### 7.2 Why these choices

* **The registration, not the connect or the map load, starts the clock.** The task asks for seconds after
  the primary player's session registration: a join before the primary brawler is in the session would
  test a different path. Only the controller files may change (Backlog task 59's Files), so the controller
  polls the session's registered components; it adds no hook to the session or the component. The poll
  stops at the first match and costs one map walk of at most eight entries per tick until then.
* **A wall clock, not the sim tick.** The steps are an instrument for a whole process, read by an agent
  from log stamps; the sim's tick rate and its resyncs are not what is measured.
* **Only the primary controller.** A joined player's controller is a local controller too, and its
  `PlayerTick` runs; it never arms (`isPrimaryLocalController`: local player 0 is the game instance's first
  game player), so a step runs once, not once per local player.
* **Once per primary controller.** A map change makes a new controller, which reads the variable again and
  runs the script again after its brawler registers. No session in this initiative changes map.
* **At most one step per tick.** Two steps at the same second run on consecutive ticks. A client's join is
  a request to the server, and the second join's local-player count is read after the first one has been
  added locally.

### 7.3 Setting it at start

The variable is read at the primary controller's first tick, so any start-up setting works. The one the
gate kits use for console variables:

```
OGBrawlerUnrealClient.exe 127.0.0.1:7865 ... -ini:Engine:[ConsoleVariables]:og.test.localPlayerScript=join@10;join@15;leave@30
```

It can also be set from the console before the first tick, or in `[ConsoleVariables]` of an ini file.

### 7.4 Inert by default

With the variable empty the first tick reads it, parses an empty string, and stops: no line, no step, no
change to the session. A rule-7 run never sets it.

### 7.5 Shipping

Every part of the lever is inside `#if !UE_BUILD_SHIPPING` (G-08): the og-brawler include and the members in
the header; the includes, the console variable and the time helper at the top of the `.cpp`; the call in
`PlayerTick`; and the three member functions. A Shipping build compiles `PlayerTick` to the base call only,
and has no `og.test.localPlayerScript`.

### 7.6 Measured

See §8.

## 8. Measured (og-brawler-bevy task 59, 2026-11-30)

**The session.** A Development package (og-tools `Invoke-OgUnrealPackage`, server and client of one tree)
ran one dedicated server and three headless (`-nullrhi`) clients on loopback, each client with its own
script set by `-ini:Engine:[ConsoleVariables]:og.test.localPlayerScript=...` (capture `B1_t59_lps1`; the
launcher and the extraction are og-brawler-bevy's `impl/tasks/59/session.ps1` and `session_summary.sh`).
Times are seconds after each client's own `started` line:

| client | script | its lines | the server |
|---|---|---|---|
| A | `join@10;join@15;leave@30` | armed; started at sim id 1; steps 1, 2 and 3 run at 10.000, 15.000 and 30.000 s; the leave removes local player 2 of 3 | `joined players=4 tested=3 local=2` 8 ms after step 1, `joined players=5 tested=3 local=3` 16 ms after step 2, `left players=4 tested=3` 19 ms after step 3 |
| B | `leave@5` | armed; started at sim id 2; step 1 runs at 5.000 s and logs `no other local player to remove; local player 0 stays` | no `left` line |
| C | `join@10;jion@15;leave@30` | one Warning: `local player script refused: token 2 "jion@15" is UnknownOp; ...; no step runs` | no join beyond its primary (`local=1`) |

The joiners registered in the session as sim ids 4 and 5 on the server and on client A, and the leave
unregistered sim id 5, the last one, on both. The four logs hold no `[Roster.*]` line: og-sim-net writes
that family only for a refusal, a bind mismatch or refused input, and none happened. No
`BadChildConnectionIndex`, no network failure, no assert, ensure or fatal. A client's `started` line
followed its own `tryRegister: registered simulatable id=1` line by one frame (9 ms).

**Inert by default.** The Editor smoke with the variable unset (og-session-runtime's `smoke.ps1`, capture
`B1_t59_smoke`, reference `B1_t3_smoke`) passed its check and its tag-set comparison, and its four logs
hold no `local player script` line.

**Shipping.** The controller's `.cpp` was preprocessed with UBT's own Development compile flags for the
client target, once as built and once with the configuration defines flipped to Shipping. The Development
output names `og.test.localPlayerScript` once and `tickLocalPlayerScript` three times; the Shipping output
names neither, has no `brawlerLocalPlayerScript` (so neither the og-brawler header nor the members are
compiled), and its `PlayerTick` is the single `Super::PlayerTick(deltaTime)` call.
