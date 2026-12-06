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

/* usage: chess.exe --connect localhost:5555 --name Alice */

#include "ui/MainWindow.h"

#include <cstdlib>
#include <string>

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int)
{
    /* winsock + gdi+ */
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
    Gdiplus::GdiplusStartupInput gdiplusInput;
    ULONG_PTR gdiplusToken;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusInput, nullptr);

    int result = 1;
    {
        /* window has to go before gdi+ shuts down */
        MainWindow window(instance);
        if (window.create()) {
            /* __argc/__argv = argc/argv */
            OnlineSettings settings;
            settings.port = DEFAULT_PORT;
            settings.name = "Player";
            bool connect = false;
            for (int i = 1; i + 1 < __argc; i += 2) {
                std::string option = __argv[i];
                std::string value = __argv[i + 1];
                if (option == "--connect") {
                    connect = true;
                    size_t colon = value.find(':');
                    settings.server = value.substr(0, colon);
                    if (colon != std::string::npos) {
                        settings.port = atoi(value.c_str() + colon + 1);
                    }
                } else if (option == "--name") {
                    settings.name = value;
                }
            }
            if (connect) {
                window.connectToServer(settings);
            }

            result = window.run();
        }
    }

    Gdiplus::GdiplusShutdown(gdiplusToken);
    WSACleanup();
    return result;
}
