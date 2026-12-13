---
name: projectfps-performance
description: Measure Warehouse Duel frame time, FPS drops, hitches and CPU or GPU bottlenecks in UE 5.9. ใช้เมื่อเกมกระตุก เฟรมตก หรือต้องการตรวจเป้าหมาย 60 FPS
---

# Frame-time investigation

Use the README target of 60 FPS at 1920×1080 Medium unless another scenario is requested. Record build, hardware, renderer, actual resolution and quality, frame cap, VSync, map, role and player count. State missing measurements.

1. Use a representative playable Development build. Reproduce the same route or transition in Warehouse01, keeping practice, listen host and guest measurements separate. Let first-load work settle for steady-state samples. Measure cold hitches separately.
2. Inspect `stat unit` and `stat fps` in Development when available. Compare frame, game, draw and GPU time against 16.67 ms. Check caps and waiting before attributing a bottleneck. Use a short Unreal Insights capture for an intermittent stall when available. Keep traces local and report the exact time window.
3. Attribute the cost before editing. For game-thread cost inspect per-frame work in D2Character and D2PlayerController and the D2Match timer. For GPU cost compare the same camera with a single rendering variable changed. Preserve Thai text, input and replicated timing.
4. Repeat the same measurement after a scoped change. Report before and after frame times and sample conditions. Include tail latency only if frame samples support it. Recheck visual and multiplayer behavior touched by the change.

The multiplayer script caps two offscreen processes at 45 FPS. The preview script uses a separate scene and fixed benchmark timing. Neither measures the full game's target. Headless Editor tests run with NullRHI. If a playable run is unavailable, report the hypothesis and the missing capture.
