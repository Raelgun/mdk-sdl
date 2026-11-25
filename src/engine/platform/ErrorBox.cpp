#include "engine/platform/ErrorBox.h"

#include <cstdlib>

#include <SDL3/SDL_messagebox.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "core/Console.h"

namespace Mdk::Engine::Platform
{
#ifdef _WIN32
    namespace
    {
        LPTOP_LEVEL_EXCEPTION_FILTER Previous = nullptr;

        // The runtime's own filter still runs: it passes C++ exceptions on.
        LONG WINAPI OnFault(EXCEPTION_POINTERS* info)
        {
            if (info->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION)
            {
                ErrorBox::Show("MDK crashed: access violation");
            }

            return Previous != nullptr ? Previous(info) : EXCEPTION_CONTINUE_SEARCH;
        }
    }
#endif

    void ErrorBox::Show(const std::string& message)
    {
        Console::Error().WriteLine(message);
        if (std::getenv("MDK_HIDDEN") == nullptr)
        {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MDK", message.c_str(), nullptr);
        }
    }

    void ErrorBox::WatchFaults()
    {
#ifdef _WIN32
        Previous = SetUnhandledExceptionFilter(OnFault);
#endif
    }
}
