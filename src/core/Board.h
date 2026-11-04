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

#include "core/Move.h"
#include "core/Piece.h"

#include <vector>

/* owns its pieces (new/delete), so copying = deep copy */
class Board {
public:
    Board();
    Board(const Board& other);
    Board& operator=(const Board& other);
    ~Board();

    /* nullptr if empty or off the board */
    Piece* getPiece(int row, int col) const;
    Color getTurn() const;

    bool canCastle(Color color, bool kingSide) const;
    /* the square an enemy pawn just skipped */
    bool isEnPassantSquare(int row, int col) const;

    /* squares in between empty? same row/col/diagonal only */
    bool isPathClear(int fromRow, int fromCol, int toRow, int toCol) const;

    bool isAttacked(int row, int col, Color attacker) const;
    bool isInCheck(Color color) const;
    bool findKing(Color color, int& row, int& col) const;

    /* also checks we don't leave our own king in check */
    bool isLegal(const Move& move) const;
    std::vector<Move> getLegalMoves() const;

    /* no checks here, call isLegal first. returns captured letter or 0 */
    char makeMove(const Move& move);

private:
    void deleteAllPieces();
    void copyFrom(const Board& other);
    void loseCastlingRightsFor(int row, int col);

    Piece* squares[8][8]; /* [row][col] */
    Color turn;
    bool castling[2][2]; /* [color][0 = queen side, 1 = king side] */
    int enPassantRow; /* -1 if none */
    int enPassantCol;
};
