# Upload to GitHub from Android or Windows

1. Download and extract `RV-Launcher-Windows-GitHub-Pack.zip`.
2. On GitHub, create a **new public or private repository** named `RV-Launcher-Windows`.
3. Do not select "Add a README" because this pack already includes one.
4. Open the new empty repository and choose **uploading an existing file**.
5. Upload the extracted *contents* (including the hidden `.github` folder). If using
   the GitHub website on a phone, desktop mode may be easier.
6. Commit the files to the `main` branch.
7. Open the repository's **Actions** tab and enable workflows if GitHub asks.
8. Select **Windows Rust CI** and run it, or push a new commit.
9. When complete, open the workflow run and download the artifact named
   `rv-engine-windows-x64`.

The artifact is only the Rust helper DLL and header. It is not the full launcher.
