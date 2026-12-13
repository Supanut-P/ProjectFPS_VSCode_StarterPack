---
name: projectfps-multiplayer
description: Warehouse Duel listen-server replication, lobby travel, reconnects, scoring and loopback tests. ใช้เมื่อแก้เข้าเกมสองคน คะแนนไม่ตรง เกิดใหม่ รีแมตช์ หรือเพื่อนหลุด
---

# Match state and multiplayer QA

Under `Source/MyProject/`, identify the failing role, map and phase. Trace the same event on host and guest.

1. For join failures inspect `UD2GameInstance::Host/Join`, `Duel::ValidHost`, `AD2GameMode::PreLogin` and the network/travel failure handlers. The join field expects a bare IPv4 address. The code adds port 7777. Preserve loopback and Tailscale address checks and the two-player limit. Keep tests local unless explicitly asked for cross-machine testing.
2. For round behavior inspect `PostLogin`, `ResetRound`, `Advance`, `Finish`, `RequestRematch` and `Logout`. Server GameMode owns transitions. GameState exposes Phase and EndsAt using server time. PlayerState carries Points, RespawnAt and bReadyAgain. Trace client requests through the owning controller. Pair replicated fields with lifetime registration, and handle missing player state or pawn during travel.
3. Check Waiting → Countdown → Playing → Finished, readiness for another round and return to practice after disconnect. Verify stale points, timers and input modes clear at the appropriate transition.

## Local proof

Run Editor automation for address changes. Use a Development package built from the changes. Set `$gameDir` to that run's exact Windows directory and execute from the repo root.

```powershell
.\Scripts\Test-Multiplayer.ps1 -GameDir $gameDir
```

Record the printed `Saved/DuelNetwork/<run>` path. Compare Host.log and Guest.log at the first divergent DUEL_TEST marker. Check three rounds with opposite winners and a draw, respawn, guest return to menu and host return to practice. For timeouts inspect both logs before retrying. Avoid terminating unrelated game processes.

The driver in `D2Tests.cpp` uses synthetic events and a shortened final round. Keep it out of Shipping. Check actual controls, failed joins, full room, host exit and two-machine connectivity separately. Never claim those passed from loopback.
