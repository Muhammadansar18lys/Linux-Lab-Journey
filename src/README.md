# Linux System Administration and Process Management Toolkit

Operating Systems – Major Project (C++ on Ubuntu Linux)

## Files

| File        | Purpose                                                          |
|-------------|------------------------------------------------------------------|
| `main.cpp`  | The complete menu-driven toolkit (all 7 modules + option 8)      |
| `helper.cpp`| Separate program that the toolkit starts with `exec()`           |
| `Makefile`  | Builds both programs                                             |

## Requirements

* Ubuntu Linux (20.04 / 22.04 / 24.04) or any Linux distribution
* `g++` (install with `sudo apt install build-essential`)
* Standard tools: `ps`, `pgrep`, `lscpu`, `free`, `df`, `uptime`, `stat` (installed by default)

## Build

```bash
make
```

or manually:

```bash
g++ -Wall -Wextra -std=c++17 -o toolkit main.cpp
g++ -Wall -Wextra -std=c++17 -o helper  helper.cpp
```

`helper` must be in the same directory as `toolkit` (it is the program run by
`exec()` in Module 5, option 4, and in the Integration Challenge).

## Run

```bash
./toolkit
```

All file operations are restricted to the directory from which the toolkit is
started (absolute paths, `~` and `..` are rejected).

## Files created while running

| Path                       | Created by                                   |
|----------------------------|----------------------------------------------|
| `toolkit_log.txt`          | Execution Log – every operation, with time   |
| `backup/`                  | Automatic Backup and Integration step 8      |
| `reports/`                 | System Health Report                         |
| `StudentRecords/student.txt` | Integration Challenge                      |

## Menu

```
1. System Information
2. Process Monitoring
3. File and Directory Management
4. Process Creation (fork)
5. Process Execution (exec)
6. Process Termination and Synchronization
7. File Permissions Management
8. Advanced Features   (7 challenge features + Integration Challenge)
9. Exit
```
