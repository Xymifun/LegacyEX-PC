#if !defined(_WIN32) && !defined(PC_SDL)

#include "platform/pc/PcOs.hpp"

bool PcOsWindowCreate(int, int, const char*, bool, bool)
{
    return false;
}

bool PcOsWindowPollEvent(PcOsWindowEvent*)
{
    return false;
}

void PcOsWindowSwapBuffers()
{
}

void PcOsWindowGetClientSize(int* width, int* height)
{
    *width = 0;
    *height = 0;
}

void PcOsWindowSetMouseCaptured(bool)
{
}

void PcOsWindowSetFullscreen(bool)
{
}

void PcOsWindowSetCursorHidden(bool)
{
}

void PcOsWindowSetCursorPosition(int x, int y, int* placedX, int* placedY)
{
    *placedX = x;
    *placedY = y;
}

void PcOsWindowSetSwapInterval(int)
{
}

std::wstring PcOsClipboardText()
{
    return std::wstring();
}

std::string PcOsWindowCreateFailure()
{
    return "";
}

void PcOsShowMessage(const char* title, const char* text)
{
    printf("%s: %s\n", title, text);
}

void* PcOsGlGetProcAddress(const char*)
{
    return 0;
}

#endif
