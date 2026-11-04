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

#include "core/Piece.h"

class King : public Piece {
public:
    King(Color color) : Piece(color) {}
    char getLetter() const override { return 'K'; }
    Piece* clone() const override { return new King(*this); }
    /* incl. castling */
    bool canMove(const Board& board, int fromRow, int fromCol, int toRow, int toCol) const override;
    bool attacks(const Board& board, int fromRow, int fromCol, int row, int col) const override;
};

class Queen : public Piece {
public:
    Queen(Color color) : Piece(color) {}
    char getLetter() const override { return 'Q'; }
    Piece* clone() const override { return new Queen(*this); }
    bool canMove(const Board& board, int fromRow, int fromCol, int toRow, int toCol) const override;
};

class Rook : public Piece {
public:
    Rook(Color color) : Piece(color) {}
    char getLetter() const override { return 'R'; }
    Piece* clone() const override { return new Rook(*this); }
    bool canMove(const Board& board, int fromRow, int fromCol, int toRow, int toCol) const override;
};

class Bishop : public Piece {
public:
    Bishop(Color color) : Piece(color) {}
    char getLetter() const override { return 'B'; }
    Piece* clone() const override { return new Bishop(*this); }
    bool canMove(const Board& board, int fromRow, int fromCol, int toRow, int toCol) const override;
};

class Knight : public Piece {
public:
    Knight(Color color) : Piece(color) {}
    char getLetter() const override { return 'N'; }
    Piece* clone() const override { return new Knight(*this); }
    bool canMove(const Board& board, int fromRow, int fromCol, int toRow, int toCol) const override;
};

class Pawn : public Piece {
public:
    Pawn(Color color) : Piece(color) {}
    char getLetter() const override { return 'P'; }
    Piece* clone() const override { return new Pawn(*this); }
    /* incl. en passant */
    bool canMove(const Board& board, int fromRow, int fromCol, int toRow, int toCol) const override;
    bool attacks(const Board& board, int fromRow, int fromCol, int row, int col) const override;
};

Piece* createPiece(char letter, Color color);
