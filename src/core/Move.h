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

#include <string>

/* row 0 = rank 1, col 0 = file a. castling is just the king moving 2 squares */
struct Move {
    int fromRow;
    int fromCol;
    int toRow;
    int toCol;
    char promotion; /* Q R B N, or 0 */

    Move();
    Move(int fromRow, int fromCol, int toRow, int toCol, char promotion = 0);

    bool operator==(const Move& other) const;
};

std::string squareName(int row, int col);

/* e2e4 / e7e8q, what client and server send */
std::string moveToText(const Move& move);
bool textToMove(const std::string& text, Move& move);
