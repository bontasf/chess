# Chess

A chess game for Windows, written in C++ with the Win32 API, GDI+ for drawing and
Winsock for playing over the network.

## Features

- The chess rules: check, checkmate, stalemate, castling, en passant, promotion
- Move by dragging a piece or by clicking it and then the target square; the legal moves are shown
- Move list, captured pieces and material count
- Undo, new game, flip the board
- Local games (two players on one computer)
- Online games through a server (`chess_server`) that checks every move

## How the code is organized

```
src/
  core/          the chess rules (no Windows code)
    Move           Move: a move from one square to another, and its text form ("e2e4")
    Piece          Piece: the abstract base class of all pieces, and the Color enum
    Pieces         King, Queen, Rook, Bishop, Knight, Pawn: each one says how it moves
    Board          Board: the 64 squares, whose turn it is, castling, en passant, legal moves
    Game           Game: the moves played, undo, checkmate / stalemate / resignation
  net/
    Connection     Connection: a TCP connection that sends and receives lines of text
  server/        chess_server.exe
    Server         Server: hosts one game for two players
    main.cpp
  ui/            chess.exe (the window)
    MainWindow     MainWindow: the window, the buttons, the move list, online play
    BoardView      BoardView: draws the board, turns mouse clicks into moves
    SidePanel      SidePanel: draws the players, the captured pieces and the status
    OnlineDialog   the "Play online" dialog
    resources.rc   the dialog layout and the manifest
  main.cpp       WinMain: starts the program
tests/tests.cpp  tests of the chess rules
assets/          the piece pictures
```

The object-oriented design in short:

- **Inheritance and polymorphism.** `Piece` is an abstract class with pure virtual methods
  (`getLetter`, `clone`, `canMove`). `King`, `Queen`, `Rook`, `Bishop`, `Knight` and `Pawn`
  inherit from it and override them. The board keeps `Piece*` pointers and calls
  `piece->canMove(...)` without knowing which kind of piece it is.
- **Encapsulation.** `Board` keeps its squares private. Other classes only change it
  through `makeMove()`, and `Game` only accepts legal moves.
- **Resource management.** `Board` owns its pieces, so it has a copy constructor, an assignment
  operator and a destructor that copy and delete them (the "rule of three").
  `Connection` closes its socket in its destructor.

How a move is checked (`Board::isLegal`):

1. there is a piece of the player whose turn it is on the start square;
2. the target square is not taken by one of their own pieces;
3. the piece can move there (`piece->canMove`, a different rule for every kind of piece);
4. a pawn that reaches the last row must promote;
5. after the move, the player's own king is not in check (the move is tried on a copy of the board).

## Building

You need CMake and either MinGW-w64 (for example MSYS2 UCRT64) or Visual Studio.

```sh
cmake -S . -B build -G Ninja
cmake --build build
build/chess.exe
```

Run the tests:

```sh
ctest --test-dir build --output-on-failure
```

## Playing online

1. Start the server on one computer:

   ```sh
   chess_server            # port 5555
   chess_server 6000       # another port
   ```

   It shows the addresses that players can connect to. The first time, Windows Firewall
   asks whether to allow it; allow it on private networks.

2. Both players start `chess.exe`, click **Play online** and type the server address and their
   name. The game starts when the second player joins. The first player plays White; the colors
   swap on every rematch.

3. A third player is turned away (the server hosts one game). If a player leaves, the other one
   wins and the server waits for a new opponent.

For quick testing: `chess.exe --connect localhost:5555 --name Alice`

### Messages between the game and the server

Plain text over TCP, one message per line.

| Message                                  | Direction       | Meaning                                    |
|------------------------------------------|-----------------|--------------------------------------------|
| `HELLO <name>`                           | client → server | join                                       |
| `WELCOME`                                | server → client | joined, waiting for the opponent           |
| `START <white\|black> <opponent>`        | server → client | the game starts, with your color           |
| `MOVE <move>`                            | both            | a move, e.g. `MOVE e2e4` or `MOVE e7e8q`   |
| `RESIGN`                                 | client → server | give up                                    |
| `REMATCH`                                | both            | ask for a new game / the opponent asks     |
| `GAMEOVER <white\|black\|draw> <reason>` | server → client | game over, e.g. `GAMEOVER white checkmate` |
| `ERROR <text>`                           | server → client | something went wrong                       |

## Controls

| Action       | How                                            |
|--------------|------------------------------------------------|
| Move a piece | Drag it, or click it and then click the target |
| Cancel       | Right click                                    |
| New game     | `Ctrl+N` or the *New game* button              |
| Undo         | `Ctrl+Z` or the *Undo* button                  |
| Flip board   | `Ctrl+F` or the *Flip board* button            |

## License

Copyright (C) 2026 Sebastiano-Florin Bonta

Chess is free software: you can redistribute it and/or modify it under the terms of the
GNU General Public License as published by the Free Software Foundation, either version 3
of the License, or (at your option) any later version. See [LICENSE](LICENSE) for the full
text.

The piece images in `assets/pieces/cburnett` are by Colin M.L. Burnett (GPL v2 or later). They
are third-party files and keep their own terms; see their [README](assets/pieces/cburnett/README.md).
