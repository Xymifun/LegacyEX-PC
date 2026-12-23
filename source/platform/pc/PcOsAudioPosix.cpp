#if !defined(_WIN32) && !defined(PC_SDL)

#include "platform/pc/PcOs.hpp"

bool PcOsAudioOpen(unsigned int, unsigned int, PcOsAudioFillFn)
{
    return false;
}

#endif
