// A report of a start that got stuck. One start in very many showed a window that never drew: no error, no crash
// report, and the log ended before the game's first line, so nothing said where it had stopped. This thread watches
// the start and, once it has been stuck for LIMIT seconds, writes where every thread is into the config folder, beside
// the crash reports (lib/mario-party-3-recomp/lib/mario-party-engine/src/crash_report.cpp):
// - stuck-start-<time>.txt: the program and its version, how far the start had come, and each thread's name and native
//   stack, each frame as module+offset, which llvm-symbolizer reads with the same build's .pdb.
// - stuck-start-<time>.dmp: a minidump, for WinDbg or Visual Studio.
// It only writes: the program is not ended and no box comes up, so a start that was just slow goes on, and the .txt
// then says so. Linux gets a line in stderr alone.
//
// Two stretches are watched: until the launcher has drawn a frame, or the game was started without one (an online
// match's relaunch), and from the game's start to its first pad flush. Not the launcher in between, where a player may
// stay as long as they like, nor while the window is minimised (it draws nothing then, and goes on once restored) or a
// dialog is up. The seconds are the thread's own sleeps, so a PC put to sleep doesn't add to them.
//
// The stacks are read from a snapshot of the process (PssCaptureSnapshot, a copy of its memory and its threads'
// registers), not from threads suspended one by one: a slow start's threads run on meanwhile, and none is stopped while
// it holds a lock this thread then needs. The text is written first and takes nothing from the loader, whose lock a
// stuck thread may hold; MiniDumpWriteDump may, so the minidump comes after.
//
// COMBINED_START_WATCH=<seconds> (development) sets LIMIT, to try it.
#include "start_watch.h"

#include <atomic>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <thread>

#include "ultramodern/ultramodern.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dbghelp.h>
#include <processsnapshot.h>
#include <psapi.h>
#endif

namespace {
    constexpr int LIMIT = 30;

    std::atomic<bool> has_drawn = false;
    std::atomic<bool> is_running = false;

#ifdef _WIN32
    HANDLE text = INVALID_HANDLE_VALUE;

    void put(const char* format, ...) {
        char line[1024];
        va_list args;
        va_start(args, format);
        const int length = std::vsnprintf(line, sizeof(line), format, args);
        va_end(args);
        DWORD written = 0;
        if (length > 0) {
            WriteFile(text, line, DWORD(length) < sizeof(line) ? DWORD(length) : sizeof(line) - 1, &written, nullptr);
        }
    }

    // The window is minimised, or the program shows a dialog of Windows's own (a message, a file to choose).
    bool waits_for_the_player() {
        bool waits = false;
        EnumWindows([](HWND window, LPARAM result) -> BOOL {
            DWORD process = 0;
            GetWindowThreadProcessId(window, &process);
            if (process != GetCurrentProcessId() || !IsWindowVisible(window)) {
                return TRUE;
            }
            wchar_t name[16] = L"";
            GetClassNameW(window, name, 16);
            if (IsIconic(window) || lstrcmpW(name, L"#32770") == 0) {
                *reinterpret_cast<bool*>(result) = true;
                return FALSE;
            }
            return TRUE;
        }, reinterpret_cast<LPARAM>(&waits));
        return waits;
    }

    // An address as module+offset, asked of the kernel and not of the loader.
    void put_place(int index, DWORD64 address) {
        MEMORY_BASIC_INFORMATION memory{};
        wchar_t path[MAX_PATH] = L"";
        VirtualQuery(reinterpret_cast<const void*>(address), &memory, sizeof(memory));
        if (memory.Type != MEM_IMAGE ||
            K32GetMappedFileNameW(GetCurrentProcess(), memory.AllocationBase, path, MAX_PATH) == 0) {
            put("  %2d 0x%llx\r\n", index, address);
            return;
        }
        const wchar_t* slash = wcsrchr(path, L'\\');
        put("  %2d %ls+0x%llx\r\n", index, slash != nullptr ? slash + 1 : path,
            address - reinterpret_cast<DWORD64>(memory.AllocationBase));
    }

    void put_thread(HMODULE dbghelp, HANDLE memory, DWORD id, const CONTEXT* registers) {
        PWSTR name = nullptr;
        if (HANDLE thread = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, id)) {
            GetThreadDescription(thread, &name);
            CloseHandle(thread);
        }
        put("\r\nThread %lu \"%ls\"\r\n", id, name != nullptr ? name : L"");
        LocalFree(name);
#ifdef _M_X64
        const auto walk = reinterpret_cast<decltype(&StackWalk64)>(GetProcAddress(dbghelp, "StackWalk64"));
        if (walk == nullptr || registers == nullptr) {
            return;
        }
        CONTEXT context = *registers;
        STACKFRAME64 frame{};
        frame.AddrPC = { context.Rip, 0, AddrModeFlat };
        frame.AddrStack = { context.Rsp, 0, AddrModeFlat };
        frame.AddrFrame = { context.Rbp, 0, AddrModeFlat };
        // The modules are at the same places in the snapshot, so this process's own tables serve for it.
        const auto table = [](HANDLE, DWORD64 address) -> void* {
            DWORD64 base = 0;
            return RtlLookupFunctionEntry(address, &base, nullptr);
        };
        const auto module = [](HANDLE, DWORD64 address) -> DWORD64 {
            void* base = nullptr;
            RtlPcToFileHeader(reinterpret_cast<void*>(address), &base);
            return reinterpret_cast<DWORD64>(base);
        };
        for (int i = 0; i < 64 && walk(IMAGE_FILE_MACHINE_AMD64, memory, nullptr, &frame, &context, nullptr, table, module,
                                      nullptr) && frame.AddrPC.Offset != 0; i++) {
            put_place(i, frame.AddrPC.Offset);
        }
#endif
    }

    BOOL CALLBACK is_a_snapshot(void*, const PMINIDUMP_CALLBACK_INPUT input, PMINIDUMP_CALLBACK_OUTPUT output) {
        if (input->CallbackType == IsProcessSnapshotCallback) {
            output->Status = S_FALSE; // yes
        }
        return TRUE;
    }

    void write_report(const std::filesystem::path& folder, const std::string& program, const char* reached, int seconds) {
        SYSTEMTIME t;
        GetLocalTime(&t);
        wchar_t name[64];
        _snwprintf_s(name, _TRUNCATE, L"stuck-start-%04u-%02u-%02u-%02u%02u%02u", t.wYear, t.wMonth, t.wDay, t.wHour,
            t.wMinute, t.wSecond);
        const std::filesystem::path path = folder / name;
        text = CreateFileW((path.wstring() + L".txt").c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL, nullptr);
        if (text == INVALID_HANDLE_VALUE) {
            return;
        }
        put("%s has been starting for %d seconds: %s.\r\n"
            "If it never came up, please send this file and the .dmp beside it with a report of it.\r\n",
            program.c_str(), seconds, reached);

        const HANDLE self = GetCurrentProcess();
        const auto wanted = PSS_CAPTURE_HANDLES | PSS_CAPTURE_HANDLE_NAME_INFORMATION |
            PSS_CAPTURE_HANDLE_BASIC_INFORMATION | PSS_CAPTURE_HANDLE_TYPE_SPECIFIC_INFORMATION | PSS_CAPTURE_THREADS |
            PSS_CAPTURE_THREAD_CONTEXT | PSS_CREATE_USE_VM_ALLOCATIONS;
        HPSS snapshot = nullptr;
        HANDLE memory = self;
        DWORD error = PssCaptureSnapshot(self, wanted | PSS_CAPTURE_VA_CLONE, CONTEXT_ALL, &snapshot);
        const bool copied = error == ERROR_SUCCESS;
        if (copied) {
            PSS_VA_CLONE_INFORMATION clone{};
            if (PssQuerySnapshot(snapshot, PSS_QUERY_VA_CLONE_INFORMATION, &clone, sizeof(clone)) == ERROR_SUCCESS) {
                memory = clone.VaCloneHandle;
            }
        } else {
            // No room for the copy: the registers alone, and the stacks as they are now, a stuck thread's all the same.
            put("No copy of the memory (error %lu).\r\n", error);
            error = PssCaptureSnapshot(self, wanted, CONTEXT_ALL, &snapshot);
        }

        const HMODULE dbghelp = LoadLibraryExW(L"dbghelp.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        HPSSWALK walk = nullptr;
        if (error == ERROR_SUCCESS && PssWalkMarkerCreate(nullptr, &walk) == ERROR_SUCCESS) {
            PSS_THREAD_ENTRY thread;
            while (PssWalkSnapshot(snapshot, PSS_WALK_THREADS, walk, &thread, sizeof(thread)) == ERROR_SUCCESS) {
                // Not one that has ended, its handle still held.
                if (thread.ThreadId != GetCurrentThreadId() && (thread.Flags & PSS_THREAD_FLAGS_TERMINATED) == 0) {
                    put_thread(dbghelp, memory, thread.ThreadId, thread.ContextRecord);
                }
            }
            PssWalkMarkerFree(walk);
        }
        FlushFileBuffers(text);

        const auto write_dump = reinterpret_cast<decltype(&MiniDumpWriteDump)>(GetProcAddress(dbghelp, "MiniDumpWriteDump"));
        const HANDLE dump = CreateFileW((path.wstring() + L".dmp").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL, nullptr);
        MINIDUMP_CALLBACK_INFORMATION callback{ is_a_snapshot, nullptr };
        const auto type = MINIDUMP_TYPE(MiniDumpWithThreadInfo | MiniDumpWithHandleData | MiniDumpWithUnloadedModules |
            MiniDumpWithIndirectlyReferencedMemory);
        if (write_dump == nullptr || dump == INVALID_HANDLE_VALUE ||
            !write_dump(copied ? HANDLE(snapshot) : self, GetCurrentProcessId(), dump, type, nullptr, nullptr,
                copied ? &callback : nullptr)) {
            put("\r\nNo minidump (error 0x%lx).\r\n", GetLastError());
        }
        if (dump != INVALID_HANDLE_VALUE) {
            CloseHandle(dump);
        }
        if (snapshot != nullptr) {
            PssFreeSnapshot(self, snapshot);
        }
        std::fprintf(stderr, "[combined] start: stuck for %d s (%s), where its threads are: %ls.txt\n", seconds, reached,
            path.c_str());
    }

    void write_went_on(int seconds) {
        put("\r\nThe start went on after %d seconds: it was slow, not stuck.\r\n", seconds);
    }
#else
    bool waits_for_the_player() {
        return false;
    }

    void write_report(const std::filesystem::path&, const std::string&, const char* reached, int seconds) {
        std::fprintf(stderr, "[combined] start: stuck for %d s (%s)\n", seconds, reached);
    }

    void write_went_on(int) {
    }
#endif

    void watch(std::filesystem::path folder, std::string program, int limit) {
        ultramodern::set_native_thread_name("Start Watch");
        int seconds = 0; // stuck in this stretch
        bool was_started = false;
        bool reported = false;
        while (!is_running) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            const bool started = ultramodern::is_game_started();
            const bool idle = has_drawn && !started; // in the launcher
            if (idle || started != was_started || is_running) {
                if (reported) {
                    write_went_on(seconds);
                    std::fprintf(stderr, "[combined] start: went on after %d s\n", seconds);
                    return; // one report a run
                }
                was_started = started;
                seconds = 0;
                continue;
            }
            if (waits_for_the_player()) {
                continue;
            }
            seconds++;
            if (seconds == limit && !reported) {
                write_report(folder, program, started ? "the game was started and has not run a frame yet"
                                                      : "nothing has been drawn yet", seconds);
                reported = true;
            }
        }
    }
}

void start_watch::begin(const std::filesystem::path& folder, const std::string& program) {
    const char* set = std::getenv("COMBINED_START_WATCH");
    const int limit = set != nullptr && std::atoi(set) > 0 ? std::atoi(set) : LIMIT;
    std::thread(watch, folder, program, limit).detach();
}

void start_watch::drew() {
    has_drawn.store(true, std::memory_order_relaxed);
}

void start_watch::running() {
    is_running.store(true, std::memory_order_relaxed);
}
