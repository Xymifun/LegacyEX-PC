#if !defined(_WIN32) && !defined(PC_SDL)

#include "platform/pc/PcOs.hpp"

size_t PcOsGamepadPoll(PcOsGamepadState*, size_t)
{
    return 0;
}

void PcOsGamepadSetPlayer(unsigned int, int) {}

#endif
