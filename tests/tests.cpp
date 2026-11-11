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

/* run build/chess_tests.exe or ctest */

#include "core/Game.h"

#include <cstdio>
#include <string>
#include <vector>

static int failures = 0;

#define CHECK(condition)                                                     \
    if (!(condition)) {                                                      \
        printf("FAILED line %d: %s\n", __LINE__, #condition);                \
        failures++;                                                          \
    }

/* e.g. "e2e4 e7e5 g1f3", false if one is illegal */
static bool play(Game& game, const std::string& moves)
{
    size_t start = 0;
    while (start < moves.size()) {
        size_t end = moves.find(' ', start);
        if (end == std::string::npos) {
            end = moves.size();
        }
        Move move;
        std::string text = moves.substr(start, end - start);
        if (!textToMove(text, move) || !game.makeMove(move)) {
            printf("  could not play %s\n", text.c_str());
            return false;
        }
        start = end + 1;
    }
    return true;
}

/* perft, numbers for the start position are well known */
static long countPositions(const Board& board, int depth)
{
    std::vector<Move> moves = board.getLegalMoves();
    if (depth == 1) {
        return (long)moves.size();
    }
    long total = 0;
    for (size_t i = 0; i < moves.size(); i++) {
        Board next = board;
        next.makeMove(moves[i]);
        total += countPositions(next, depth - 1);
    }
    return total;
}

static void testStartingPosition()
{
    Game game;
    CHECK(game.getLegalMoves().size() == 20);
    CHECK(countPositions(game.getBoard(), 2) == 400);
    CHECK(countPositions(game.getBoard(), 3) == 8902);
    CHECK(countPositions(game.getBoard(), 4) == 197281);
}

static void testIllegalMoves()
{
    Game game;
    Move move;
    textToMove("e2e5", move); /* 3 squares */
    CHECK(!game.makeMove(move));
    textToMove("e7e5", move); /* not black's turn */
    CHECK(!game.makeMove(move));
    textToMove("a1a3", move); /* jumps over pawn */
    CHECK(!game.makeMove(move));
    CHECK(game.getHistory().empty());
}

static void testCheckmate()
{
    Game game; /* scholar's mate */
    CHECK(play(game, "e2e4 e7e5 f1c4 b8c6 d1h5 g8f6 h5f7"));
    CHECK(game.getStatus() == CHECKMATE);
    CHECK(game.getWinner() == WHITE);
    CHECK(game.getHistory().back().text == "Qh5xf7#");

    Move move;
    textToMove("a7a6", move);
    CHECK(!game.makeMove(move)); /* game over */
}

static void testStalemate()
{
    Game game; /* shortest stalemate (Sam Loyd) */
    CHECK(play(game, "e2e3 a7a5 d1h5 a8a6 h5a5 h7h5 h2h4 a6h6 a5c7 f7f6 c7d7 e8f7 "
                     "d7b7 d8d3 b7b8 d3h7 b8c8 f7g6 c8e6"));
    CHECK(game.getStatus() == STALEMATE);
}

static void testCastling()
{
    Game game;
    CHECK(play(game, "e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 e1g1"));
    CHECK(game.getHistory().back().text == "O-O");
    Piece* rook = game.getBoard().getPiece(0, 5); /* f1 */
    CHECK(rook != nullptr && rook->getLetter() == 'R');
    CHECK(game.getBoard().getPiece(0, 7) == nullptr);

    /* bishop on a6 hits f1 */
    Game game2;
    CHECK(play(game2, "e2e4 b7b6 g1f3 c8a6 g2g3 e7e6 f1g2 d7d6"));
    Move castle;
    textToMove("e1g1", castle);
    CHECK(!game2.makeMove(castle));

    /* blocked */
    Game game3;
    CHECK(play(game3, "e2e4 b7b6 g1f3 c8a6 b1c3 a6f1"));
    textToMove("e1g1", castle);
    CHECK(!game3.makeMove(castle)); /* bishop on f1 */
}

static void testEnPassant()
{
    Game game;
    CHECK(play(game, "e2e4 a7a6 e4e5 d7d5 e5d6"));
    CHECK(game.getBoard().getPiece(4, 3) == nullptr); /* d5 pawn gone */
    CHECK(game.getHistory().back().captured == 'P');
    CHECK(game.getHistory().back().text == "e5xd6");

    /* only right after the double step */
    Game game2;
    CHECK(play(game2, "e2e4 a7a6 e4e5 d7d5 h2h3 h7h6"));
    Move move;
    textToMove("e5d6", move);
    CHECK(!game2.makeMove(move));
}

static void testPromotion()
{
    Game game;
    CHECK(play(game, "h2h4 g7g5 h4g5 h7h6 g5h6 a7a6 h6h7 a6a5"));
    Move move;
    textToMove("h7g8", move); /* no piece given */
    CHECK(!game.makeMove(move));
    CHECK(play(game, "h7g8n")); /* takes on g8, becomes a knight */
    Piece* knight = game.getBoard().getPiece(7, 6);
    CHECK(knight != nullptr && knight->getLetter() == 'N' && knight->getColor() == WHITE);
    CHECK(game.getHistory().back().text == "h7xg8=N");
    CHECK(game.getCapturedBy(WHITE) == "PPN");
}

static void testUndo()
{
    Game game;
    CHECK(play(game, "e2e4 e7e5"));
    CHECK(game.undo());
    CHECK(game.getTurn() == BLACK);
    CHECK(game.getHistory().size() == 1);
    CHECK(game.getBoard().getPiece(6, 4) != nullptr); /* back on e7 */
    CHECK(game.undo());
    CHECK(!game.undo());

    game.resign(WHITE);
    CHECK(game.getStatus() == RESIGNED);
    CHECK(game.getWinner() == BLACK);
}

int main()
{
    testStartingPosition();
    testIllegalMoves();
    testCheckmate();
    testStalemate();
    testCastling();
    testEnPassant();
    testPromotion();
    testUndo();

    if (failures == 0) {
        printf("All tests passed.\n");
        return 0;
    }
    printf("%d test(s) failed.\n", failures);
    return 1;
}
