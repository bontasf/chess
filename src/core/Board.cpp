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

#include "core/Board.h"

#include "core/Pieces.h"

#include <cstdlib>

Board::Board()
{
    const char* backRow = "RNBQKBNR";

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            squares[row][col] = nullptr;
        }
    }
    for (int col = 0; col < 8; col++) {
        squares[0][col] = createPiece(backRow[col], WHITE);
        squares[1][col] = createPiece('P', WHITE);
        squares[6][col] = createPiece('P', BLACK);
        squares[7][col] = createPiece(backRow[col], BLACK);
    }

    turn = WHITE;
    castling[WHITE][0] = castling[WHITE][1] = true;
    castling[BLACK][0] = castling[BLACK][1] = true;
    enPassantRow = -1;
    enPassantCol = -1;
}

Board::Board(const Board& other)
{
    copyFrom(other);
}

Board& Board::operator=(const Board& other)
{
    if (this != &other) {
        deleteAllPieces();
        copyFrom(other);
    }
    return *this;
}

Board::~Board()
{
    deleteAllPieces();
}

void Board::deleteAllPieces()
{
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            delete squares[row][col];
            squares[row][col] = nullptr;
        }
    }
}

void Board::copyFrom(const Board& other)
{
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            Piece* piece = other.squares[row][col];
            squares[row][col] = (piece != nullptr) ? piece->clone() : nullptr;
        }
    }
    turn = other.turn;
    for (int color = 0; color < 2; color++) {
        castling[color][0] = other.castling[color][0];
        castling[color][1] = other.castling[color][1];
    }
    enPassantRow = other.enPassantRow;
    enPassantCol = other.enPassantCol;
}

Piece* Board::getPiece(int row, int col) const
{
    if (row < 0 || row > 7 || col < 0 || col > 7) {
        return nullptr;
    }
    return squares[row][col];
}

Color Board::getTurn() const
{
    return turn;
}

bool Board::canCastle(Color color, bool kingSide) const
{
    return castling[color][kingSide ? 1 : 0];
}

bool Board::isEnPassantSquare(int row, int col) const
{
    return row == enPassantRow && col == enPassantCol;
}

bool Board::isPathClear(int fromRow, int fromCol, int toRow, int toCol) const
{
    /* -1, 0 or 1 */
    int rowStep = (toRow > fromRow) - (toRow < fromRow);
    int colStep = (toCol > fromCol) - (toCol < fromCol);

    int row = fromRow + rowStep;
    int col = fromCol + colStep;
    while (row != toRow || col != toCol) {
        if (squares[row][col] != nullptr) {
            return false;
        }
        row += rowStep;
        col += colStep;
    }
    return true;
}

bool Board::isAttacked(int row, int col, Color attacker) const
{
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            Piece* piece = squares[r][c];
            if (piece != nullptr && piece->getColor() == attacker && piece->attacks(*this, r, c, row, col)) {
                return true;
            }
        }
    }
    return false;
}

bool Board::findKing(Color color, int& row, int& col) const
{
    for (row = 0; row < 8; row++) {
        for (col = 0; col < 8; col++) {
            Piece* piece = squares[row][col];
            if (piece != nullptr && piece->getLetter() == 'K' && piece->getColor() == color) {
                return true;
            }
        }
    }
    return false;
}

bool Board::isInCheck(Color color) const
{
    int row, col;
    if (!findKing(color, row, col)) {
        return false;
    }
    return isAttacked(row, col, opposite(color));
}

bool Board::isLegal(const Move& move) const
{
    /* has to be our piece */
    Piece* piece = getPiece(move.fromRow, move.fromCol);
    if (piece == nullptr || piece->getColor() != turn) {
        return false;
    }
    /* on the board, not our own piece */
    if (move.toRow < 0 || move.toRow > 7 || move.toCol < 0 || move.toCol > 7) {
        return false;
    }
    Piece* target = getPiece(move.toRow, move.toCol);
    if (target != nullptr && target->getColor() == turn) {
        return false;
    }
    if (!piece->canMove(*this, move.fromRow, move.fromCol, move.toRow, move.toCol)) {
        return false;
    }

    /* promote only on the last row */
    bool reachesLastRow = (piece->getLetter() == 'P' && (move.toRow == 0 || move.toRow == 7));
    if (reachesLastRow) {
        char p = move.promotion;
        if (p != 'Q' && p != 'R' && p != 'B' && p != 'N') {
            return false;
        }
    } else if (move.promotion != 0) {
        return false;
    }

    /* can't leave our king in check, just try it on a copy */
    Board after = *this;
    after.makeMove(move);
    return !after.isInCheck(turn);
}

std::vector<Move> Board::getLegalMoves() const
{
    std::vector<Move> moves;
    const char* promotions = "QRBN";

    /* brute force, every from/to */
    for (int fromRow = 0; fromRow < 8; fromRow++) {
        for (int fromCol = 0; fromCol < 8; fromCol++) {
            Piece* piece = squares[fromRow][fromCol];
            if (piece == nullptr || piece->getColor() != turn) {
                continue;
            }
            for (int toRow = 0; toRow < 8; toRow++) {
                for (int toCol = 0; toCol < 8; toCol++) {
                    Move move(fromRow, fromCol, toRow, toCol);
                    bool promoting = (piece->getLetter() == 'P' && (toRow == 0 || toRow == 7));
                    if (!promoting) {
                        if (isLegal(move)) {
                            moves.push_back(move);
                        }
                    } else {
                        /* one per promo piece */
                        for (int i = 0; i < 4; i++) {
                            move.promotion = promotions[i];
                            if (isLegal(move)) {
                                moves.push_back(move);
                            }
                        }
                    }
                }
            }
        }
    }
    return moves;
}

char Board::makeMove(const Move& move)
{
    Piece* piece = squares[move.fromRow][move.fromCol];
    Piece* target = squares[move.toRow][move.toCol];
    char letter = piece->getLetter();
    char captured = 0;

    if (target != nullptr) {
        captured = target->getLetter();
        delete target;
    }

    /* en passant, the captured pawn is next to us */
    if (letter == 'P' && move.fromCol != move.toCol && target == nullptr) {
        delete squares[move.fromRow][move.toCol];
        squares[move.fromRow][move.toCol] = nullptr;
        captured = 'P';
    }

    /* castling, move the rook too */
    if (letter == 'K' && abs(move.toCol - move.fromCol) == 2) {
        bool kingSide = (move.toCol > move.fromCol);
        int rookFrom = kingSide ? 7 : 0;
        int rookTo = kingSide ? 5 : 3;
        squares[move.fromRow][rookTo] = squares[move.fromRow][rookFrom];
        squares[move.fromRow][rookFrom] = nullptr;
    }

    squares[move.toRow][move.toCol] = piece;
    squares[move.fromRow][move.fromCol] = nullptr;

    /* promotion */
    if (move.promotion != 0) {
        delete piece;
        squares[move.toRow][move.toCol] = createPiece(move.promotion, turn);
    }

    /* king moved or rook moved/got taken = no more castling */
    if (letter == 'K') {
        castling[turn][0] = false;
        castling[turn][1] = false;
    }
    loseCastlingRightsFor(move.fromRow, move.fromCol);
    loseCastlingRightsFor(move.toRow, move.toCol);

    enPassantRow = -1;
    enPassantCol = -1;
    if (letter == 'P' && abs(move.toRow - move.fromRow) == 2) {
        enPassantRow = (move.fromRow + move.toRow) / 2;
        enPassantCol = move.fromCol;
    }

    turn = opposite(turn);
    return captured;
}

void Board::loseCastlingRightsFor(int row, int col)
{
    if (row == 0 && col == 0) castling[WHITE][0] = false;
    if (row == 0 && col == 7) castling[WHITE][1] = false;
    if (row == 7 && col == 0) castling[BLACK][0] = false;
    if (row == 7 && col == 7) castling[BLACK][1] = false;
}
