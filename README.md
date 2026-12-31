# CM2005 Trading Platform (OOP midterm)

## Build & run
Put `20200601.csv` (the market data) in `data/20200601.csv`, then:

    # bash / Git Bash / MSYS2
    g++ -std=c++17 -O2 -Isrc -o trading src/main.cpp src/*/*.cpp
    ./trading

    # Windows PowerShell (does not expand *.cpp for g++)
    g++ -std=c++17 -O2 -Isrc -o trading.exe (Get-ChildItem src -Recurse -Filter *.cpp).FullName
    .\trading.exe

In VS Code: **Ctrl+Shift+B** runs the "Build TradingPlatform" task (`.vscode/tasks.json`).
Always run the program from the project root so `data/...` paths resolve.

(or use the included `CMakeLists.txt`). The program creates `data/users/` and these files itself:
`data/users/USERS_REGISTER.CSV`, `data/users/USERS_WALLET.CSV`, `data/users/USERS_WALLET_LOG.CSV`, `data/users/USERS_TRADING.CSV`.

## Template files to DELETE from your project
`MerkelMain.cpp/.h`, `Wallet.cpp/.h` (old versions), `OrderBook.cpp/.h` (old versions),
`CSVReader.*`, `OrderBookEntry.*`, `main.cpp` - replace them all with the files here.
Matching logic, `printHelp`, `printMarketStats`, `gotoNextTimeframe` etc. are removed on purpose.

## Where each task lives
| Task | Files |
|------|-------|
| 1 OHLC | `OHLCEntry`, `OHLCTable`, `OrderBook::getOrders`, `DateTimeUtils`, `TradingApp::showOHLC` |
| 2 Users | `User.h`, `UserManager`, `TradingApp::registerUser/login/resetPassword` |
| 3 Wallet/history | `Wallet`, `TradingLog`, `TradingApp::placeOrder/deposit/withdraw/showRecentTrades/showActivityStats` |
| 4 Simulation | `Simulator`, `TradingApp::runSimulation` |
| 5 Menu/validation | `TradingApp`, `InputHelper` |
| Support | `CSVReader`, `CSVWriter`, `OrderBookEntry`, `main.cpp` |

## Design decisions (useful for the report)
* **Single USDT wallet balance.** `USERS_WALLET.CSV` holds `username,balance`. Trades quoted in BTC are
  converted to USDT with the dataset's mean BTC/USDT price (`OrderBook::getUsdtValue`).
* **Trade cash effect (simplification).** A bid spends `price*amount` (needs enough funds); an ask credits it.
  Asset holdings per coin are not tracked.
* **Files.** `USERS_TRADING.CSV` columns 1-5 match the market CSV; extra columns: username, source
  (MANUAL/SIM), value_usdt, balance_after. `USERS_WALLET_LOG.CSV` logs every balance change.
* **Passwords** are stored as `std::hash<std::string>` values (as required). This is not cryptographically
  secure; a real system would use a salted slow hash (bcrypt/argon2). Mention as a limitation.
* **Duplicate check:** registration is refused if the e-mail already exists (stricter than e-mail + name).
* **Password reset:** username + e-mail + full name must all match the stored record.
* **Simulation prices:** per product, reference = dataset mean price with a +/-1%/day random walk; asks sit
  0.2%-1.2% above it, bids 0.2%-1.2% below. Trade size is picked by value (50-500 USDT).
* **Date gap (2020 vs 2026):** simulated dates continue the dataset timeline (day after the last record,
  then 5 consecutive days; later runs continue after the previous simulated day). Manual trades use the real
  system time. Empty OHLC buckets are skipped, so the gap does not produce empty rows.
* **Insufficient funds in simulation:** the plan's shortfall is calculated first; the user can deposit it,
  run anyway (unaffordable bids are skipped and listed), or cancel.
* **Input robustness:** `InputHelper` re-prompts until input is valid (menu ranges, positive finite numbers,
  dates, y/n); `UserManager` validates name/e-mail/password; CSV-breaking commas are rejected; EOF is handled.


## Code Analysis

### 1. Programmer Level Assessment
**Verdict:** Strong **intermediate / junior-to-mid-level C++ developer** (or a high-performing CS undergraduate implementing a structured OOP specification).

**Strengths showing solid engineering maturity:**
- Clean 5-module layered architecture (`app/`, `io/`, `market/`, `trading/`, `users/`) with single-responsibility classes and no global mutable state.
- Modern C++17 idioms: `std::optional`, `std::unique_ptr`, `std::filesystem`, `std::chrono`, `enum class`, `static constexpr`, `explicit`, default member initializers, and RAII / Rule of Zero.
- Performance and algorithmic awareness: `entries.reserve(EXPECTED_MARKET_ROWS)` for the ~1M-row market CSV, `std::move` string construction, product-indexed `OrderBook` (`std::map<std::string, std::vector<OrderBookEntry>>`), `std::inplace_merge` instead of re-sorting the entire book, single-pass stats in `OrderBook`, cached `TradingLog`, and Howard Hinnant's proleptic Gregorian calendar math (`daysFromCivil` / `civilFromDays`) with strict `%n` trailing-character and round-trip date validation.
- Defensive engineering: full-token `std::stoi`/`std::stod` parsing (`parseStrict` template), `std::isfinite` checks, `BALANCE_EPSILON` (`1e-9`) floating-point tolerance and negative-dust cleanup in `Wallet`, persist-before-caching in `UserManager::registerUser` and `TradingLog::append`, a generic failure message on password reset to avoid leaking which field differed, CSV-breaking comma rejection, and clean EOF handling (`InputStreamClosed`).

**Limitations reflecting intermediate / academic scope (vs. senior production C++):**
- Flat CSV persistence rewritten in full (`CSVWriter::writeAll`) without atomic writes, file locking, or an embedded database.
- Non-cryptographic `std::hash<std::string>` password hashing (explicitly driven by the assignment brief rather than a salted slow hash such as bcrypt or Argon2).
- `OrderBook::getOrders` still scans a product's full vector linearly rather than binary-searching sorted timestamps.
- C-style `std::sscanf` / `std::snprintf` mixed with C++ streams and no automated unit test suite in the repository.

### 2. Codebase Size & Function Count
Across `src/`: **28 files**, **2,818 lines**, **14 classes**, **7 structs** (5 top-level: `User`, `TradeRecord`, `ActivityStats`, `WalletLogEntry`, `SimulationResult`, plus nested private `OrderBook::PriceStats` and file-local `CalendarTime`), and **1 scoped enum** (`OrderBookType`).

There are **113 functions/methods** total (plus **7 inline lambdas**):
- **1** free entry function (`main`) + **3** file-local helpers (`parseStrict`, `formatUsdt`, `splitEpoch`)
- **9** user-defined constructors (4 marked `explicit`)
- **63** instance member functions
- **37** static member functions

| Module / Class | Free / Local | Constructors | Instance Methods | Static Methods | Total |
| :--- | :---: | :---: | :---: | :---: | :---: |
| `main.cpp` | 1 | 0 | 0 | 0 | 1 |
| `InputStreamClosed` (`app/`) | 0 | 1 | 0 | 0 | 1 |
| `InputHelper` (`app/`) | 1 | 0 | 0 | 8 | 9 |
| `TradingApp` (`app/`) | 1 | 1 | 23 | 1 | 26 |
| `CSVReader` (`io/`) | 0 | 0 | 0 | 5 | 5 |
| `CSVWriter` (`io/`) | 0 | 0 | 0 | 4 | 4 |
| `DateTimeUtils` (`io/`) | 1 | 0 | 0 | 7 | 8 |
| `OHLCEntry` (`market/`) | 0 | 1 | 2 | 0 | 3 |
| `OHLCTable` (`market/`) | 0 | 0 | 3 | 1 | 4 |
| `OrderBook` (`market/`) | 0 | 1 | 9 | 0 | 10 |
| `OrderBookEntry` (`market/`) | 0 | 1 | 0 | 4 | 5 |
| `Simulator` (`trading/`) | 0 | 1 | 3 | 2 | 6 |
| `TradingLog` (`trading/`) | 0 | 1 | 5 | 2 | 8 |
| `Wallet` (`trading/`) | 0 | 1 | 10 | 0 | 11 |
| `UserManager` (`users/`) | 0 | 1 | 8 | 4 | 13 |
| **Total** | **4** | **9** | **63** | **37** | **113** |

The **7 inline lambdas** appear in `InputHelper::readIntInRange`, `InputHelper::readPositiveDouble`, `InputHelper::toUpper`, `InputHelper::toLower`, `Simulator::generatePlan`, `UserManager::usernameExists`, and `UserManager::emailExists`.

### 3. How Everything Is Drawn (UI & Rendering)
The program uses a pure **text-based console / CLI interface** with no graphics or GUI library (no Qt, SDL, ImGui, OpenGL, or ncurses). All output is written via `std::cout` / `std::ostream` and formatted with `<iomanip>`.

- **State-machine menu loop (`TradingApp::run`)**: Switches between `guestMenu()` (4 options) and `userMenu()` (11 options with a live header displaying the username and 2-decimal USDT balance) based on `bool loggedIn`. Unexpected `std::exception` errors are caught so the user returns to the menu safely; `InputStreamClosed` propagates to `main()` for a clean exit.
- **Formatted ASCII tables** built with `std::left`, `std::right`, `std::setw(...)`, `std::fixed`, `std::setprecision(...)`, `std::string(N, '-')` dividers, and `std::defaultfloat` resets:
  - **OHLC table** (`OHLCTable::print(std::ostream&)`): 82 chars wide, 8-decimal prices, stream-injected for testability.
  - **Trade table** (`TradingApp::printTradeTable`): 94 chars wide, 8-decimal price and amount, 2-decimal USDT value, and `USER`/`SIM` source label.
  - **Activity stats table** (`TradingApp::showActivityStats`): 64 chars wide, per-product breakdown with a `TOTAL` footer row.
  - **Wallet history table** (`TradingApp::showWalletHistory`): 82 chars wide, last 10 ledger entries with timestamp, type, signed amount, balance after, and note.
- **Interactive prompts**: Blocking validation loops in `InputHelper` (`readLine`, `readNonEmpty`, `readIntInRange`, `readPositiveDouble`, `confirm`) paired with domain-specific prompts in `TradingApp` (`promptProduct`, `promptDateTime`, `promptDateRange`, `promptValidatedText`, `promptNewPassword`).

### 4. Techniques Used
- **OOP & Architecture**: Encapsulation, composition (`TradingApp` owns `OrderBook`, `UserManager`, `TradingLog`, and `std::unique_ptr<Wallet>`), custom exception inheritance (`InputStreamClosed : public std::runtime_error`), static utility classes, and dependency injection via `std::ostream&` (`OHLCTable::print`) and const references (`Simulator`).
- **Modern C++17**: `std::optional` for optional date filters and menu defaults, `std::unique_ptr` for session-scoped wallet lifetime, `std::filesystem::create_directories`, `std::chrono::system_clock`, `enum class`, `static constexpr`, `explicit`, lambdas, default member initializers, range-based `for`, and RAII.
- **Algorithms & Data Structures**: `std::vector::reserve`, `std::map`/`std::set`, `std::stable_sort` + `std::inplace_merge`, Howard Hinnant civil-date epoch math (`daysFromCivil` / `civilFromDays`), integer-division time bucketing (`anchor + ((t - anchor) / interval) * interval`), Mersenne Twister random-walk + spread simulation (`std::mt19937_64`, `std::random_device`, `std::uniform_real_distribution`), and running-minimum shortfall calculation (`Simulator::calculateShortfall`).
- **Validation, Resilience & Persistence**: Full-token numeric parsing (`parseStrict`), `std::isfinite` checks, `BALANCE_EPSILON` tolerance, skipping malformed CSV rows while logging counts, persist-before-memory writes in `UserManager::registerUser` and `TradingLog::append`, a `std::function` validator callback in `TradingApp::promptValidatedText`, and `std::hash<std::string>` password hashing.

### 5. Constructors, Destructors & Special Member Functions
There are **9 user-defined constructors** across the codebase:

| Class | Signature | Notes |
| :--- | :--- | :--- |
| `InputStreamClosed` | `InputStreamClosed()` | Calls `std::runtime_error("Input stream closed")` base constructor. |
| `TradingApp` | `TradingApp()` | Initializes `OrderBook(MARKET_FILE)`, throws if empty, merges saved trades from `TradingLog`. |
| `OHLCEntry` | `OHLCEntry(long long startEpoch, double firstPrice)` | Member initializer list sets `bucketStart`, `open`, `high`, `low`, and `close`. |
| `OrderBook` | `explicit OrderBook(const std::string& marketFile)` | Loads CSV via `CSVReader::readCSV` and computes products, mean prices, and time span in one pass. |
| `OrderBookEntry` | `OrderBookEntry(double, double, std::string, std::string, OrderBookType, std::string = "dataset")` | Member initializer list with default username `"dataset"`. |
| `Simulator` | `Simulator(const OrderBook&, TradingLog&)` | Stores book/log references and seeds `std::mt19937_64` from `std::random_device`. |
| `TradingLog` | `explicit TradingLog(const std::string& logFile = "data/users/USERS_TRADING.CSV")` | Stores log CSV path and loads cached records via `load()`. |
| `Wallet` | `explicit Wallet(const std::string&, const std::string& = ..., const std::string& = ...)` | Loads user balance from CSV; writes a `0` row if none exists. |
| `UserManager` | `explicit UserManager(const std::string& file = "data/users/USERS_REGISTER.CSV")` | Stores path and immediately calls `load()` to populate memory. |

- **Compiler-generated default constructors**: `OHLCTable`, the stateless utility classes (`InputHelper`, `CSVReader`, `CSVWriter`, `DateTimeUtils`), and the plain aggregate structs (`User`, `TradeRecord`, `ActivityStats`, `WalletLogEntry`, `SimulationResult`, `OrderBook::PriceStats`).
- **Destructors & Rule of Zero**: There are **0 custom destructors, copy constructors, move constructors, or assignment operators**. All resources are managed automatically via RAII (`std::unique_ptr<Wallet>` released via `wallet.reset()` on logout, STL containers, and scoped `std::ifstream` / `std::ofstream` objects).
