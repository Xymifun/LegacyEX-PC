#ifndef _WIN32

#include "platform/pc/PcOs.hpp"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <pthread.h>
#include <spawn.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

unsigned long long PcOsMonotonicNanoseconds()
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return static_cast<unsigned long long>(now.tv_sec) * 1000000000ULL + static_cast<unsigned long long>(now.tv_nsec);
}

unsigned long long PcOsRealTimeMilliseconds()
{
    struct timespec now;
    clock_gettime(CLOCK_REALTIME, &now);
    return static_cast<unsigned long long>(now.tv_sec) * 1000ULL + static_cast<unsigned long long>(now.tv_nsec / 1000000L);
}

void PcOsCalendarFromUnixSeconds(long long seconds, bool local, PcOsCalendar* calendar)
{
    time_t value = static_cast<time_t>(seconds);
    struct tm parts;
    if (local)
        localtime_r(&value, &parts);
    else
        gmtime_r(&value, &parts);
    calendar->year = parts.tm_year + 1900;
    calendar->month = parts.tm_mon + 1;
    calendar->dayOfWeek = parts.tm_wday;
    calendar->day = parts.tm_mday;
    calendar->hour = parts.tm_hour;
    calendar->minute = parts.tm_min;
    calendar->second = parts.tm_sec;
}

[[noreturn]] void PcOsExitImmediately(int code)
{
    fflush(stdout);
    fflush(stderr);
    _exit(code);
}

bool PcOsStartSelf(const char*, const char* const*, int)
{
    return false;
}

extern char** environ;

void* PcOsStartProgram(const std::vector<std::string>& command)
{
    std::vector<char*> args;
    for (size_t i = 0; i < command.size(); i++)
        args.push_back((char*)command[i].c_str());
    args.push_back(0);
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_addclosefrom_np(&actions, 3);
    pid_t pid = 0;
    const int error = posix_spawnp(&pid, args[0], &actions, 0, &args[0], environ);
    posix_spawn_file_actions_destroy(&actions);
    return error == 0 ? (void*)(intptr_t)pid : 0;
}

bool PcOsProgramRunning(void* process, int* exitCode)
{
    int status = 0;
    const pid_t result = waitpid((pid_t)(intptr_t)process, &status, WNOHANG);
    if (result == 0)
        return true;
    *exitCode = result > 0 && WIFEXITED(status) ? WEXITSTATUS(status) : 1;
    return false;
}

bool PcOsDownloadText(const std::string& address, std::string* text)
{
    int ends[2];
    if (pipe2(ends, O_CLOEXEC) != 0)
        return false;
    const char* args[] = {"curl", "-fsSL", "--max-time", "15", address.c_str(), 0};
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_adddup2(&actions, ends[1], 1);
    posix_spawn_file_actions_addopen(&actions, 2, "/dev/null", O_WRONLY, 0);
    posix_spawn_file_actions_addclosefrom_np(&actions, 3);
    pid_t pid = 0;
    const int error = posix_spawnp(&pid, "curl", &actions, 0, (char**)args, environ);
    posix_spawn_file_actions_destroy(&actions);
    close(ends[1]);
    if (error != 0)
    {
        close(ends[0]);
        return false;
    }
    char buffer[1024];
    ssize_t size = 0;
    while (text->size() < 4096 && (size = read(ends[0], buffer, sizeof(buffer))) > 0)
        text->append(buffer, size);
    close(ends[0]);
    int status = 0;
    waitpid(pid, &status, 0);
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

std::string PcOsProgramFolder()
{
    return "";
}

std::string PcOsDesktopName()
{
    return "";
}

std::string PcOsHostPath(const char*)
{
    return "";
}

std::string PcOsUserDataDirectory()
{
    const char* dataHome = getenv("XDG_DATA_HOME");
    if (dataHome != 0 && dataHome[0] != 0)
        return std::string(dataHome) + "/MinecraftWiiU-PC";
    const char* home = getenv("HOME");
    if (home == 0 || home[0] == 0)
        return std::string();
    return std::string(home) + "/.local/share/MinecraftWiiU-PC";
}

void PcOsUsePreciseTimers()
{
}

void PcOsPrepareOutput(bool, bool)
{
}

void PcOsSleepMilliseconds(unsigned int milliseconds)
{
    struct timespec duration;
    duration.tv_sec = milliseconds / 1000;
    duration.tv_nsec = static_cast<long>(milliseconds % 1000) * 1000000L;
    while (nanosleep(&duration, &duration) == -1 && errno == EINTR)
    {
    }
}

void* PcOsAllocPages(void* address, size_t size)
{
    void* block = mmap(address, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    return block == MAP_FAILED ? 0 : block;
}

bool PcOsFreePages(void* address, size_t size)
{
    return size != 0 && munmap(address, size) == 0;
}

void* PcOsReservePages(size_t size)
{
    void* block = mmap(0, size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    return block == MAP_FAILED ? 0 : block;
}

bool PcOsCommitPages(void* address, size_t size)
{
    return mprotect(address, size, PROT_READ | PROT_WRITE) == 0;
}

void PcOsPhysicalMemory(unsigned long long* total, unsigned long long* available)
{
    unsigned long long pageSize = static_cast<unsigned long long>(sysconf(_SC_PAGESIZE));
    *total = static_cast<unsigned long long>(sysconf(_SC_PHYS_PAGES)) * pageSize;
    *available = static_cast<unsigned long long>(sysconf(_SC_AVPHYS_PAGES)) * pageSize;
}

uintptr_t PcOsProgramBase()
{
    return 0;
}

void PcOsSetCurrentThreadName(const char* name)
{
    char shortName[16];
    size_t length = 0;
    while (name[length] != '\0' && length < sizeof(shortName) - 1)
    {
        shortName[length] = name[length];
        ++length;
    }
    shortName[length] = '\0';
    pthread_setname_np(pthread_self(), shortName);
}

clockid_t PcOsConditionClock()
{
    return CLOCK_MONOTONIC;
}

void PcOsLockAcquire(void* lock)
{
    typedef char FitsInLockStorage[sizeof(pthread_mutex_t) <= kPcOsLockBytes ? 1 : -1];
    (void)sizeof(FitsInLockStorage);
    pthread_mutex_lock(static_cast<pthread_mutex_t*>(lock));
}

bool PcOsLockTryAcquire(void* lock)
{
    return pthread_mutex_trylock(static_cast<pthread_mutex_t*>(lock)) == 0;
}

void PcOsLockRelease(void* lock)
{
    pthread_mutex_unlock(static_cast<pthread_mutex_t*>(lock));
}

bool PcOsMakeDirectory(const char* path)
{
    return mkdir(path, 0755) == 0 || errno == EEXIST;
}

bool PcOsReplaceFile(const char* from, const char* to)
{
    return rename(from, to) == 0;
}

bool PcOsSyncFile(FILE* file)
{
    return file != NULL && fflush(file) == 0 && fsync(fileno(file)) == 0;
}

bool PcOsRemoveFile(const char* path)
{
    return unlink(path) == 0 || errno == ENOENT;
}

bool PcOsRemoveDirectory(const char* path)
{
    return rmdir(path) == 0;
}

namespace
{
void (*s_stopHandler)() = NULL;

void StopSignal(int)
{
    if (s_stopHandler != NULL)
        s_stopHandler();
}
}

void PcOsInstallStopHandler(void (*handler)())
{
    s_stopHandler = handler;
    signal(SIGINT, StopSignal);
    signal(SIGTERM, StopSignal);
}

bool PcOsFileSystemIsCaseSensitive()
{
    return true;
}

bool PcOsRandomBytes(void* buffer, size_t size)
{
    FILE* file = fopen("/dev/urandom", "rb");
    if (file == 0)
        return false;
    const bool read = fread(buffer, 1, size, file) == size;
    fclose(file);
    return read;
}

#if __SIZEOF_POINTER__ == 8
namespace
{
const size_t kLowHeapSize = static_cast<size_t>(256) * 1024 * 1024;

struct LowFreeBlock
{
    size_t size;
    LowFreeBlock* next;
};

struct LowUsedHeader
{
    char* start;
    size_t size;
};

pthread_mutex_t s_lowHeapLock = PTHREAD_MUTEX_INITIALIZER;
char* s_lowHeapStart = 0;
char* s_lowHeapEnd = 0;
LowFreeBlock* s_lowHeapFree = 0;

void ReserveLowHeap()
{
    for (uintptr_t address = 0x40000000u; address + kLowHeapSize <= 0xF0000000u; address += 0x10000000u)
    {
        void* block = mmap(reinterpret_cast<void*>(address), kLowHeapSize, PROT_READ | PROT_WRITE,
                           MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED_NOREPLACE, -1, 0);
        if (block == MAP_FAILED)
            continue;
        if (reinterpret_cast<uintptr_t>(block) != address)
        {
            munmap(block, kLowHeapSize);
            continue;
        }
        s_lowHeapStart = static_cast<char*>(block);
        s_lowHeapEnd = s_lowHeapStart + kLowHeapSize;
        s_lowHeapFree = reinterpret_cast<LowFreeBlock*>(s_lowHeapStart);
        s_lowHeapFree->size = kLowHeapSize;
        s_lowHeapFree->next = 0;
        return;
    }
    fprintf(stderr, "[pc] heap: no room below 4 GB for the sound library's memory\n");
    abort();
}
}

extern "C" void* PcLowHeapAlloc(size_t size, size_t alignment)
{
    if (alignment < 16)
        alignment = 16;
    pthread_mutex_lock(&s_lowHeapLock);
    if (s_lowHeapStart == 0)
        ReserveLowHeap();
    void* result = 0;
    LowFreeBlock** link = &s_lowHeapFree;
    for (LowFreeBlock* block = s_lowHeapFree; block != 0; link = &block->next, block = block->next)
    {
        char* start = reinterpret_cast<char*>(block);
        uintptr_t memory = (reinterpret_cast<uintptr_t>(start) + sizeof(LowUsedHeader) + alignment - 1)
                           & ~(alignment - 1);
        size_t needed = (memory - reinterpret_cast<uintptr_t>(start) + size + 15) & ~static_cast<size_t>(15);
        if (needed > block->size)
            continue;
        if (block->size - needed >= 64)
        {
            LowFreeBlock* rest = reinterpret_cast<LowFreeBlock*>(start + needed);
            rest->size = block->size - needed;
            rest->next = block->next;
            *link = rest;
        }
        else
        {
            needed = block->size;
            *link = block->next;
        }
        LowUsedHeader* header = reinterpret_cast<LowUsedHeader*>(memory) - 1;
        header->start = start;
        header->size = needed;
        result = reinterpret_cast<void*>(memory);
        break;
    }
    pthread_mutex_unlock(&s_lowHeapLock);
    return result;
}

bool PcLowHeapFree(void* memory)
{
    char* address = static_cast<char*>(memory);
    if (s_lowHeapStart == 0 || address < s_lowHeapStart || address >= s_lowHeapEnd)
        return false;
    pthread_mutex_lock(&s_lowHeapLock);
    LowUsedHeader used = *(reinterpret_cast<LowUsedHeader*>(memory) - 1);
    LowFreeBlock* freed = reinterpret_cast<LowFreeBlock*>(used.start);
    freed->size = used.size;
    LowFreeBlock* before = 0;
    LowFreeBlock* after = s_lowHeapFree;
    while (after != 0 && after < freed)
    {
        before = after;
        after = after->next;
    }
    freed->next = after;
    if (before == 0)
        s_lowHeapFree = freed;
    else
        before->next = freed;
    if (after != 0 && reinterpret_cast<char*>(freed) + freed->size == reinterpret_cast<char*>(after))
    {
        freed->size += after->size;
        freed->next = after->next;
    }
    if (before != 0 && reinterpret_cast<char*>(before) + before->size == reinterpret_cast<char*>(freed))
    {
        before->size += freed->size;
        before->next = freed->next;
    }
    pthread_mutex_unlock(&s_lowHeapLock);
    return true;
}
#endif

extern "C" size_t __wrap_mbstowcs(wchar_t* destination, const char* source, size_t count)
{
    if (destination == NULL)
        return strlen(source);
    size_t written = 0;
    for (; written < count; ++written)
    {
        destination[written] = static_cast<unsigned char>(source[written]);
        if (source[written] == 0)
            break;
    }
    return written;
}

extern "C" size_t __wrap_wcstombs(char* destination, const wchar_t* source, size_t count)
{
    size_t written = 0;
    for (; destination == NULL || written < count; ++written)
    {
        const unsigned int character = static_cast<unsigned int>(source[written]);
        if (character > 0xFF)
        {
            errno = EILSEQ;
            return static_cast<size_t>(-1);
        }
        if (destination != NULL)
            destination[written] = static_cast<char>(character);
        if (character == 0)
            break;
    }
    return written;
}

#endif
