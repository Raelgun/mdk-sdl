#pragma once

#include <string>

namespace Mdk::Engine::Platform
{
    // Personal tweak: the program is a windowed app on Windows (no console window opens with it), so an
    // error that stops it shows in a message box, not only on the console nobody sees.
    class ErrorBox
    {
    public:
        // Writes `message` to the error output and, unless the run is hidden (tests, MDK_HIDDEN),
        // shows it in a box; SDL needs no initialising for it.
        static void Show(const std::string& message);

        // A memory fault (Windows) shows in a box too, instead of the game just vanishing.
        static void WatchFaults();
    };
}
