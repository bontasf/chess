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

#include "ui/OnlineDialog.h"

#include "ui/resource.h"

static OnlineSettings* currentSettings = nullptr;

static std::string getText(HWND dialog, int control)
{
    char text[256];
    GetDlgItemTextA(dialog, control, text, sizeof(text));
    return text;
}

static INT_PTR CALLBACK dialogProcedure(HWND dialog, UINT message, WPARAM wParam, LPARAM)
{
    if (message == WM_INITDIALOG) {
        SetDlgItemTextA(dialog, IDC_SERVER, currentSettings->server.c_str());
        SetDlgItemInt(dialog, IDC_PORT, currentSettings->port, FALSE);
        SetDlgItemTextA(dialog, IDC_NAME, currentSettings->name.c_str());
        return TRUE;
    }

    if (message == WM_COMMAND && LOWORD(wParam) == IDOK) {
        std::string server = getText(dialog, IDC_SERVER);
        std::string name = getText(dialog, IDC_NAME);
        int port = GetDlgItemInt(dialog, IDC_PORT, nullptr, FALSE);

        if (server.empty()) {
            MessageBoxA(dialog, "Enter the address of the server.", "Play online", MB_ICONWARNING);
        } else if (port < 1 || port > 65535) {
            MessageBoxA(dialog, "The port must be a number between 1 and 65535.", "Play online", MB_ICONWARNING);
        } else if (name.empty()) {
            MessageBoxA(dialog, "Enter your name.", "Play online", MB_ICONWARNING);
        } else {
            currentSettings->server = server;
            currentSettings->port = port;
            currentSettings->name = name;
            EndDialog(dialog, IDOK);
        }
        return TRUE;
    }

    if (message == WM_COMMAND && LOWORD(wParam) == IDCANCEL) {
        EndDialog(dialog, IDCANCEL);
        return TRUE;
    }
    return FALSE;
}

bool showOnlineDialog(HINSTANCE instance, HWND parent, OnlineSettings& settings)
{
    currentSettings = &settings;
    INT_PTR result = DialogBoxA(instance, MAKEINTRESOURCEA(IDD_ONLINE), parent, dialogProcedure);
    return result == IDOK;
}
