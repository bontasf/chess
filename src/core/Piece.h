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

class Board; /* Board.h includes this file */

enum Color { WHITE, BLACK };

inline Color opposite(Color color)
{
    return (color == WHITE) ? BLACK : WHITE;
}

/* base class, subclasses only say how they move */
class Piece {
public:
    Piece(Color color) : color(color) {}
    virtual ~Piece() {}

    Color getColor() const { return color; }

    virtual char getLetter() const = 0;

    virtual Piece* clone() const = 0;

    /* just the piece's own rules, board checks the rest */
    virtual bool canMove(const Board& board, int fromRow, int fromCol, int toRow, int toCol) const = 0;

    /* pawn and king override this */
    virtual bool attacks(const Board& board, int fromRow, int fromCol, int row, int col) const
    {
        return canMove(board, fromRow, fromCol, row, col);
    }

protected:
    Color color;
};
