# Chess

A chess game with a built-in AI opponent, written from scratch in C++ and rendered with OpenGL 3.3. Drag and drop pieces to play against a bot that searches up to depth 10 using iterative deepening, alpha-beta pruning, and quiescence search.

## Features

**Game**
- Full piece movement, including castling, en passant, and pawn promotion (auto-queens)
- Legal move validation (you can't leave your king in check)
- Checkmate, stalemate, and threefold repetition detection (Zobrist hashing)
- Drag and drop piece movement with dots showing legal destination squares
- Last move highlighting and a red highlight on a king in check
- Evaluation bar that smoothly animates next to the board
- Play as White or Black, and press **F** to swap sides and restart

**AI**
- Negamax search with alpha beta pruning
- Iterative deepening (up to depth 10) with a time limit per move (1500 ms or 1.5 seconds by default)
- Quiescence search to avoid the horizon effect on captures
- Move ordering using MVV-LVA (most valuable victim, least valuable attacker), with promotions prioritized
- Previous iteration's best move is searched first at the root
- Early exit when a forced mate is found
- Random tie-breaking between equally ordered moves, so games don't repeat
- Runs on a background thread against a snapshot of the board, so the UI never freezes, and the search can be cancelled instantly (e.g. when switching sides)

**Evaluation**
- Material plus piece-square tables
- Tapered king evaluation that blends a middlegame and endgame table based on remaining material

## Controls

| Input | Action |
|---|---|
| Left mouse (hold) | Pick up a piece and show its legal moves |
| Left mouse (release) | Drop the piece on a square to move |
| `F` | Switch sides and restart the game |

## Project Structure

```
.
├── main.cpp            # Entry point and main loop
├── engine.h / .cpp     # Board state, rules, input, rendering, evaluation
├── bot.h / .cpp        # Search: negamax, quiescence, move generation, make/undo
├── util.h              # Shader/texture helpers and logging
└── resources/
    ├── main.vert       # Vertex shader
    ├── main.frag       # Fragment shader (tinting, legal-move dots, solid rects)
    ├── Chess_Boards_32x32.png
    └── Chess_Pieces_32x32.png
```

## How It Works

**Engine** (`engine`) owns the board (an 8x8 grid of `pieceOnBoard*`), turn order, move validation, and the OpenGL rendering. Pieces and board tiles are drawn as textured quads from sprite atlases, and a single shader handles textures, highlight tints, legal-move dots, and solid-color rectangles (used for the eval bar).

**Bot** (`bot`) keeps its own private copy of the engine (`sim`). Before each search, `snapshot()` deep-copies the real board into it, so the search thread can freely make and unmake moves without touching the game the player sees. `findMove()` then runs iterative deepening, returning the best move from the last fully completed depth when time runs out or the search is cancelled.

## Dependencies

- [GLFW](https://www.glfw.org/) for windowing and input
- [GLAD](https://glad.dav1d.de/) for loading OpenGL (3.3 core profile)
- [GLM](https://github.com/g-truc/glm) for math
- [stb_image](https://github.com/nothings/stb) for loading textures

## Building

You'll need a C++17 compiler (threads, `<chrono>`, and `<atomic>` are used) and the dependencies above. Compile all `.cpp` files, link against GLFW and OpenGL, and make sure `stb_image.h`, GLAD, GLFW, and GLM are on your include path.

## Downloading and Running
You can get the latest download from [here](https://github.com/Nugget15183/chess/releases/tag/alpha), then unzip it and
run the executable from a directory that contains the `resources/` folder, since shaders and textures are loaded using relative paths.

## Ideas for the Future

- Fifty-move rule and insufficient-material draws
- Underpromotion choice
- Transposition table (the Zobrist hashing is already in place)
- Adjustable difficulty / search time
- Move list and undo