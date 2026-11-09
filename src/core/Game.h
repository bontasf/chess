/*
 * Copyright (C) 2026 Sebastiano-Florin Bonta
 *
 * This file is part of Chess.
 *
 * Chess is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Chess is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Chess.  If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once

#include "core/Board.h"
#include "core/Move.h"

#include <string>
#include <vector>

enum GameStatus { IN_PROGRESS, CHECKMATE, STALEMATE, RESIGNED };

struct MoveRecord {
    Board boardBefore; /* for undo */
    Move move;
    Color player;
    std::string text; /* e.g. Ng1-f3 */
    char captured;
};

class Game {
public:
    Game();

    void newGame();

    const Board& getBoard() const { return board; }
    Color getTurn() const { return board.getTurn(); }
    bool isInCheck() const { return board.isInCheck(board.getTurn()); }
    std::vector<Move> getLegalMoves() const { return board.getLegalMoves(); }

    /* false if illegal or game over */
    bool makeMove(const Move& move);
    bool undo();
    void resign(Color player);

    GameStatus getStatus() const { return status; }
    bool isOver() const { return status != IN_PROGRESS; }
    /* only means something after mate/resign */
    Color getWinner() const { return winner; }

    const std::vector<MoveRecord>& getHistory() const { return history; }
    /* e.g. "PPN" */
    std::string getCapturedBy(Color player) const;

private:
    std::string describeMove(const Move& move) const;
    void updateStatus();

    Board board;
    std::vector<MoveRecord> history;
    GameStatus status;
    Color winner;
};
