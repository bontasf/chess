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

#include "core/Game.h"

#include <cstdlib>

Game::Game()
{
    newGame();
}

void Game::newGame()
{
    board = Board();
    history.clear();
    status = IN_PROGRESS;
    winner = WHITE;
}

bool Game::makeMove(const Move& move)
{
    if (isOver() || !board.isLegal(move)) {
        return false;
    }

    MoveRecord record;
    record.boardBefore = board;
    record.move = move;
    record.player = board.getTurn();
    record.text = describeMove(move);
    record.captured = board.makeMove(move);

    updateStatus();
    if (status == CHECKMATE) {
        record.text += "#";
    } else if (isInCheck()) {
        record.text += "+";
    }

    history.push_back(record);
    return true;
}

bool Game::undo()
{
    if (history.empty()) {
        return false;
    }
    board = history.back().boardBefore;
    history.pop_back();
    updateStatus();
    return true;
}

void Game::resign(Color player)
{
    if (!isOver()) {
        status = RESIGNED;
        winner = opposite(player);
    }
}

std::string Game::getCapturedBy(Color player) const
{
    std::string letters;
    for (size_t i = 0; i < history.size(); i++) {
        if (history[i].player == player && history[i].captured != 0) {
            letters += history[i].captured;
        }
    }
    return letters;
}

/* e2-e4, Ng1-f3, O-O, e7-e8=Q */
std::string Game::describeMove(const Move& move) const
{
    Piece* piece = board.getPiece(move.fromRow, move.fromCol);
    char letter = piece->getLetter();

    if (letter == 'K' && abs(move.toCol - move.fromCol) == 2) {
        return (move.toCol > move.fromCol) ? "O-O" : "O-O-O";
    }

    /* diagonal pawn move is always a capture (en passant too) */
    bool capture = board.getPiece(move.toRow, move.toCol) != nullptr ||
                   (letter == 'P' && move.fromCol != move.toCol);

    std::string text;
    if (letter != 'P') {
        text += letter;
    }
    text += squareName(move.fromRow, move.fromCol);
    text += capture ? "x" : "-";
    text += squareName(move.toRow, move.toCol);
    if (move.promotion != 0) {
        text += "=";
        text += move.promotion;
    }
    return text;
}

void Game::updateStatus()
{
    status = IN_PROGRESS;
    if (board.getLegalMoves().empty()) {
        /* no moves: mate or stalemate */
        if (isInCheck()) {
            status = CHECKMATE;
            winner = opposite(board.getTurn());
        } else {
            status = STALEMATE;
        }
    }
}
