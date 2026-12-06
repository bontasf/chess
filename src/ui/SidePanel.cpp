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

#include "ui/SidePanel.h"

static const Gdiplus::Color CARD(255, 38, 36, 33);
static const Gdiplus::Color CARD_ACTIVE(255, 52, 49, 45); /* whose turn */
static const Gdiplus::Color ACCENT(255, 255, 240, 0);
static const Gdiplus::Color TEXT_COLOR(255, 232, 230, 227);
static const Gdiplus::Color TEXT_GRAY(255, 154, 151, 148);
static const Gdiplus::Color WHITE_PIECE(255, 245, 245, 245);
static const Gdiplus::Color BLACK_PIECE(255, 26, 26, 26);

/* gdi+ wants wide strings */
static std::wstring toWide(const std::string& text)
{
    wchar_t buffer[256];
    int length = MultiByteToWideChar(CP_ACP, 0, text.c_str(), (int)text.size(), buffer, 256);
    return std::wstring(buffer, length);
}

static void drawText(Gdiplus::Graphics& graphics, const std::string& text, int size, bool bold,
                     const Gdiplus::Color& color, int x, int y)
{
    Gdiplus::Font font(L"Segoe UI", (float)size, bold ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular,
                       Gdiplus::UnitPixel);
    Gdiplus::SolidBrush brush(color);
    std::wstring wide = toWide(text);
    graphics.DrawString(wide.c_str(), (int)wide.size(), &font, Gdiplus::PointF((float)x, (float)y), &brush);
}

/* in pawns */
static int pieceValue(char letter)
{
    switch (letter) {
    case 'Q':
        return 9;
    case 'R':
        return 5;
    case 'B':
    case 'N':
        return 3;
    case 'P':
        return 1;
    }
    return 0;
}

void SidePanel::draw(Gdiplus::Graphics& graphics, const Game& game, BoardView& boardView,
                     const std::string& whiteName, const std::string& blackName, const std::string& title,
                     const std::string& subtitle)
{
    /* top player matches the board */
    Color top = boardView.isFlipped() ? WHITE : BLACK;
    Color bottom = opposite(top);
    drawPlayer(graphics, TOP, top, (top == WHITE) ? whiteName : blackName, game, boardView);
    drawPlayer(graphics, TOP + BoardView::SIZE - PLAYER_HEIGHT, bottom, (bottom == WHITE) ? whiteName : blackName,
               game, boardView);

    /* status box */
    Gdiplus::SolidBrush cardBrush(CARD);
    graphics.FillRectangle(&cardBrush, LEFT, STATUS_TOP, WIDTH, STATUS_HEIGHT);
    drawText(graphics, title, 20, true, game.isOver() ? ACCENT : TEXT_COLOR, LEFT + 14, STATUS_TOP + 8);
    drawText(graphics, subtitle, 14, false, TEXT_GRAY, LEFT + 14, STATUS_TOP + 38);
}

void SidePanel::drawPlayer(Gdiplus::Graphics& graphics, int top, Color player, const std::string& name,
                           const Game& game, BoardView& boardView)
{
    /* yellow bar = their turn */
    bool active = !game.isOver() && game.getTurn() == player;
    Gdiplus::SolidBrush cardBrush(active ? CARD_ACTIVE : CARD);
    graphics.FillRectangle(&cardBrush, LEFT, top, WIDTH, PLAYER_HEIGHT);
    if (active) {
        Gdiplus::SolidBrush accentBrush(ACCENT);
        graphics.FillRectangle(&accentBrush, LEFT, top, 4, PLAYER_HEIGHT);
    }

    Gdiplus::SolidBrush circleBrush(player == WHITE ? WHITE_PIECE : BLACK_PIECE);
    Gdiplus::Pen circlePen(TEXT_GRAY, 1);
    graphics.FillEllipse(&circleBrush, LEFT + 14, top + 9, 15, 15);
    graphics.DrawEllipse(&circlePen, LEFT + 14, top + 9, 15, 15);
    drawText(graphics, name, 15, true, TEXT_COLOR, LEFT + 36, top + 6);

    /* captured pieces, best first, same kind overlap a bit */
    std::string captured = game.getCapturedBy(player);
    std::string order = "QRBNP";
    int x = LEFT + 12;
    int advantage = 0;
    for (size_t i = 0; i < order.size(); i++) {
        int count = 0;
        for (size_t j = 0; j < captured.size(); j++) {
            if (captured[j] == order[i]) {
                boardView.drawPiece(graphics, opposite(player), order[i], x, top + 31, 20);
                x += 9;
                count++;
                advantage += pieceValue(order[i]);
            }
        }
        if (count > 0) {
            x += 11;
        }
    }

    /* material lead, e.g. +3 */
    std::string lost = game.getCapturedBy(opposite(player));
    for (size_t j = 0; j < lost.size(); j++) {
        advantage -= pieceValue(lost[j]);
    }
    if (advantage > 0) {
        drawText(graphics, "+" + std::to_string(advantage), 13, false, TEXT_GRAY, x + 2, top + 32);
    }
}
