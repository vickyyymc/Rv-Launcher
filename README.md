# RV Launcher for Windows — GitHub starter pack

This folder is a **Windows development overlay**, not a complete launcher yet.
It provides RV branding, a small Rust native component, CMake integration helpers,
and GitHub Actions CI for compiling/testing the Rust component on Windows x64.

## Important status
- The actual desktop launcher still needs the Prism Launcher source tree and a reviewed integration/branding patch.
- This pack does not contain Prism Launcher source code.
- The workflow in this pack builds the Rust component only; it does not claim to produce a working RV Launcher `.exe`.
- Prism Launcher is GPL-3.0-only. Keep its notices and comply with its license when distributing a derivative.
- RV Launcher is an independent project and is not endorsed by or affiliated with Prism Launcher.

## Recommended repository layout
Upload the *contents* of this folder into a new GitHub repository named `RV-Launcher-Windows`.
Do not upload this folder into the Android app's source root.

## Build the Rust component locally
Requirements: Rust stable and MSVC C++ build tools.
```powershell
cd rust/rv-engine
cargo test
cargo build --release
```

## GitHub Actions
After uploading, open **Actions** → enable workflows → run `Windows Rust CI`.
The workflow tests the Rust library and uploads the resulting DLL as an artifact.

## Next integration phase
1. Fork Prism Launcher into your own GitHub account.
2. Review its current `LICENSE` and build instructions.
3. Integrate `branding/rv-dark.qss` into the Qt UI and update application metadata/icons.
4. Link the Rust library through the C ABI using `cmake/rv-engine.cmake`.
5. Build and test the full desktop launcher on Windows before publishing an installer.

See `docs/PORTING-PLAN.md` and `docs/LICENSE-NOTICES.md`.
