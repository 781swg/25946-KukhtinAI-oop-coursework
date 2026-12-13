<div align="center">

# ATM Simulator

### Demo bank accounts, cash and receipts in one app

`C++17` · `SDL2` · `SQLite` · `CMake` · `Google Test` · `Doxygen`

[Quick start](#quick-start) · [Demo](#demo) · [Architecture](#architecture) · [Database](#database) · [Tests](#tests-and-coverage) · [Doxygen](#doxygen)

[![ATM quality](https://github.com/781swg/25946-KukhtinAI-oop-coursework/actions/workflows/quality.yml/badge.svg?branch=main)](https://github.com/781swg/25946-KukhtinAI-oop-coursework/actions/workflows/quality.yml)

</div>

<p align="center">
  <img src="docs/images/client.png" alt="Client menu with balance, deposit, withdrawal and history" width="47%">
  <img src="docs/images/admin.png" alt="Admin menu with accounts, cards and cash cassettes" width="47%">
</p>

<p align="center"><sub>The client menu is on the left. The administrator menu is on the right.</sub></p>

## About

This is a course project about object-oriented programming. Clients can check a balance, add or take cash, and save receipts. An administrator can create clients, open accounts, issue cards and refill the ATM. The console and the SDL2 window use the same C++ code. SQLite keeps the data between runs.

## Quick start

Run these commands from the project folder. You need a C++17 compiler, CMake and SQLite 3.24 or newer. The window also needs SDL2.

### macOS

```bash
brew install cmake sdl2
cmake -S . -B build -DBUILD_ATM_MOCKUP=ON
cmake --build build --parallel
./build/atm_mockup
```

<details>
<summary>Linux (Debian or Ubuntu)</summary>

```bash
sudo apt update
sudo apt install build-essential cmake libsdl2-dev libsqlite3-dev
cmake -S . -B build -DBUILD_ATM_MOCKUP=ON
cmake --build build --parallel
./build/atm_mockup
```

</details>

<details>
<summary>Windows (PowerShell, Visual Studio 2022 and vcpkg)</summary>

Install the C++ tools for Visual Studio. Set `VCPKG_ROOT` to your vcpkg folder.

```powershell
& "$env:VCPKG_ROOT/vcpkg.exe" install sdl2:x64-windows sqlite3:x64-windows
cmake -S . -B build_windows -G "Visual Studio 17 2022" -A x64 `
  "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
  -DBUILD_ATM_MOCKUP=ON
cmake --build build_windows --config Release
.\build_windows\Release\atm_mockup.exe
```

Project checks run on macOS and Ubuntu.

</details>

<details>
<summary>Console mode</summary>

```bash
cmake -S . -B build_console -DBUILD_ATM_MOCKUP=OFF
cmake --build build_console --parallel
./build_console/atm_simulator
```

Choose `1` for the client or `2` for the administrator. Type `y` to confirm an action.

</details>

| Demo data on the first run | Value |
| --- | --- |
| Card number and PIN | `0001` and `1234` |
| Admin password | `123` |
| Account balance | 1000 RUB |
| Cash notes | 20 × 100 RUB, 10 × 500 RUB, 3 × 1000 RUB |

## Demo

Start with a separate database on macOS or Linux:

```bash
atm_demo_dir="$(mktemp -d)"
./build/atm_mockup "$atm_demo_dir/atm_state.sqlite3"
```

### Client

| Step | Action | Expected result |
| --- | --- | --- |
| Sign in | Choose `CLIENT`. Enter card `0001` and PIN `1234`. | `BALANCE` shows **1000 RUB** |
| Deposit | Choose `DEPOSIT`. Drag one 100 note and one 500 note to `CASH`. Press `CONTINUE` and `CONFIRM`. | The balance is **1600 RUB** |
| Withdraw | Choose `WITHDRAW`. Enter `600` and confirm. Press `TAKE CASH`. | The ATM gives two notes, 100 and 500. The balance is **1000 RUB**. |
| Save a receipt | Go to `HISTORY`. Open the receipt for the deposit and choose `SAVE TXT`. | The receipt shows **1600 RUB** after the deposit. Its file is `receipts/receipt_1.txt` next to the database. |
| Cancel | Start a withdrawal for 500 and press `CANCEL` on the next screen. | The balance stays at 1000. The history shows `Cancelled`. |
| Restart | Return the card and close the app. Run the same command with the same database path. | The balance is 1000 and the history still has three records. |

<p align="center">
  <img src="docs/images/role.png" width="290" alt="Start screen with client and administrator buttons">
  <img src="docs/images/receipt.png" width="290" alt="Deposit receipt with the saved balance">
</p>

### Administrator

Return the card and choose `ADMINISTRATOR`. Enter `123`. Use `NEW CLIENT`, then `OPEN ACCOUNT` and `ISSUE CARD`. Write down the numbers shown on the screen. Sign out and use the new card. The account starts with a zero balance and an empty history.

With `REPLENISH`, add one 100 RUB note. The ATM has 100 RUB more cash. The client account stays at zero.

## Architecture

<p align="center">
  <img src="docs/diagrams/classes.svg" width="660" alt="Class diagram for the interface, ATM, bank and transactions">
</p>

| Part | Job |
| --- | --- |
| [SDL2 view](app/atm_view.cpp) and [controller](my_lib/atm_interface.h) | Draw screens, read input and move between screens |
| [ATM](my_lib/atm.h) | Manage sessions, check access, run actions and save the result |
| [Bank](my_lib/bank.h) | Keep clients, accounts, cards and operation numbers |
| [Transaction](my_lib/transaction.h) | Define the common interface used by deposits and withdrawals |
| [SQLiteStore](my_lib/sqlite_store.h) | Load and save bank data and cash with SQLite |

The project uses the **Command pattern**. `DepositTransaction` and `WithdrawTransaction` extend the base class `Transaction`. The ATM calls the virtual function `apply` through a reference to that class. The selected command checks and moves the money. The ATM manages the session and saves the result.

```mermaid
flowchart TD
    A["Enter a withdrawal amount"] --> B{"Confirm"}
    B -->|Cancel| C["Keep the balance and save the result"]
    B -->|Yes| D["Check the balance and find the exact notes"]
    D -->|Available| E["Update the account and cash"]
    D -->|Unavailable| F["Keep the balance and save the reason"]
    C --> G["Save in one SQLite transaction"]
    E --> G
    F --> G
    G -->|Saved| H["Show the result"]
    G -->|Write error| I["Keep the old state and show the error"]
```

The [cash algorithm](my_lib/transaction.cpp) tries the available notes of 1000, 500 and 100 RUB. It may refuse a request even when the ATM has enough money in total. For example, it cannot give 500 RUB if it only has one 1000 RUB note.

## Database

The default path is `data/atm_state.sqlite3` next to the executable. Pass another path as the first argument to use a separate database. Use the same path to open it again later.

The database has six tables. [The SQL schema is here.](my_lib/schema.sql)

| Table | Data |
| --- | --- |
| `clients` | Client numbers and names |
| `accounts` | Owners and account balances |
| `cards` | Linked accounts, demo PINs and failed PIN tries |
| `cassettes` | Note values and counts |
| `operations` | Operation history and receipt data |
| `metadata` | Database revision and the next operation number |

SQLite saves the balance, history and notes together. A failed write is rolled back. If another open copy has already saved new data, restart the older copy before writing from it.

On the first run, a new database can import a matching legacy file, such as `atm_state.txt` next to `atm_state.sqlite3`. New writes go to SQLite. The program can still save receipts as text files. Use demo PINs and test data for this project.

## Project structure

```text
app/              console app and SDL2 window
my_lib/           bank model, UI controller and SQLite storage
tests/core/       bank rules and database tests
tests/interface/  controller and SDL2 tests
tests/scenarios/  full user flows and error cases
docs/             project overview, diagrams and screenshots
reports/          saved test and coverage results
tools/            report generator
```

## Tests and coverage

The [test summary](reports/verification.md) has the latest saved numbers for Google Test, demo scenarios and code coverage.

```bash
cmake -S . -B build_tests -DBUILD_TESTS=ON -DBUILD_ATM_MOCKUP=ON
cmake --build build_tests --parallel
ctest --test-dir build_tests --output-on-failure
```

For the full report, use CMake 3.21 or newer, Clang, Python 3, Doxygen, Graphviz and the LLVM coverage tools. On macOS, install Doxygen and Graphviz with Homebrew. On Linux, add `-DCMAKE_CXX_COMPILER=clang++` when you configure the build.

```bash
cmake -S . -B build_quality -DBUILD_TESTS=ON -DBUILD_ATM_MOCKUP=ON \
  -DENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build_quality --target report --parallel
```

Find the test report at `build_quality/report/report.html`, the line coverage at `build_quality/report/coverage/index.html`, and the full archive at `build_quality/quality_artifacts.zip`. [GitHub Actions](https://github.com/781swg/25946-KukhtinAI-oop-coursework/actions/workflows/quality.yml) runs the full check and saves the archive.

## Doxygen

Doxygen reads short English comments from `app/` and `my_lib/`. They explain the main classes, cash actions, and database writes. The reference also lists other functions with their signatures.

Install Doxygen and Graphviz. Run these commands to build the docs without building the app:

```bash
cmake -S . -B build_docs
cmake --build build_docs --target docs
```

Open `build_docs/docs/html/index.html` to see the class pages, function details and diagrams. CMake creates a Doxyfile from [Doxyfile.in](Doxyfile.in). The project overview comes from [docs/overview.md](docs/overview.md). The full test report also reads the class summaries from the generated XML.

To share the documentation on its own, build the ZIP archive:

```bash
cmake --build build_docs --target docs_archive
```

Unpack `build_docs/atm-documentation.zip` and open `html/index.html` in a browser. The documentation works offline.
