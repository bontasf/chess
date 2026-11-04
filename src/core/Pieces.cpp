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

#include "core/Pieces.h"

#include "core/Board.h"

#include <cstdlib>

bool King::canMove(const Board& board, int fromRow, int fromCol, int toRow, int toCol) const
{
    if (attacks(board, fromRow, fromCol, toRow, toCol)) {
        return true;
    }

    /* castling */
    int homeRow = (color == WHITE) ? 0 : 7;
    int distance = toCol - fromCol;
    if (fromRow != homeRow || toRow != homeRow || fromCol != 4 || (distance != 2 && distance != -2)) {
        return false;
    }
    bool kingSide = (distance > 0);
    if (!board.canCastle(color, kingSide)) {
        return false; /* already moved */
    }

    int rookCol = kingSide ? 7 : 0;
    if (!board.isPathClear(homeRow, 4, homeRow, rookCol)) {
        return false;
    }

    /* not out of, through or into check */
    Color enemy = opposite(color);
    int step = kingSide ? 1 : -1;
    for (int i = 0; i <= 2; i++) {
        if (board.isAttacked(homeRow, 4 + i * step, enemy)) {
            return false;
        }
    }
    return true;
}

bool King::attacks(const Board&, int fromRow, int fromCol, int row, int col) const
{
    return abs(row - fromRow) <= 1 && abs(col - fromCol) <= 1;
}

bool Queen::canMove(const Board& board, int fromRow, int fromCol, int toRow, int toCol) const
{
    bool straight = (fromRow == toRow || fromCol == toCol);
    bool diagonal = (abs(toRow - fromRow) == abs(toCol - fromCol));
    return (straight || diagonal) && board.isPathClear(fromRow, fromCol, toRow, toCol);
}

bool Rook::canMove(const Board& board, int fromRow, int fromCol, int toRow, int toCol) const
{
    bool straight = (fromRow == toRow || fromCol == toCol);
    return straight && board.isPathClear(fromRow, fromCol, toRow, toCol);
}

bool Bishop::canMove(const Board& board, int fromRow, int fromCol, int toRow, int toCol) const
{
    bool diagonal = (abs(toRow - fromRow) == abs(toCol - fromCol));
    return diagonal && board.isPathClear(fromRow, fromCol, toRow, toCol);
}

bool Knight::canMove(const Board&, int fromRow, int fromCol, int toRow, int toCol) const
{
    int rows = abs(toRow - fromRow);
    int cols = abs(toCol - fromCol);
    return (rows == 1 && cols == 2) || (rows == 2 && cols == 1);
}

bool Pawn::canMove(const Board& board, int fromRow, int fromCol, int toRow, int toCol) const
{
    int forward = (color == WHITE) ? 1 : -1; /* white goes up */
    int startRow = (color == WHITE) ? 1 : 6;
    bool targetEmpty = (board.getPiece(toRow, toCol) == nullptr);

    if (toCol == fromCol) {
        if (toRow == fromRow + forward) {
            return targetEmpty;
        }
        if (toRow == fromRow + 2 * forward && fromRow == startRow) {
            bool middleEmpty = (board.getPiece(fromRow + forward, fromCol) == nullptr);
            return targetEmpty && middleEmpty;
        }
        return false;
    }

    /* diagonal = capture only */
    if (attacks(board, fromRow, fromCol, toRow, toCol)) {
        return !targetEmpty || board.isEnPassantSquare(toRow, toCol);
    }
    return false;
}

bool Pawn::attacks(const Board&, int fromRow, int fromCol, int row, int col) const
{
    int forward = (color == WHITE) ? 1 : -1;
    return row == fromRow + forward && abs(col - fromCol) == 1;
}

Piece* createPiece(char letter, Color color)
{
    switch (letter) {
    case 'K':
        return new King(color);
    case 'Q':
        return new Queen(color);
    case 'R':
        return new Rook(color);
    case 'B':
        return new Bishop(color);
    case 'N':
        return new Knight(color);
    case 'P':
        return new Pawn(color);
    }
    return nullptr;
}
