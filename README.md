# Smart PC Builder

A desktop PC-build planner with a **C++ engine** and a Python window. You pick 8 parts one step at a time. Parts that don't fit are locked and tell you why. When the build is done, it checks the power budget, warns about bottlenecks and suggests cheaper or faster swaps that you can apply with one click.

Course project for **Object Oriented Programming (IGS2930)**, Inha University, Spring 2026.

<p align="center"><img src="media/demo.gif" width="860" alt="Picking a full build and applying a suggestion"></p>

## What it does

- **Step-by-step build.** CPU → Motherboard → RAM → SSD → GPU → Cooler → Case → PSU.
- **Locked parts explain themselves.** "Socket AM4, your CPU needs AM5", "GPU is 342 mm, case fits 335 mm", "Need at least 792 W".
- **Change your mind anytime.** Go back to any step. Later parts that still fit are kept; the ones that don't are removed with a note saying why.
- **Live totals.** Price, power at full load vs. your PSU, and a performance score update with every pick.
- **Suggestions you can apply.** Warnings (GPU holding the CPU back, cooler too weak), savings (cheaper board, RAM or PSU) and upgrades within +$100. Every suggestion is checked first, so applying one never breaks the build.
- **Real parts.** 108 parts from an open dataset of PCPartPicker listings, with search and sorting.

## Screenshots

| Step 1: every CPU, sorted by performance | Search inside a step |
|:---:|:---:|
| <img src="media/start.png" width="420"> | <img src="media/search.png" width="420"> |
| **Locked parts show the reason** | **Change an earlier step: parts that no longer fit are removed, with a note** |
| <img src="media/locked_parts.png" width="420"> | <img src="media/changed_cpu.png" width="420"> |

<p align="center"><img src="media/suggestions.png" width="860" alt="Finished build with warnings, savings and upgrades"><br>
<em>Finished build: power budget, score, warnings, and savings or upgrades you can apply with one click</em></p>

## How it works

```
 data/parts/*.csv + data/prices.csv
                │
      ┌─────────┴─────────┐
      │    C++ engine     │   part classes, compatibility rules,
      │ build/pc_builder  │   power math, score, suggestions
      └───┬───────────┬───┘
          │           │
   console mode    JSON mode  ◄──── app/ui.py (customtkinter window)
  (type numbers)   (options / evaluate)
```

The **C++ engine is the only place the rules live.** The window asks it "which parts fit at this step?" (`options`) and "check this build" (`evaluate`) and just draws the answers. So the window and the engine can never disagree.

You can also use the engine on its own:

```bash
./build/pc_builder                       # interactive console
./build/pc_builder options 2 7           # boards that fit CPU #7 (JSON)
./build/pc_builder evaluate 7 4 6 9 13 3 10 3
./build/pc_builder report 7 4 6 9 13 3 10 3   # same check, as text
```

### OOP design

| Class | Role |
|---|---|
| `Component` (abstract) | Base for every part: id, name, price, power, performance tier. Each subclass overrides `category()` and `details()` |
| `CPU`, `Motherboard`, `RAM`, `SSD`, `GPU`, `Cooler`, `Case`, `PSU` | One class per part type, holding the specs that matter for fitting |
| `PCBuild` | The build in progress: totals, power with 25% headroom, performance score |
| `Database` | Loads the parts and prices from CSV (column order doesn't matter, Excel files work) |
| `CompatibilityChecker` | Every rule, each returning ok/locked plus a reason. A part is checked only against the steps before it |
| `Recommender` | Warnings, savings and upgrades. Every swap is re-checked with `CompatibilityChecker` before it's suggested |

### Compatibility rules

| Step | Locked when |
|---|---|
| Motherboard | Socket doesn't match the CPU |
| RAM | DDR4/DDR5 doesn't match the board |
| Case | Board is bigger than the case supports, GPU is too long, or the liquid cooler's radiator doesn't fit |
| PSU | Less than full load + 25%, or an ATX unit in a case that needs SFX |

## What changed from the first version

This started as a course project ([first version in the history](../../commit/0a19bdd)). Testing it turned up real bugs, which this version fixes:

- **The window and the engine had separate rules that disagreed.** The window allowed an ATX board in a Micro-ATX case, the engine rejected it, then read the next number as the case. The report showed a case the user never picked, or the engine hung. Now the rules exist only in C++.
- **Power totals didn't match.** The engine used fixed values for board, RAM and SSD power instead of the data, so about 24,000 part combinations were judged differently on the PSU step. Now every value comes from the data.
- **Crashes on bad input** (letters, out-of-range numbers, starting the engine from another folder). Now it gives clear errors.
- **Suggestions could break the build**, e.g. a DDR4 board for DDR5 RAM, or a CPU upgrade the PSU couldn't power. Now every suggestion is checked.

`tests/test_engine.py` guards against these coming back: it makes 300 random builds through the menus and checks the engine accepts every one, checks that forced-in locked parts are rejected, and checks that every suggestion keeps the build valid.

## Run it

You need a C++14 compiler (GCC 6+, Clang, or Visual Studio 2017+) and Python 3.9+.

```bash
# 1. Build the engine
cmake -B build && cmake --build build
#    or without CMake:   mkdir build && g++ -std=c++14 -O2 src/*.cpp -o build/pc_builder

# 2. Start the window
pip install -r app/requirements.txt
python app/ui.py

# Optional: run the tests
python tests/test_engine.py
```

**On Windows you can just double-click `run.bat`:** it builds the engine if needed, installs customtkinter and opens the window.

On Windows the engine is `build\pc_builder.exe` (or `build\Release\` with Visual Studio). The window finds either.

## The parts data

Parts come from the open **[PC Part Dataset](https://github.com/docyx/pc-part-dataset)** (MIT license, scraped from PCPartPicker). `tools/build_parts.py` picks 108 popular, priced parts and writes them in the app's format.

The dataset doesn't include everything the rules need, so a few values are filled in by hand in that script: CPU socket and max power, GPU board power, case clearances (max GPU length, radiator size, PSU size) and the performance tiers. **These are approximate.** Check the maker's specs before buying anything.

**Prices are from 2025-07-23** (the dataset's last update) and are shown in the app. To refresh them, monthly or each quarter:

1. Edit `data/prices.csv` in Excel or Google Sheets (only the price column).
2. Run `python tools/update_prices.py` to check the file and set today's date.
3. Commit `data/prices.csv` and `data/prices_date.txt`.

## Project layout

```
src/            C++ engine (components, database, compatibility, recommender, report, main)
app/ui.py       desktop window (customtkinter)
data/parts/     part specs, one CSV per category
data/prices.csv prices, the file you update
tools/          build_parts.py (data from the dataset), update_prices.py (price refresh)
tests/          test_engine.py
media/          screenshots and demo GIF
```

## What's next

- Live prices from a shop API instead of manual updates
- More rules: cooler height vs. case, M.2 slot count, CPU cooler socket support
- A web version, compiling the C++ engine to WebAssembly

## Tech

C++14 · CMake · Python · customtkinter · CSV data pipeline
