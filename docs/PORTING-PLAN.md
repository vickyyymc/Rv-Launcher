# RV Launcher Windows port plan

## Architecture
- Desktop UI and launcher lifecycle: Prism Launcher (C++ / Qt).
- Native helper component: Rust dynamic library with a small C ABI.
- Minecraft runtime: Java runtime selected/managed by the launcher.
- Target platform: Windows 10 x64.

The Rust library in this starter pack is **not** a replacement for Prism's launcher
core and is not a port of any Android-only renderer/engine. It is a safe integration
starting point. A real engine port requires source review, platform capability checks,
and tests.

## Milestones
1. **Repository setup:** create a dedicated `RV-Launcher-Windows` repository.
2. **Rust CI:** verify `cargo test` and produce the Rust DLL artifact.
3. **Prism integration:** fork upstream Prism Launcher and review its current build docs.
4. **Branding:** apply RV app name, icons, about dialog, and Qt theme.
5. **Rust linkage:** load/call the C ABI from the desktop application and handle errors.
6. **Functional QA:** test account flow, Java detection, game install/launch, logs,
   instance management, mod loaders, and update behavior.
7. **Release:** package only after clean Windows builds and license review.

## Important
This starter repository intentionally does not fabricate a Prism patch or claim that
an executable launcher has already been built. Keep the Prism source and this overlay
in a reviewed integration branch or combine them after the exact upstream revision
has been selected.
