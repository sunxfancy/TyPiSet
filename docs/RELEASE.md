# Binary distribution

The Build and test workflow packages the full CLI on each GitHub-hosted runner. Windows uses ZIP. Linux and macOS use tar.gz to preserve executable permissions. Choose the CPU shown in the archive name. These are portable folders. Keep the adjacent resources when putting the folder on PATH.

- Linux builds use the runner's glibc and libstdc++. Use the same or a newer compatible distribution.
- macOS builds use the runner's deployment target and are not notarized.
- Windows builds use the OS ICU API and may require the Visual C++ runtime.
- Unix builds link ICU statically. Packages include Noto Serif SC and its license, PDF.js, notices, a quick start and the exact GitHub source revision.

## Test a build

Open the successful workflow run in Actions and download the package artifact for your platform. Extract the outer GitHub artifact first. Development archives include a commit suffix and expire after 14 days. Verify the inner archive with its adjacent checksum. For a release, compare the archive digest with its entry in SHA256SUMS.

```sh
sha256sum TyPiSet-*.tar.gz          # Linux
shasum -a 256 TyPiSet-*.tar.gz     # macOS
```

```powershell
Get-FileHash TyPiSet-*.zip -Algorithm SHA256
```

For local packaging use Python 3.11+, CMake 3.28+ and a fresh Release build. On Ubuntu install libicu-dev, then run from the repository root.

```sh
cmake -P tests/fonts.cmake
cmake -S . -B build-package -DCMAKE_BUILD_TYPE=Release -DTYPISET_STATIC_ICU=ON
cmake --build build-package --target typiset --parallel 4
python3 tools/package_release.py --build build-package --output build-package/packages --icu-license /usr/share/doc/libicu-dev/copyright
```

Use the matching ICU license from the Homebrew prefix on macOS. On Windows use the workflow's configure flags, build with `--config Release` and omit `--icu-license`. The packaging tool extracts the archive into a temporary directory, checks project initialization, exercises the preview server and exports a Chinese document without an explicit font path.

## Publish

1. Update the CMake project version in a reviewed commit. Check the test artifacts and confirm the release commit on main.
2. Push a tag named `vMAJOR.MINOR.PATCH` for that commit. Restrict creation of release tags to trusted maintainers in repository rules.
3. The tag workflow builds and tests all three archives. A version mismatch or failed check blocks publication. Only the release job gets write access. It verifies checksums and creates a GitHub Release with generated notes, all three archives and SHA256SUMS. It does not replace an existing release.
