<!-- SPDX-License-Identifier: BUSL-1.1 -->
# The brawler player controller — guards

Prohibitions with a tagged site in `Source/OGBrawlerUnreal/OGBrawlerPlayerController.cpp`. The header,
`OGBrawlerPlayerController.h`, has no tag. Ids are opaque, stable, and retired rather than reused. The
reasoning lives in `OGBrawlerPlayerController-rationale.md`.

The file was converted to the comment rule by og-brawler-bevy task 59 (2026-11-30). Each entry quotes the
source comment it replaced ("Was, in source"), and then says what was checked against the tree and the
engine before the move. Where the comment was wrong, the entry says so and states the corrected fact.

---

## G-01 — the controller never lets the engine pick its view target: `bAutoManageActiveCameraTarget` stays false

**Site:** the `bAutoManageActiveCameraTarget = false;` statement in the constructor.

**Was, in source:**

> Layer 1 — disable engine's "auto-fall-back to suggested pawn as view target" path.
> APlayerController::AutoManageActiveCameraTarget gates on this flag; false makes it a no-op, which kills
> Clobber #1 identified in impl_notes_phase-d_task-9.md (SetPawn / APawn::PossessedBy invoking AutoManage →
> PCM->SetViewTarget(pawn, blend=0)). Our refreshViewTarget covers the work AutoManage would have done.

**The prohibition.** ⛔ Do not set the flag back to true, and do not delete the statement (the engine's
default is true).

**The consequence.** With the flag true, the engine sets the view target to the pawn with no blend at
every possession, client restart and pawn restart. With two or more local brawlers on a client the view
target must be the shared isometric camera, so each of those calls would cut the view back to one
brawler until the next `refreshViewTarget`.

**Checked (UE 5.6 source, 2026-11-30).** APlayerController::AutoManageActiveCameraTarget does nothing
unless the flag is set, and every caller also tests the flag first. The callers: APlayerController's
OnPossess (the server side of a possession), ClientRestart_Implementation (a client's restart),
SetPawn (only for a null pawn), ClientCommitMapChange_Implementation and SetSpectatorPawn, and
APawn::PawnClientRestart. The quoted call site is half right: SetPawn calls it, but only when the new pawn
is null; APawn::PossessedBy does not call it.

**What breaks if the tag moves.** The tag sits on the one statement that sets the flag.

## G-02 — the controller installs `AOGBrawlerPlayerCameraManager`

**Site:** the `PlayerCameraManagerClass = AOGBrawlerPlayerCameraManager::StaticClass();` statement in the
constructor.

**Was, in source:**

> Layer 2 enabler — install our PCM subclass so refreshViewTarget can drive its setSuppressPawnFallback()
> chokepoint to drop Clobber #2 (AcknowledgePossession's PCM->SetViewTarget(P, blend=0)).

**The prohibition.** ⛔ Do not delete the statement, and do not substitute a camera manager class that does
not derive from `AOGBrawlerPlayerCameraManager`.

**The consequence.** `refreshViewTarget` reaches the pawn-fallback filter through a `Cast` to
`AOGBrawlerPlayerCameraManager`. With any other class the cast fails, the filter is never set, and nothing
reports it: the shared camera's pending blend can again be cancelled by a same-target view-target call to
the pawn (rationale §3).

**Checked.** The quoted call site is wrong for this engine: APlayerController::AcknowledgePossession
(UE 5.6) records the acknowledged pawn and sends ServerAcknowledgePossession; it never touches the camera
manager. The same-target call was measured in the earlier diagnosis but its call site there was marked
"inferred". The filter is kept as a defence against any such call (rationale §3).

**What breaks if the tag moves.** The tag sits on the one statement that installs the class.

## G-03 — a refused join is detected by the local-player COUNT, never by CreatePlayer's return value

**Site:** the `if (viewportClient != nullptr && gameInstance != nullptr && ... >= viewportClient->MaxSplitscreenPlayers)`
test in `JoinLocalPlayer`.

**Was, in source:**

> The engine allows at most MaxSplitscreenPlayers local players per client (4 by default) and refuses the
> next one client-side, before anything reaches the server. Tell the player instead of failing silently
> [og-brawler-uploadtosteam task 13]. ⚠ The local-player COUNT decides, not CreatePlayer's return value:
> on a network client it returns null even on success, because the new player's controller only arrives
> later from the server (measured). Rationale: Source/OGBrawlerUnreal/docs/JoinScreen-rationale.md
> section 14.

**The prohibition.** ⛔ Do not substitute a test of `UGameplayStatics::CreatePlayer`'s return value for the
count comparison.

**The consequence.** On a network client `CreatePlayer` returns null even when the join succeeds, so a
return-value test shows the limit notice for a successful join. It was measured doing exactly that for
the 4th player (`JoinScreen-rationale.md` §14).

**Checked.** UGameInstance::CreateLocalPlayer refuses when the local-player count has reached the game
viewport's MaxSplitscreenPlayers. The "(4 by default)" is the engine's default; this project sets the
value from `og::brawler::session::maxLocalPlayersPerClient` (also 4) since og-input-latency P7-5
(`JoinScreen-rationale.md` §15, `JoinScreen-guards.md` G-07).

**What breaks if the tag moves.** The tag sits on the test itself.

## G-04 — a client's leave removes only its LAST local player

**Site:** the `ULocalPlayer* const leavingPlayer = localPlayers.Last();` statement in `LeaveLocalPlayer`.

**Was, in source:**

> ⛔ ONLY THE LAST ONE. Client and server pair a split player's controller with its local player by ARRAY
> INDEX (NetPlayerIndex = index in UNetConnection::Children on both sides, and in the client's
> local-player list), so removing a middle one would mis-pair the next joiner and the engine closes the
> whole connection (BadChildConnectionIndex). Rationale: Source/OGBrawlerUnreal/docs/JoinScreen-rationale.md
> section 14.

**The prohibition.** ⛔ Do not choose the leaving player any other way: not the controller that received
the key (`this`), not by an index argument, and never local player 0.

**The consequence.** The next joiner's controller is handed to the wrong local player, and the client
closes the whole connection: every local player of that client drops.

**Checked (UE 5.6).** UChildConnection::HandleClientPlayer gives a received split controller to the local
player whose position in the local-player list equals the controller's NetPlayerIndex, and when none
matches it closes the parent connection with BadChildConnectionIndex.

**What breaks if the tag moves.** The tag sits on the statement that picks the player.

## G-05 — the server removes a split player only if it is the LAST child of its connection

**Site:** the `if (parent == nullptr || parent->Children.Num() == 0 || parent->Children.Last() != child)` test in
`ServerLeaveLocalPlayer_Implementation`.

**Was, in source:**

> Server side of LeaveLocalPlayer. Only a split player (a child connection) can leave this way -- the
> primary leaves by disconnecting -- and only the LAST child of its connection, for the index pairing
> explained in LeaveLocalPlayer. Removal is what the engine's own disconnect does for each child
> (UChildConnection::CleanUp -> OnNetCleanup -> Destroy -> GameMode Logout), minus the rest of the
> connection. Rationale: Source/OGBrawlerUnreal/docs/JoinScreen-rationale.md section 14.

**The prohibition.** ⛔ Do not loosen the test: do not accept a child that is not the last, and do not
accept the primary connection (a controller whose connection is not a child).

**The consequence.** The RPC is sent by a client, so the server must not trust it. Removing a middle child
breaks the index pairing of G-04 for that client; removing a primary connection's controller this way
would leave its connection without a player.

**Checked (UE 5.6).** UChildConnection::CleanUp calls OnNetCleanup on its player controller;
APlayerController::OnNetCleanup destroys the controller; AController::Destroyed calls the GameMode's
Logout. The engine notes in OnNetCleanup that split players leaving a match without the primary is not
supported, which is why this path exists.

**What breaks if the tag moves.** The tag sits on the test itself.

## G-06 — a client tells the server before it removes the local player

**Site:** the `if (leaving->GetLocalRole() != ROLE_Authority)` statement in `LeaveLocalPlayer`.

**Was, in source:**

> UGameplayStatics::RemovePlayer alone never tells a server: on a network client it only drops the local
> player, and the server keeps the character. So the leaving player's own controller asks the server to
> remove its split connection first.

**The prohibition.** ⛔ Do not delete the statement or its `ServerLeaveLocalPlayer` call.

**The consequence.** The server keeps the leaving player's character and split connection: no `left` line,
no ring-out slot released, a brawler with no player on every peer. Measured before og-brawler-uploadtosteam
task 13 added the RPC: the leave key produced no `left` line on the server (`JoinScreen-rationale.md` §14).

**Checked (UE 5.6).** UGameInstance::RemoveLocalPlayer destroys the controller only when it has authority;
on a network client it removes the local player and nothing else.

**What breaks if the tag moves.** The tag sits on the statement that sends the RPC.

## G-07 — the local player script runs only through `JoinLocalPlayer` and `LeaveLocalPlayer`

**Site:** the `if (step->op == brawlerLocalPlayerScript::Op::Join)` statement in `tickLocalPlayerScript`.

**The prohibition.** ⛔ Do not give a step its own path: no direct `UGameplayStatics::CreatePlayer` or
`UGameplayStatics::RemovePlayer` call, no new RPC, no index argument to a leave.

**The consequence.** The lever exists to drive the paths a player drives with the local co-op keys, so that
an agent-run session proves those paths (og-brawler-bevy task 59). A step with its own path proves nothing
about them, and a leave that skips `LeaveLocalPlayer` skips G-04 and G-06. Nothing new may go on the wire
for this lever.

**What breaks if the tag moves.** The tag sits on the statement that dispatches a step.

## G-08 — the local player script is compiled out of Shipping

**Site:** the `#if !UE_BUILD_SHIPPING` line that opens the lever's includes, console variable and helpers.

**The prohibition.** ⛔ Do not remove the `#if`, and do not move the console variable, `tickLocalPlayerScript`
or its helpers out of `#if !UE_BUILD_SHIPPING` blocks (the header's members, the `PlayerTick` call and the
member functions have their own blocks).

**The consequence.** A shipped client would accept a console variable that adds and removes players. The
lever is a test instrument for dev builds only (Backlog task 59).

**What breaks if the tag moves.** The tag sits on the first of the lever's `#if` lines. The other two
blocks in the file (in `PlayerTick`, and around the member functions) are not covered; the Shipping check
of rationale §7.5 covers all of them.

## G-09 — the solo camera is re-seeded only on the iso-to-solo transition

**Site:** the `if (desired == GetPawn() && Cast<ASharedIsometricCameraActor>(GetViewTarget()) != nullptr && ...)`
test in `refreshViewTarget`.

**Was, in source:**

> Iso -> solo: re-seed the solo camera at the iso angle (user decision, og-attackstatetransition-cleanup
> task 9). Only on the transition itself: the shared camera is the current view target and no blend to the
> pawn is already pending, so a refresh of an already-solo view keeps the player's angle. Rationale:
> Source/OGBrawlerUnreal/docs/OGBrawlerUECharacter-rationale.md section 14.

**The prohibition.** ⛔ Do not drop either the shared-camera condition or the pending-blend condition.

**The consequence.** `refreshViewTarget` runs on every possession change of every local controller (the
fan-out). Without the conditions, every such refresh of an already-solo view would snap the player's
orbit camera back to the iso angle.

**What breaks if the tag moves.** The tag sits on the test itself.
