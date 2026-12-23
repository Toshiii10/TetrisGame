# Tetris in C++ — After Hours Arcade

## Native C++ version

The main game is now a native Windows desktop application written in C++17 with Win32 and GDI. It needs no third-party graphics libraries or internet connection.

Build and test using the installed Visual Studio C++ Build Tools:

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1 -Test
.\build\Tetris.exe
```

Or build and launch with `powershell -ExecutionPolicy Bypass -File .\build.ps1 -Run`.

Press Enter to start. Arrow keys move and rotate, Z rotates counterclockwise, Space drops, C or Shift holds, and P or Escape pauses. The game automatically pauses when you switch windows. Click Restart twice to abandon an active run. Line-clear sound can be toggled in the header.

The best score is saved to `%LOCALAPPDATA%\AfterHoursTetris\best.txt`. The window resizes with its aspect ratio preserved. The executable uses the static C++ runtime.

Source files:

- `src/main.cpp`: native window, graphics, controls, timing, sound, and score storage.
- `src/tetris.hpp`: C++ rules, collision, rotation, hold, seven-piece bag, and scoring.
- `src/tests.cpp`: nine test groups, including 5,000 mixed-play actions.
- `build.ps1`: automatic compiler discovery, build, optional tests and launch.
- `CMakeLists.txt`: alternative CMake IDE/build support (Windows only).

For CMake from a developer terminal:

```powershell
cmake -S . -B out
cmake --build out --config Release
ctest --test-dir out -C Release --output-on-failure
.\out\Release\Tetris.exe
```

## Earlier browser prototype

The HTML/CSS/JavaScript files remain as a reference; the C++ build uses only `src/`.

Open `index.html` in your browser to play. No installation or build required. Fonts use Google Fonts when online; system fonts work offline.

Stack the seven tetrominoes and clear complete rows. The game speeds up every ten lines. A landing outline shows where your piece will fall, and your best score is saved in this browser when storage is available.

| Key | Action |
| --- | --- |
| Left / Right | Move |
| Up / X | Rotate clockwise |
| Z | Rotate counterclockwise |
| Down | Soft drop |
| Space | Hard drop |
| C / Shift | Hold or swap piece (once per drop) |
| P / Escape | Pause or resume |
| Enter | Start, resume, or play again |

Touch controls appear on narrow screens. Sound can be toggled in the header. Switching away from the game automatically pauses it. Restart asks for a second click to protect your current run.

Line scores: 100 / 300 / 500 / 800 × the current level for one / two / three / four lines. Consecutive line clears earn combo bonuses. Soft drops earn one point per row; hard drops earn two. Pieces use a shuffled seven-piece bag, wall/floor kick offsets, and a 450 ms lock delay with up to fifteen movement resets.

Run rule checks with Node.js:

```sh
node --test engine.test.js
```

Files: `engine.js` contains game rules; `game.js` handles rendering, input, audio, and storage; `style.css` contains the responsive layout.
