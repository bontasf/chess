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

#include "core/Move.h"

#include <cctype>

Move::Move() : fromRow(0), fromCol(0), toRow(0), toCol(0), promotion(0) {}

Move::Move(int fromRow, int fromCol, int toRow, int toCol, char promotion)
    : fromRow(fromRow), fromCol(fromCol), toRow(toRow), toCol(toCol), promotion(promotion)
{
}

bool Move::operator==(const Move& other) const
{
    return fromRow == other.fromRow && fromCol == other.fromCol && toRow == other.toRow &&
           toCol == other.toCol && promotion == other.promotion;
}

std::string squareName(int row, int col)
{
    std::string name;
    name += (char)('a' + col);
    name += (char)('1' + row);
    return name;
}

std::string moveToText(const Move& move)
{
    std::string text = squareName(move.fromRow, move.fromCol) + squareName(move.toRow, move.toCol);
    if (move.promotion != 0) {
        text += (char)tolower(move.promotion);
    }
    return text;
}

bool textToMove(const std::string& text, Move& move)
{
    if (text.size() != 4 && text.size() != 5) {
        return false;
    }
    move.fromCol = text[0] - 'a';
    move.fromRow = text[1] - '1';
    move.toCol = text[2] - 'a';
    move.toRow = text[3] - '1';
    move.promotion = 0;
    if (text.size() == 5) {
        move.promotion = (char)toupper(text[4]);
    }

    int values[4] = {move.fromRow, move.fromCol, move.toRow, move.toCol};
    for (int i = 0; i < 4; i++) {
        if (values[i] < 0 || values[i] > 7) {
            return false;
        }
    }
    return true;
}
