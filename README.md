# filescout

A command-line file search tool in C++20 for Linux: it walks a directory tree and prints every line that contains a given piece of text, in the style of `grep -rn`.

This is an academic portfolio project, built to practise concurrency, Linux development, algorithms and Qt. It is not meant as a replacement for tools like grep or ripgrep.

**Status:** the scanner, searcher and command-line interface are complete. The searcher performs multithreaded file search. The other components are single-threaded. Indexing and a Qt GUI are planned (see [Roadmap](#roadmap)).

## What this project demonstrates

- **Modern C++ with careful error handling.** The core code uses `std::filesystem` and `std::error_code` throughout and treats stream failures (including errors partway through reading a file) as results to report, not as crashes. If threads fail to start, the search still completes.
- **A clean split between library and interface.** The scanner and searcher never print or exit. All output and exit codes live in `main.cpp`, so the same library can later serve both the command line and a Qt GUI.
- **Unix-style behaviour.** Matches go to stdout, diagnostics go to stderr, and exit codes follow the `grep` convention, so the tool works in shell scripts.
- **Deliberate, documented trade-offs.** For example, how binary files are detected and what that misses (see [Skipped files](#skipped-files)).
- **Incremental development.** Small commits, one concern each, with the history showing the project growing step by step.

## Building

Requirements: Linux, a C++20 compiler and CMake 4.2 or newer. Built and tested with GCC 15.2 and CMake 4.2.3 on Ubuntu under WSL2.

```
git clone https://github.com/Sayber2th/filescout.git
cd filescout
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The executable is `build/filescout`.

### Timing breakdown

To see how long the main sections of the program take, turn on the `FILESCOUT_TIMING` option, which is off by default:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DFILESCOUT_TIMING=ON
cmake --build build
```

The timings are printed to stderr in milliseconds, so they don't mix with the results on stdout. CMake remembers the option in the build folder. To turn it off again, configure with `-DFILESCOUT_TIMING=OFF` and rebuild.

## Usage

```
filescout scan <folder>
filescout search <file or folder> <query>
```

**scan** prints the regular files under `<folder>`, one per line, sorted by path. Symlinks are not followed, so symlink loops cannot cause trouble.

**search** looks through a single file, or every regular file under a folder, for `<query>` and prints each matching line as `path:line:text`:

```
$ filescout search ~/notes hello
/home/omkar/notes/todo.txt:3:say hello to the team
/home/omkar/notes/ideas.txt:12:hello world example
```

- The query is plain text, not a regular expression, and matching is case-sensitive.
- Each matching line is printed once, even if the query appears in it several times.
- Line numbers start at 1. A trailing `\r` is removed from each line, so files with Windows line endings print cleanly.
- Folders or files that cannot be read are listed on stderr, and the search continues with the rest.
- If the program falls back to single-threaded search, it prints a message on stderr.

## Skipped files

filescout searches text only. A file is skipped, and not searched, if a NUL byte (`0x00`) appears in its first 4096 bytes. Skipped files are listed on stderr:

```
The following files are unsupported (binary or non-text encoding) and skipped:
/tmp/binary_test/nul_early.bin
/tmp/binary_test/utf16like.txt
```

What this covers and what it does not:

- Executables, images, archives and most other binary formats are skipped.
- UTF-16 and UTF-32 text is skipped too, because it contains NUL bytes for ordinary characters. Searching it would need decoding, which is not supported yet.
- Only the first 4096 bytes are checked, so a file whose first NUL byte comes later is treated as text and searched in full.

This differs from `grep`, which searches binary files and then prints "binary file matches". filescout never searches them, so a binary file containing the query is not reported as a hit. Skipping does not affect the exit code. Searching a project folder usually lists files from `.git` and `build`, so the list can be long. The full list is always printed, since filescout is a test and benchmark tool and has no output options.

## Multithreading

- Search runs on several threads, as many as the hardware reports, or 1 if it reports none.
- The threads are created for each search. A persistent pool is planned.
- Results are collected under a mutex and sorted, so output is the same from run to run.
- If only some of the requested number of threads can be started, the search continues with those.
- In case no thread was started due to failure, the program falls back to single-threaded search.
- Directory scanning is still single-threaded.

## Benchmark

Searching a directory first scans it, then searches each file for the query. This benchmarks the time for performing a search on a large directory of about 2.2 GB and compares the times for single-threaded and 12 thread multithreaded runs. For the 1 thread run the thread_count was temporarily edited to 1. The whole search command completes about 3.6 times faster with multithreaded file searching than with single-threaded searching. The directory search alone completes about 7.4 times faster than a single threaded run.

| Warm runs (median of 5) | Single-threaded | Multithreaded (12 threads) | Speedup|
|---|---|---|---|
|   Whole program|   2732 ms|   758 ms|   3.6x  |
|   Scan directory|   415 ms|   423 ms|   none (serial)  |
|   Search directory |   2304 ms|   312 ms|   7.4x|


- Data: Linux kernel source, 2.2 GB, about 98,000 files (commit a79543c10)
- Search query: mutex_lock, 25,295 matching lines
- Build: Release, Commit 02a63b9, GCC 15.2, using option FILESCOUT_TIMING=ON
- Machine: Asus TUF A15 with AMD Ryzen 7 7435HS, WSL2 with 12 processors and 8 GB ram
- Method: warm cache, median of 5 runs, output sent to /dev/null
- Caveat: the directory scan is still single-threaded and takes about 423 of 758 ms.

## Exit codes

| Code | Meaning |
|------|---------|
| 0 | `search`: at least one match and no errors. `scan`: completed with no errors. |
| 1 | `search`: no matches and no errors (this includes the case where files were skipped). |
| 2 | Any error: bad arguments, an empty query, an unreadable path, folders or files that could not be read, or entries that could not be identified. Reported even when matches were found. |

## Project layout

| File | Role |
|------|------|
| `src/scanner.hpp`, `src/scanner.cpp` | Walks a directory tree and collects files and problems. Never prints. |
| `src/searcher.hpp`, `src/searcher.cpp` | Searches one file or a list of files. Never prints. |
| `src/main.cpp` | Command-line parsing, output formatting and exit codes. |

## Roadmap

1. ~~Single-threaded scanner, searcher and CLI~~ (done)
2. Thread pool with per-file work units, benchmarks against the single-threaded version, ThreadSanitizer runs
3. Faster string search (Boyer-Moore or similar) and an inverted index saved to disk
4. Qt GUI with a search box, results list, file preview, progress and cancel
5. Automated tests, and benchmarks plus a demo in this README

There are no automated tests yet.

## License

MIT. See [LICENSE](LICENSE).
