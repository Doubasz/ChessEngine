# ChessEngine

[![CI](https://github.com/Doubasz/ChessEngine/actions/workflows/ci.yml/badge.svg)](https://github.com/Doubasz/ChessEngine/actions/workflows/ci.yml)
![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)
![CMake](https://img.shields.io/badge/CMake-3.20%2B-064F8C.svg)

A chess engine written from scratch in C++17, with an SDL2 desktop app to play against it or
against a friend, and a UCI interface to use it in any chess GUI. The engine has its own move generator, verified against the standard perft
positions, and an alpha-beta search that shows what it is thinking while it plays. It plays at
about **2000 Elo**.

| Playing against the bot | Hints and check |
|:---:|:---:|
| ![The bot thinking, with its best move shown as an arrow and its search statistics in a side panel](docs/images/bot-thinking.png) | ![A position with the king in check and the legal moves of the selected knight](docs/images/game.png) |


## Features

**Rules and move generation** (`src/core`)
- Complete rules: castling, en passant, promotions, check, checkmate, stalemate, and draws by the
  fifty-move rule, threefold repetition and insufficient material
- Zobrist hashing: each position has a 64-bit hash, updated with a few XORs per move
- 0x88 board, legal move generation with make/unmake, FEN import and export
- Move notation in UCI (`e2e4`, for engines) and standard algebraic notation (`e4`, `Nbd2`, `Qxf7#`, for people)
- About 12 million positions per second in perft (depth 6 from the start position in under 10 seconds)

**Search** (`src/search`)
- Negamax alpha-beta with iterative deepening, under a depth limit, a time limit or both
- Quiescence search on captures and a check extension, so exchanges and checks are not cut off halfway
- Transposition table: positions already searched, reached again by another move order or at the
  next move, are answered from a 16 MB table instead of searched again
- Move ordering: the best move from the table first, then MVV-LVA (most valuable victim, least
  valuable attacker) and killer moves
- Evaluation by material and piece-square tables, with a separate king table for the endgame
- Pawn structure: penalties for doubled and isolated pawns, and a bonus for passed pawns that
  grows as they get closer to promotion
- Mobility: a bonus for knights, bishops, rooks and queens that reach many squares, a penalty for
  boxed-in ones
- King safety before the endgame: a bonus for the pawns sheltering a castled king, a penalty for
  each file around it left without one
- Mate scores counted in moves, so it plays the fastest mate and delays its own
- Repeated positions scored as draws, so it avoids repetitions when winning and seeks them when losing

**UCI engine** (`src/uci`)
- Speaks the UCI protocol, so it plays in chess GUIs like Cute Chess, Arena or BanksiaGUI,
  against people or other engines
- Time management from the game clock (`wtime`/`btime`, increments, `movestogo`), fixed time,
  fixed depth or infinite analysis, and a configurable table size (`Hash` option)
- Rated about 2000 Elo, measured with cutechess-cli in games against Stockfish limited in strength
  (`UCI_LimitStrength`, `UCI_Elo`) at 60 seconds per game plus 0.6 seconds per move

**Desktop app** (`src/gui`)
- Play against the bot (easy, medium, hard) with either color, or against a friend on the same computer
- Live view of the bot's search: best move so far as an arrow on the board, evaluation, depth,
  positions searched and speed
- Click or drag-and-drop to move, legal move hints, last move and check highlights, promotion picker
- Move list of the game in standard algebraic notation, next to the board
- Undo and redo, board flipped when playing black
- The bot thinks on its own thread, so the window stays responsive while it searches


## Getting started

### Prerequisites

- A C++17 compiler: GCC 9+, Clang 10+ or MSVC 2019+
- CMake 3.20+ and Ninja
- For the desktop app only: SDL2, SDL2_image 2.6+ and SDL2_ttf 2.20+ (versions that ship CMake config files)

The engine, the command line tools and the tests need nothing else. GoogleTest is downloaded by
CMake at configure time.

<details>
<summary><b>Windows (MSYS2)</b></summary>

From an MSYS2 MinGW64 shell:

```sh
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja \
          mingw-w64-x86_64-SDL2 mingw-w64-x86_64-SDL2_image mingw-w64-x86_64-SDL2_ttf
```

Then add `C:\msys64\mingw64\bin` to your `PATH` to build from PowerShell.
</details>

<details>
<summary><b>Ubuntu / Debian</b></summary>

```sh
sudo apt install build-essential cmake ninja-build libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev
```

Ubuntu 24.04 or newer is needed for SDL2_image and SDL2_ttf versions with CMake support.
On older systems, build without the app: `-DCHESS_BUILD_GUI=OFF`.
</details>

<details>
<summary><b>macOS (Homebrew)</b></summary>

```sh
brew install cmake ninja sdl2 sdl2_image sdl2_ttf
```
</details>

### Build

```sh
git clone https://github.com/Doubasz/ChessEngine.git
cd ChessEngine
cmake --preset release
cmake --build --preset release
```

| Preset    | Build type | What it builds |
|-----------|------------|----------------|
| `release` | Release    | Everything, optimized. Use it to play. |
| `debug`   | Debug      | Everything, with debug info |
| `asan`    | Debug      | Engine and tests with AddressSanitizer and UBSan (Linux and macOS) |
| `ci`      | Release    | Engine and tests only, no SDL needed. Used by CI. |

Each preset builds into `build/<preset>/`.

### Run

```sh
cd build/release
./chess                 # the desktop app (chess.exe on Windows)
```

The app loads its images and font from the `sprites/` folder, which the build copies next to the executable.

| Control | Action |
|---|---|
| Click, or drag and drop | Select and move a piece |
| `←` / `→` | Undo / redo (against the bot, your move and its reply together) |
| `Esc` | Back to the menu |


## Playing in a chess GUI (UCI)

`chess-uci` is the engine for chess GUIs. In the GUI, add it as a new UCI engine:

- **Cute Chess**: Tools → Settings → Engines → `+`, command: the path to `chess-uci`
- **Arena**: Engines → Install New Engine, pick `chess-uci`, type UCI

On Windows with MSYS2, the GUI must find the MinGW DLLs: either add `C:\msys64\mingw64\bin` to your
`PATH`, or copy `libstdc++-6.dll`, `libgcc_s_seh-1.dll` and `libwinpthread-1.dll` next to `chess-uci.exe`.

It can also be driven by hand, one command per line:

```console
$ ./chess-uci
uci
id name ChessEngine
id author Zendef
option name Hash type spin default 16 min 1 max 1024
uciok
position startpos moves e2e4
go depth 6
info depth 1 score cp 10 nodes 24 nps 0 time 0 pv b8c6
...
info depth 6 score cp -35 nodes 144110 nps 1162177 time 124 pv d7d5
bestmove d7d5
quit
```

| Command | |
|---|---|
| `position startpos` / `position fen <fen>`, then `moves e2e4 ...` | Sets the position |
| `go depth N` / `go movetime MS` / `go infinite` | Searches to a depth, for a time, or until `stop` |
| `go wtime MS btime MS [winc MS binc MS] [movestogo N]` | Searches with a clock: about 1/30 of the remaining time plus most of the increment |
| `setoption name Hash value MB` | Size of the transposition table (1 to 1024 MB) |
| `isready`, `ucinewgame`, `stop`, `quit` | |


## Command line tools

**`bestmove`** searches a position and prints the progress of each depth, then the best move:

```console
$ ./bestmove --time 3000
depth 1  score +0.50  nodes 20  time 0 ms  nps 0  best b1c3
...
depth 6  score +0.00  nodes 117221  time 111 ms  nps 1056045  best b1c3
depth 7  score +0.35  nodes 981770  time 763 ms  nps 1286723  best e2e4
bestmove e2e4

$ ./bestmove --depth 5 "r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 4 4"
depth 1  score mate 1  nodes 55  time 0 ms  nps 0  best h5f7
bestmove h5f7
```

Options: `--depth N` (plies), `--time MS`, and a FEN (the start position if omitted).
Without a limit it searches for 5 seconds.

**`perft`** counts the leaf nodes of the move tree to a given depth, split by root move in the same format
as Stockfish's `go perft`:

```console
$ ./perft 5
b1c3: 234656
b1a3: 198572
...
Nodes searched: 4865609
```

`tools/perftDiff.py` compares that output with Stockfish move by move, to pinpoint a move generation bug.


## Testing

```sh
ctest --preset release
```

- **Unit tests** (GoogleTest, `tests/core`, `tests/search`, `tests/uci`): FEN parsing, attacks, move
  generation edge cases (pins, checks, castling rules, en passant), make/unmake, hashing, draws, SAN, game
  status, evaluation symmetry, pawn structure, mobility, king safety, mates found, tactics, the depth, time and stop limits of the search, the
  transposition table, the UCI commands and time management.
- **Perft regression tests**: node counts of the [six standard positions](https://www.chessprogramming.org/Perft_Results)
  at depth 4 or 5. Any move generation bug changes these numbers.

Every pull request is built and tested by GitHub Actions with GCC and Clang on Linux and MSVC on Windows.


## Project structure

```
src/
├── core/         Board, moves, move generation, FEN, SAN, perft. No dependencies.
├── search/       Evaluation and alpha-beta search, built on core
├── uci/          UCI protocol, for chess GUIs
├── gui/          SDL2 app: screens, drawing, bot thread
├── bestmove/     Command line search tool
└── perft/        Command line perft tool
tests/
├── core/         Unit tests of the rules
├── search/       Unit tests of the evaluation and search
├── uci/          Unit tests of the UCI commands and time management
└── CMakeLists.txt  GoogleTest setup and perft regression tests
sprites/          Piece images and font used by the app
tools/            Perft comparison script
```

The layers only depend downward: `gui` and `uci` → `search` → `core`. Everything outside `core` uses the
public `chess::Board` interface only, so the board representation can change without touching
the search or the app.


## How it works

**Board.** Squares are numbered in the 0x88 layout: `index = rank * 16 + file`, a 128-square array
where only half the squares are on the board. Moving off the board always sets bit `0x08` or `0x80`,
so one test, `(square & 0x88) != 0`, catches every move that leaves the board.

**Move generation.** Moves are generated for each piece, then each one is played, checked for
leaving the king attacked, and taken back. Only legal moves are returned. Moves are 4 bytes and
stored in a fixed size list, so generating moves never allocates memory.

**Search.** The bot searches depth 1, then 2, then 3, and so on, until it hits its limit. Each pass
starts with the best move of the previous one, which makes alpha-beta skip most of the tree. At the
end of each line it keeps playing captures until the position is quiet before evaluating it, so it
never judges a position in the middle of an exchange. If the time runs out in the middle of a depth,
that depth is dropped and the best move of the last complete one is played.

| Difficulty | Limit | Typical depth |
|------------|-------|---------------|
| Easy       | 2 plies | 2 |
| Medium     | 4 plies | 4 |
| Hard       | 3 seconds per move | 6 to 7 in the middlegame |


## Roadmap

- [x] Draw by threefold repetition and insufficient material
- [x] Zobrist hashing
- [x] Transposition table
- [x] UCI protocol, to play in GUIs like Arena or Cute Chess and against other engines
- [x] Move list in standard algebraic notation (SAN) in the app
- [x] Better evaluation: pawn structure, mobility, king safety
- [ ] Bitboard board representation


## Contributing

Work happens on short-lived branches off `main` (`feat/...`, `fix/...`, `refactor/...`), merged through
pull requests once CI passes. Commit messages follow [Conventional Commits](https://www.conventionalcommits.org/):
`feat(search): add quiescence search`, `fix(core): ...`, `test: ...`.


## Credits

- Piece-square tables from Tomasz Michniewski's
  [Simplified Evaluation Function](https://www.chessprogramming.org/Simplified_Evaluation_Function)
- Perft positions and node counts from the [Chess Programming Wiki](https://www.chessprogramming.org/Perft_Results)
- [DejaVu Sans](https://dejavu-fonts.github.io/) font, see `sprites/fonts/LICENSE`
