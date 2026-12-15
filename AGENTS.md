# ProjectFPS · Warehouse Duel

This file adds project context to the user's global instructions. Keep the current
branch and existing edits. Work locally with one lead unless the user requests
delegation. Announce edits, verify the affected path, and report in the user's language.

## Start here

- Read `README.md` and check `git status --short --branch` including untracked files.
  The working tree may contain essential work absent from HEAD. Scope any staging explicitly.
- This is a Windows UE 5.9 C++ game. Preserve `MyProject.uproject`, the MyProject module
  and reflected names used by assets. Check APIs against the installed Engine headers.
  `First_init_Project/` and the UE 5.8 starter instructions are historical.
- Follow `.editorconfig` and surrounding code. Read Thai files as UTF-8. Keep
  Binaries, Intermediate, Saved, DerivedDataCache, Artifacts and Packaged out of patches.
- Keep the global approval gates. Obtain approval before destructive changes, credentials,
  infrastructure or network settings, external writes, uploads, deploys and merges.
  Never discard local work to get a clean test.

## Choose the relevant skill

Open only the matching `.agents/skills/<name>/SKILL.md` from the repository root.
Combine skills when the change crosses boundaries. Ordinary docs edits need no game build.

| Work | Skill |
| --- | --- |
| C++, gameplay, movement, Enhanced Input, Blueprint contracts | `projectfps-gameplay` |
| Listen server, replication, match lifecycle, two-process tests | `projectfps-multiplayer` |
| Thai Slate UI, HUD, settings, screen focus | `projectfps-ui` |
| Maps, assets, Git LFS, preview and cook references | `projectfps-content` |
| Blender Lab MCP, creating and refining 3D assets | `projectfps-blender` |
| Build, automation, logs, Development and Shipping ZIP | `projectfps-build` |
| FPS, hitches, CPU/GPU profiling and comparisons | `projectfps-performance` |

## Verification

Run PowerShell from the repo root. Start game changes with
`./Scripts/Build-Warehouse.ps1 -Target Check`. It checks prerequisites, startup config
and package headers. For C++ run `-Target Editor` with the project editor closed.
For multiplayer use a matching Development build. Inspect rendered UI in the game.
Report commands, fresh evidence paths and any remaining manual checks. Separate local
packaging from release approval. See [Thai agent guide](Docs/AGENT_SETUP_TH.md).
