# Vespera Duplicate Scanner

A fast, read-only C++17 terminal utility that recursively calculates SHA-1 for every regular file beneath a starting directory, identifies confirmed duplicate contents, optionally saves a machine-readable JSON report, and displays results through `less`.

## Features

- Recursively scans regular files, including hidden files.
- Calculates SHA-1 for **every discovered regular file** (no size-only hash skipping).
- Uses OpenSSL EVP and a 2 MiB streaming buffer; files are never loaded wholly into RAM.
- Confirms matching hash-and-size candidates with byte-for-byte comparison.
- Skips symbolic links rather than following them.
- Reports full absolute paths.
- Lamer-style terminal progress on interactive stderr; no animation when redirected and respects `NO_COLOR`.
- Saves versioned UTF-8 JSON as `duplicates_found.txt` in the directory from which the program was launched.
- Writes reports through a temporary file and rename to avoid leaving a partially written final report.
- Never deletes, moves, renames, or modifies scanned files.

## Dependencies

- C++17 compiler (GCC 9+ or Clang 10+ recommended)
- CMake 3.16+
- OpenSSL development headers/library (`libssl-dev` on Ubuntu)
- `less`

Ubuntu/Debian:

```zsh
sudo apt install build-essential cmake libssl-dev less
```

## Automatic installation

The source package includes `install.sh` and `uninstall.sh`.

From the extracted project directory, run:

```zsh
./install.sh
```

The installer builds the optimized executable, runs the test suite, and installs the command here:

```text
~/.local/bin/vespera-duplicate-scanner
```

Project source, build files, and documentation are kept under `~/.local/share/` so `~/.local/bin/` contains only the executable. The installer does not require root for the application install. If build dependencies are missing on Ubuntu/Debian, it offers to install them through `apt`.

If `~/.local/bin` is not already in your ZSH `PATH`, the installer prints the exact line to add to `~/.zshrc`:

```zsh
export PATH="$HOME/.local/bin:$PATH"
```

Then reload the shell:

```zsh
source ~/.zshrc
```

Uninstall:

```zsh
./uninstall.sh
```

The uninstaller asks for confirmation and removes only the installed executable, application source/build directory, and application documentation. It does **not** delete scan reports (`duplicates_found.txt`) or any scanned files.

## Manual build (optional)

```zsh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The manually built executable is `build/vespera-duplicate-scanner`.

## Usage

Scan the current working directory:

```zsh
./build/vespera-duplicate-scanner
```

Scan a different directory:

```zsh
./build/vespera-duplicate-scanner "/path/to/scan"
```

The report, if requested, is always saved in the **launch directory** as `duplicates_found.txt`, not inside the scanned directory.

The prompt defaults to Yes when Enter is pressed:

```text
Do you want to save the results to a file? [Y/n]
```

When standard input is not a terminal, the program does not prompt or save automatically.

## Saved report contract

The `.txt` extension contains UTF-8 JSON, not terminal-formatted text. Its format identifier is `vespera-duplicate-report`, schema version `1`. See [`REPORT_READER_CONTRACT.md`](REPORT_READER_CONTRACT.md) for the future-Apostle integration specification, validation rules, and safety requirements.

Top-level JSON fields:

- `format`
- `version`
- `algorithm`
- `scan_complete`
- `duplicate_groups`

Each group contains `group_id`, `sha1`, `size_bytes`, and a `files` array of absolute paths.

## Correctness and limitations

- All discovered regular files are hashed, including files whose sizes are unique.
- Same-size, same-SHA-1 candidates are compared byte-for-byte before being reported.
- Files whose size or modification timestamp changes during hashing are excluded and counted as changed.
- Permission-denied or unreadable files are counted and skipped; the scan can still complete with those exceptions reported in the summary.
- Directory traversal skips permission-denied entries where the filesystem iterator permits it.
- Symbolic links are not followed.
- SHA-1 is used for compatibility with the requested `sha1sum` workflow, not as a modern security primitive.
- The tool is read-only. A future management utility must revalidate every path and file immediately before performing any operation.

## License

MIT. See `LICENSE`.
