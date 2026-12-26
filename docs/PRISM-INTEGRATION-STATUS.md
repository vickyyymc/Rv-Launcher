# Prism integration status

This step clones the official Prism Launcher source during GitHub Actions and
builds a Windows x64 baseline. It also builds the RV Engine Rust DLL and stages
that DLL beside the installed baseline application.

**Important:** this artifact is an unmodified Prism Launcher baseline plus a
separate RV Engine DLL. The DLL is not yet called by Prism's C++ code, and the
Prism UI is not yet rebranded as RV Launcher.

The current Prism build instructions use CMake presets and a recursive source
checkout:
https://prismlauncher.org/wiki/development/build-instructions/

## Upload
Upload `.github/workflows/prism-baseline-build.yml` and this document to the
root of the `Rv-Launcher` repository, preserving paths. Then open Actions and
run **Prism Windows Baseline + RV Engine**.

## Next development work
1. Pin the Prism source to a reviewed commit rather than tracking `develop`.
2. Apply RV app metadata, icons, translations, and Qt theme to the Prism source.
3. Add an actual C++ call site for the Rust C ABI and package the DLL correctly.
4. Run the workflow and test the produced application on Windows 10 x64.
5. Only then label the release RV Launcher and publish an installer.

Prism Launcher is GPL-3.0-only. Preserve required notices and provide corresponding
source when distributing a derivative. RV Launcher is independent and not endorsed
by Prism Launcher.
