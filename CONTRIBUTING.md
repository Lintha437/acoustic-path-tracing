# Contributing to AcousticPathTracing

Thank you for contributing to **AcousticPathTracing**. Please follow these engineering guidelines when opening pull requests:

## Branching & Commits (Git Flow)

- Branch new work from `develop` (`feature/*`, `fix/*`, `docs/*`, `chore/*`) and merge back into `develop` with `--no-ff`.
- Prepare releases on `release/vX.Y.Z` from `develop`, merge into `main` (with a `vX.Y.Z` tag), and back-merge into `develop`.
- Use `hotfix/*` from `main` for urgent fixes and merge back into both `main` and `develop`.
- Write concise English Conventional Commits (`feat:`, `fix:`, `docs:`, `test:`, `chore:`).

## Code & Asset Standards

- Keep `Plugins/AcousticPathTracing/` completely decoupled from `AcousticPathTracingDemo` and any host-specific content (`/Game/` asset paths must never appear in plugin C++ source).
- Document all public classes, structs, enums, and functions in `Public/` headers using Doxygen comments (`doxygen Doxyfile` runs with `WARN_AS_ERROR = FAIL_ON_WARNINGS`).
- Keep `Source/` and `Config/` files encoded in UTF-8 (no BOM), LF line endings, and zero trailing whitespace.
- Track `.uasset`, `.umap`, and `.ubulk` files with Git LFS and never commit `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`, `.vs/`, `.sln`, or `.slnx`.

## Required Verification Before Merging

1. Build `AcousticPathTracingDemoEditor` and `AcousticPathTracingDemo` (`Win64 Development`).
2. Run isolated plugin packaging: `RunUAT.bat BuildPlugin -Plugin="...\AcousticPathTracing.uplugin" ...`
3. Run Unreal Automation tests: `UnrealEditor-Cmd.exe AcousticPathTracing.uproject -Unattended -NullRHI -NoSound -ExecCmds="Automation RunTests AcousticPathTracing+AcousticPathTracingDemo; Quit"`
4. Run `python Scripts/validate_repository.py --project AcousticPathTracing` and `git lfs fsck --pointers HEAD`.
5. Run `doxygen Doxyfile` and confirm zero warnings.
