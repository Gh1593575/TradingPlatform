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
