// Newer releases of the program (updater.h).
//
// Looking asks GitHub's public list of this repository's releases, and sends nothing but the request itself. Nothing is
// downloaded until a player asks for it.
//
// An update is the release's own archive for this system. What is taken and what is not:
// - Only a full release (no draft, no prerelease) with a higher version than this program's.
// - Only over HTTPS, redirects too, from this repository's releases, and only with the SHA-256 GitHub lists for the
//   file: a release without one, or a file that isn't what it says, is refused.
// - Only files, under the archive's one folder: a link, or a path that leads out of the folder, is refused.
//
// It then takes this program's place:
// - NEW: the archive's files are written beside the program, in a folder of their own, and the new program is run there
//   once with --version, which shows that this PC can start it.
// - OLD: each file is swapped by two renames, the one in place into OLD and the new one out of NEW, the program itself
//   last. Windows renames a program that runs, and its DLLs. If one fails, all go back.
// - What isn't in the archive is never touched: with portable.txt, the saves, settings, ROMs and mods are in this
//   folder too.
// - The program ends and, last of all, starts the new one, which removes OLD. A swap cut short (the power went) is
//   undone at the next start: OLD then has files but not the program.
#include "updater.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <mutex>
#include <optional>
#include <system_error>
#include <thread>
#include <utility>

#include "json/json.hpp"
#include "miniz.h"
#include "miniz_zip.h"

#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/netplay/sha256.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>
#elif defined(__EMSCRIPTEN__)
#include <emscripten.h>
#elif defined(__linux__)
#include <csignal>
#include <dirent.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#endif

// cmake/inject.cmake's.
#ifndef COMBINED_VERSION
#define COMBINED_VERSION "0.0.0"
#endif
#ifndef COMBINED_REPO
#define COMBINED_REPO "n64hub/mario-party-trinity-recomp"
#endif
#ifndef MP_PROGRAM_ID
#define MP_PROGRAM_ID "MarioPartyTrinityRecompiled"
#endif

// A build that tests this against a server of its own (docs/updates.md) says where that is, and may then use plain
// HTTP. A release never does.
#ifdef UPDATE_TEST_SERVER
#define UPDATE_LIST UPDATE_TEST_SERVER "/releases"
#define UPDATE_FILES UPDATE_TEST_SERVER "/download/"
#else
#define UPDATE_LIST "https://api.github.com/repos/" COMBINED_REPO "/releases?per_page=20"
#define UPDATE_FILES "https://github.com/" COMBINED_REPO "/releases/download/"
#endif

namespace fs = std::filesystem;

void combined_launcher_start_went_well(); // src/launcher.cpp

namespace {
    constexpr const char* USER_AGENT = MP_PROGRAM_ID;
    constexpr const char* NEW_DIR = "trinity-update-new";
    constexpr const char* OLD_DIR = "trinity-update-old";
    constexpr uint64_t LIST_LIMIT = 8ull << 20;
    constexpr uint64_t ARCHIVE_LIMIT = 512ull << 20;
    constexpr uint64_t UNPACKED_LIMIT = 2048ull << 20;

#if defined(_WIN32) && defined(_M_X64)
    constexpr const char* ARCHIVE_END = "-windows-x64.zip";
#elif defined(__linux__) && defined(__x86_64__)
    constexpr const char* ARCHIVE_END = "-linux-x64.tar.gz";
#else
    constexpr const char* ARCHIVE_END = nullptr;
#endif

    struct State {
        std::mutex m;
        std::condition_variable changed;
        updater::Phase phase = updater::Phase::Idle;
        std::string why;
        std::vector<updater::Release> releases;
        std::atomic<uint64_t> got = 0;
        uint64_t size = 0;
        std::atomic<bool> stop = false;
        bool restart = false;
        bool restart_in_launcher = false;
        bool launcher_asked = false;

        fs::path program;  // this program's file, as it was started
        updater::Way way = updater::Way::ByHand;
        std::vector<std::string> args;
        std::thread tidying;  // removes what an update left
        std::atomic<bool> tidying_stop = false;
    };

    // Never destroyed: a thread may still be at it as the program ends.
    State& state() {
        static State& s = *new State;
        return s;
    }

    // "1.2.3", with a v before it or not, and nothing else.
    std::optional<std::array<uint32_t, 3>> parse(std::string_view s) {
        std::array<uint32_t, 3> v{};
        if (!s.empty() && s.front() == 'v') {
            s.remove_prefix(1);
        }
        for (size_t part = 0; part < 3; part++) {
            size_t digits = 0;
            while (digits < s.size() && s[digits] >= '0' && s[digits] <= '9') {
                v[part] = v[part] * 10 + uint32_t(s[digits++] - '0');
            }
            if (digits == 0 || digits > 6) {
                return std::nullopt;
            }
            s.remove_prefix(digits);
            if (part < 2) {
                if (s.empty() || s.front() != '.') {
                    return std::nullopt;
                }
                s.remove_prefix(1);
            }
        }
        return s.empty() ? std::optional(v) : std::nullopt;
    }

    // ---- HTTPS, the system's ----

    using Sink = std::function<bool(const char* data, size_t size)>;  // false ends it

#if defined(_WIN32)
    struct Handle {
        HINTERNET h = nullptr;
        ~Handle() {
            if (h) {
                WinHttpCloseHandle(h);
            }
        }
        operator HINTERNET() const { return h; }
    };

    std::wstring wide(const std::string& s) {
        std::wstring w(size_t(MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0)), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), int(w.size()));
        return w;
    }

    // WinHTTP follows redirects, but by its default never one from HTTPS to HTTP.
    bool get(const std::string& url, const Sink& sink, std::string& why) {
        const std::wstring address = wide(url);
        URL_COMPONENTS parts = {};
        parts.dwStructSize = sizeof(parts);
        parts.dwHostNameLength = parts.dwUrlPathLength = parts.dwExtraInfoLength = DWORD(-1);
        if (!WinHttpCrackUrl(address.c_str(), 0, 0, &parts)) {
            why = "its address can't be read";
            return false;
        }
#ifndef UPDATE_TEST_SERVER
        if (parts.nScheme != INTERNET_SCHEME_HTTPS) {
            why = "its address isn't an https one";
            return false;
        }
#endif
        const std::wstring host(parts.lpszHostName, parts.dwHostNameLength);
        std::wstring path(parts.lpszUrlPath, parts.dwUrlPathLength);
        path.append(parts.lpszExtraInfo, parts.dwExtraInfoLength);

        const std::wstring agent = wide(USER_AGENT);
        Handle session, connection, request;
        session.h = WinHttpOpen(agent.c_str(), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS, 0);
        if (!session.h) {
            session.h = WinHttpOpen(agent.c_str(), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
                WINHTTP_NO_PROXY_BYPASS, 0);
        }
        if (session.h) {
            WinHttpSetTimeouts(session, 8000, 8000, 15000, 15000);
            connection.h = WinHttpConnect(session, host.c_str(), parts.nPort, 0);
        }
        if (connection.h) {
            request.h = WinHttpOpenRequest(connection, L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER,
                WINHTTP_DEFAULT_ACCEPT_TYPES, parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0);
        }
        if (!request.h || !WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)
            || !WinHttpReceiveResponse(request, nullptr)) {
            why = "GitHub didn't answer (Windows error " + std::to_string(GetLastError()) + ")";
            return false;
        }
        DWORD code = 0;
        DWORD code_size = sizeof(code);
        WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
            &code, &code_size, WINHTTP_NO_HEADER_INDEX);
        if (code != 200) {
            why = "GitHub answered HTTP " + std::to_string(code);
            return false;
        }
        std::vector<char> buffer(64 * 1024);
        for (;;) {
            DWORD read = 0;
            if (!WinHttpReadData(request, buffer.data(), DWORD(buffer.size()), &read)) {
                why = "the connection was lost (Windows error " + std::to_string(GetLastError()) + ")";
                return false;
            }
            if (read == 0) {
                return true;
            }
            if (!sink(buffer.data(), read)) {
                why = "it was stopped";
                return false;
            }
        }
    }
#elif defined(__linux__)
    // libcurl, loaded when it is first needed, with curl.h's numbers, as the engine's src/netplay/mailbox.cpp does.
    struct Curl {
        void* (*init)() = nullptr;
        int (*setopt)(void*, int, ...) = nullptr;
        int (*perform)(void*) = nullptr;
        void (*cleanup)(void*) = nullptr;
        int (*getinfo)(void*, int, ...) = nullptr;
        const char* (*error)(int) = nullptr;
        bool good = false;

        Curl() {
            void* lib = nullptr;
            for (const char* name : { "libcurl.so.4", "libcurl.so", "libcurl-gnutls.so.4" }) {
                if ((lib = dlopen(name, RTLD_NOW | RTLD_LOCAL)) != nullptr) {
                    break;
                }
            }
            if (!lib) {
                return;
            }
            auto global = reinterpret_cast<int (*)(long)>(dlsym(lib, "curl_global_init"));
            init = reinterpret_cast<void* (*)()>(dlsym(lib, "curl_easy_init"));
            setopt = reinterpret_cast<int (*)(void*, int, ...)>(dlsym(lib, "curl_easy_setopt"));
            perform = reinterpret_cast<int (*)(void*)>(dlsym(lib, "curl_easy_perform"));
            cleanup = reinterpret_cast<void (*)(void*)>(dlsym(lib, "curl_easy_cleanup"));
            getinfo = reinterpret_cast<int (*)(void*, int, ...)>(dlsym(lib, "curl_easy_getinfo"));
            error = reinterpret_cast<const char* (*)(int)>(dlsym(lib, "curl_easy_strerror"));
            good = global && init && setopt && perform && cleanup && getinfo && error &&
                global(3 /* CURL_GLOBAL_DEFAULT */) == 0;
        }
    };

    size_t curl_write(char* data, size_t size, size_t count, void* sink) {
        return (*static_cast<const Sink*>(sink))(data, size * count) ? size * count : 0;
    }

    bool get(const std::string& url, const Sink& sink, std::string& why) {
        static const Curl& c = *new Curl;
        void* h = c.good ? c.init() : nullptr;
        if (!h) {
            why = "it needs libcurl (the libcurl4 package), which this system doesn't have";
            return false;
        }
#ifdef UPDATE_TEST_SERVER
        constexpr long PROTOCOLS = 3;  // http, https
#else
        constexpr long PROTOCOLS = 2;  // https
#endif
        const bool set =
            c.setopt(h, 181 /* PROTOCOLS */, PROTOCOLS) == 0 &&
            c.setopt(h, 182 /* REDIR_PROTOCOLS */, PROTOCOLS) == 0 &&
            c.setopt(h, 10002 /* URL */, url.c_str()) == 0 &&
            c.setopt(h, 10018 /* USERAGENT */, USER_AGENT) == 0 &&
            c.setopt(h, 52 /* FOLLOWLOCATION */, 1L) == 0 &&
            c.setopt(h, 68 /* MAXREDIRS */, 5L) == 0 &&
            c.setopt(h, 99 /* NOSIGNAL */, 1L) == 0 &&
            c.setopt(h, 45 /* FAILONERROR */, 1L) == 0 &&
            c.setopt(h, 156 /* CONNECTTIMEOUT_MS */, 8000L) == 0 &&
            c.setopt(h, 19 /* LOW_SPEED_LIMIT */, 1L) == 0 &&
            c.setopt(h, 20 /* LOW_SPEED_TIME */, 15L) == 0 &&
            c.setopt(h, 20011 /* WRITEFUNCTION */, &curl_write) == 0 &&
            c.setopt(h, 10001 /* WRITEDATA */, static_cast<const void*>(&sink)) == 0;
        const int result = set ? c.perform(h) : -1;
        long code = 0;
        c.getinfo(h, 0x200002 /* RESPONSE_CODE */, &code);
        c.cleanup(h);
        if (!set) {
            why = "this system's libcurl is too old";
        } else if (result != 0) {
            why = result == 23 /* the sink's false */ ? "it was stopped"
                : code >= 300 ? "GitHub answered HTTP " + std::to_string(code)
                : std::string("GitHub didn't answer (") + c.error(result) + ")";
        }
        return result == 0;
    }
#elif defined(__EMSCRIPTEN__)
    // The browser's, on this thread, a worker, which may wait for it. GitHub lets any site read its list of releases.
    bool get(const std::string& url, const Sink& sink, std::string& why) {
        const int code = EM_ASM_INT({
            try {
                const request = new XMLHttpRequest();
                request.open("GET", UTF8ToString($0), false);
                request.responseType = "arraybuffer";
                request.send();
                globalThis.trinityAnswer = new Uint8Array(request.response || 0);
                return request.status;
            } catch (e) {
                return 0;
            }
        }, url.c_str());
        if (code != 200) {
            why = code == 0 ? "GitHub didn't answer" : "GitHub answered HTTP " + std::to_string(code);
            return false;
        }
        std::vector<char> answer(size_t(EM_ASM_INT({ return globalThis.trinityAnswer.length; })));
        EM_ASM({
            HEAPU8.set(globalThis.trinityAnswer, $0);
            delete globalThis.trinityAnswer;
        }, answer.data());
        if (!sink(answer.data(), answer.size())) {
            why = "it was stopped";
            return false;
        }
        return true;
    }
#else
    bool get(const std::string&, const Sink&, std::string& why) {
        why = "this system's build can't look for one";
        return false;
    }
#endif

    // ---- the list of releases ----

    std::string text(const nlohmann::json& from, const char* key) {
        const auto it = from.find(key);
        return it != from.end() && it->is_string() ? it->get<std::string>() : std::string();
    }

    bool is_true(const nlohmann::json& from, const char* key) {
        const auto it = from.find(key);
        return it != from.end() && it->is_boolean() && it->get<bool>();
    }

    bool read_list(const std::string& body, std::vector<updater::Release>& out) {
        const nlohmann::json list = nlohmann::json::parse(body, nullptr, false);
        if (!list.is_array()) {
            return false;
        }
        const auto mine = parse(COMBINED_VERSION);
        for (const nlohmann::json& entry : list) {
            if (!entry.is_object() || is_true(entry, "draft") || is_true(entry, "prerelease")) {
                continue;
            }
            const std::string tag = text(entry, "tag_name");
            const auto version = parse(tag);
            if (!version || tag.front() != 'v') {
                continue;
            }
            updater::Release r;
            r.version = tag.substr(1);
            r.notes = text(entry, "body");
            r.newer = mine && *version > *mine;
            if (state().way == updater::Way::Page && r.newer) {
                continue;  // released, and the site has its page in a moment
            }
            const auto assets = entry.find("assets");
            if (ARCHIVE_END && assets != entry.end() && assets->is_array()) {
                const std::string name = std::string(MP_PROGRAM_ID "-") + tag + ARCHIVE_END;
                for (const nlohmann::json& asset : *assets) {
                    if (!asset.is_object() || text(asset, "name") != name) {
                        continue;
                    }
                    const std::string digest = text(asset, "digest");
                    const auto size = asset.find("size");
                    if (digest.size() == 7 + 64 && digest.compare(0, 7, "sha256:") == 0 && size != asset.end() &&
                        size->is_number_unsigned()) {
                        // The address is made here, not taken from the list: this repository's file and no other.
                        r.archive = UPDATE_FILES + tag + "/" + name;
                        r.sha256 = digest.substr(7);
                        r.size = size->get<uint64_t>();
                    }
                }
            }
            out.push_back(std::move(r));
        }
        std::stable_sort(out.begin(), out.end(), [](const updater::Release& a, const updater::Release& b) {
            return *parse(a.version) > *parse(b.version);
        });
        return !out.empty();
    }

    // ---- the archive ----

    struct File {
        std::string path;  // under the archive's folder, with slashes
        bool runs = false;
        std::vector<uint8_t> data;
    };

    // Only plain names, one under the other: nothing that is absolute, leads up, or is another thing on Windows.
    bool good_path(const std::string& path) {
        size_t start = 0;
        for (;;) {
            const size_t end = std::min(path.find('/', start), path.size());
            const std::string_view name = std::string_view(path).substr(start, end - start);
            if (name.empty() || name.front() == ' ' || name.back() == ' ' || name.back() == '.') {
                return false;  // "." and ".." too
            }
            for (const char c : name) {
                if (c < ' ' || c > '~' || std::strchr("\\:*?\"<>|", c)) {
                    return false;
                }
            }
            if (end == path.size()) {
                return true;
            }
            start = end + 1;
        }
    }

    // Takes an entry of the archive: whether it may be there, and its place under the archive's folder.
    bool under(const std::string& top, std::string name, bool folder, std::string& path) {
        if (folder && !name.empty() && name.back() == '/') {
            name.pop_back();
        }
        if (folder && name == top) {
            path.clear();
            return true;
        }
        if (name.compare(0, top.size() + 1, top + "/") != 0) {
            return false;
        }
        path = name.substr(top.size() + 1);
        return good_path(path);
    }

    [[maybe_unused]] bool unzip(const std::vector<uint8_t>& archive, const std::string& top, std::vector<File>& files) {
        mz_zip_archive zip{};
        if (!mz_zip_reader_init_mem(&zip, archive.data(), archive.size(), 0)) {
            return false;
        }
        bool good = true;
        uint64_t total = 0;
        for (mz_uint i = 0; good && i < mz_zip_reader_get_num_files(&zip); i++) {
            mz_zip_archive_file_stat stat;
            File file;
            good = mz_zip_reader_file_stat(&zip, i, &stat) && !stat.m_is_encrypted && stat.m_is_supported &&
                ((stat.m_external_attr >> 16) & 0170000) != 0120000 &&  // a link
                under(top, stat.m_filename, stat.m_is_directory, file.path) &&
                (total += stat.m_uncomp_size) <= UNPACKED_LIMIT;
            if (!good || stat.m_is_directory) {
                continue;
            }
            file.data.resize(size_t(stat.m_uncomp_size));
            good = file.data.empty() || mz_zip_reader_extract_to_mem(&zip, i, file.data.data(), file.data.size(), 0);
            files.push_back(std::move(file));
        }
        mz_zip_reader_end(&zip);
        return good;
    }

    bool gunzip(const std::vector<uint8_t>& in, std::vector<uint8_t>& out) {
        if (in.size() < 18 || in[0] != 0x1f || in[1] != 0x8b || in[2] != 8) {
            return false;
        }
        const uint8_t flags = in[3];
        size_t at = 10;
        if (flags & 4) {
            at += 2 + size_t(in[10] | (in[11] << 8));
        }
        for (const uint8_t text_flag : { uint8_t(8), uint8_t(16) }) {  // a name, a comment
            if (flags & text_flag) {
                while (at < in.size() && in[at] != 0) {
                    at++;
                }
                at++;
            }
        }
        if (flags & 2) {
            at += 2;
        }
        if (at + 8 > in.size()) {
            return false;
        }
        // The last four bytes are the size, which the unpacking then has to come to.
        const uint8_t* tail = in.data() + in.size() - 4;
        const uint64_t size = uint32_t(tail[0]) | uint32_t(tail[1]) << 8 | uint32_t(tail[2]) << 16 | uint32_t(tail[3]) << 24;
        if (size > UNPACKED_LIMIT) {
            return false;
        }
        out.resize(size_t(size));
        return tinfl_decompress_mem_to_mem(out.data(), out.size(), in.data() + at, in.size() - at - 8, 0) == out.size();
    }

    [[maybe_unused]] bool untar(const std::vector<uint8_t>& archive, const std::string& top, std::vector<File>& files) {
        std::vector<uint8_t> tar;
        if (!gunzip(archive, tar)) {
            return false;
        }
        const auto field = [&](size_t at, size_t length) {
            const char* p = reinterpret_cast<const char*>(tar.data()) + at;
            return std::string(p, strnlen(p, length));
        };
        std::string long_name;
        for (size_t at = 0; at + 512 <= tar.size();) {
            if (tar[at] == 0) {
                return true;  // the empty block at its end
            }
            const uint64_t size = std::strtoull(field(at + 124, 12).c_str(), nullptr, 8);
            const unsigned long mode = std::strtoul(field(at + 100, 8).c_str(), nullptr, 8);
            const char type = char(tar[at + 156]);
            const size_t data = at + 512;
            if (size > tar.size() - data) {
                return false;
            }
            std::string name = field(at, 100);
            if (std::memcmp(tar.data() + at + 257, "ustar\0", 6) == 0 && tar[at + 345] != 0) {
                name = field(at + 345, 155) + "/" + name;
            }
            if (!long_name.empty()) {
                name = std::exchange(long_name, std::string());
            }
            if (type == 'L') {  // GNU's: the next entry's name, when it is longer than 100
                long_name = field(data, size_t(size));
            } else if (type == '0' || type == 0 || type == '5') {
                File file;
                if (!under(top, name, type == '5', file.path)) {
                    return false;
                }
                if (type != '5') {
                    file.runs = (mode & 0100) != 0;
                    file.data.assign(tar.begin() + ptrdiff_t(data), tar.begin() + ptrdiff_t(data + size));
                    files.push_back(std::move(file));
                }
            } else {
                return false;  // a link, a device
            }
            at = data + size_t((size + 511) / 512 * 512);
        }
        return false;
    }

    // ---- taking the program's place ----

    std::string error_text(const std::error_code& ec) {
        return ec.message();
    }

    // A scanner may hold a file for a moment after it was written.
    bool move(const fs::path& from, const fs::path& to, std::error_code& ec) {
        for (int i = 0; i < 20; i++) {
            fs::rename(from, to, ec);
            if (!ec) {
                return true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        return false;
    }

    // Starts the program at path with --version, and says whether it ran and ended well.
    bool starts(const fs::path& path) {
        constexpr int SECONDS = 30;
#if defined(_WIN32)
        std::wstring line = L"\"" + path.wstring() + L"\" --version";
        STARTUPINFOW si = {};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi = {};
        // Inherited: a DLL that isn't there ends it with an error code, and no box.
        const UINT mode = SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
        const BOOL made = CreateProcessW(path.c_str(), line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr,
            path.parent_path().c_str(), &si, &pi);
        SetErrorMode(mode);
        if (!made) {
            return false;
        }
        DWORD code = 1;
        if (WaitForSingleObject(pi.hProcess, SECONDS * 1000) != WAIT_OBJECT_0) {
            TerminateProcess(pi.hProcess, 1);
            WaitForSingleObject(pi.hProcess, 5000);
        } else {
            GetExitCodeProcess(pi.hProcess, &code);
        }
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return code == 0;
#elif defined(__linux__)
        std::string file = path.string();
        char version[] = "--version";
        char* args[] = { file.data(), version, nullptr };
        posix_spawn_file_actions_t actions;
        posix_spawn_file_actions_init(&actions);
        posix_spawn_file_actions_addopen(&actions, 1, "/dev/null", O_WRONLY, 0);
        pid_t child = 0;
        const bool made = posix_spawn(&child, file.c_str(), &actions, nullptr, args, environ) == 0;
        posix_spawn_file_actions_destroy(&actions);
        if (!made) {
            return false;
        }
        int status = 0;
        for (int i = 0; i < SECONDS * 20; i++) {
            const pid_t ended = waitpid(child, &status, WNOHANG);
            if (ended == child) {
                return WIFEXITED(status) && WEXITSTATUS(status) == 0;
            }
            if (ended < 0) {
                return false;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        kill(child, SIGKILL);  // our own child, not waited for yet: the number is still its
        waitpid(child, &status, 0);
        return false;
#else
        (void)path;
        return false;
#endif
    }

    bool write(const fs::path& path, const File& file, std::error_code& ec) {
        fs::create_directories(path.parent_path(), ec);
        if (ec) {
            return false;
        }
        {
            std::ofstream out(path, std::ios::binary | std::ios::trunc);
            out.write(reinterpret_cast<const char*>(file.data.data()), std::streamsize(file.data.size()));
            out.flush();
            if (!out.good()) {
                ec = std::make_error_code(std::errc::io_error);
                return false;
            }
        }
        if (file.runs) {
            fs::permissions(path, fs::perms::owner_exec | fs::perms::group_exec | fs::perms::others_exec,
                fs::perm_options::add, ec);
        }
        return !ec;
    }

    // Whether OLD has files of a swap that didn't get to the program: they belong back in its folder.
    bool cut_short(const fs::path& old, const fs::path& program) {
        std::error_code ec;
        return fs::is_directory(old, ec) && !fs::exists(old / program.filename(), ec);
    }

    // Puts files in program's folder, in place of those there; program's own is main_file. All of it, or nothing.
    bool replace(std::vector<File>& files, const std::string& main_file, const fs::path& program, std::string& why) {
        const fs::path dir = program.parent_path();
        const fs::path fresh = dir / NEW_DIR;
        const fs::path old = dir / OLD_DIR;
        std::error_code ec;

        // The program keeps the name it was given here, and is swapped last.
        const auto main_at = std::find_if(files.begin(), files.end(), [&](const File& f) { return f.path == main_file; });
        if (main_at == files.end()) {
            why = "the program isn't in the download";
            return false;
        }
        std::rotate(main_at, main_at + 1, files.end());
        const auto place = [&](const File& f) {
            return &f == &files.back() ? program.filename() : fs::path(f.path);
        };

        const auto clear = [&](const fs::path& folder) {
            std::error_code ignored;
            fs::remove_all(folder, ignored);
        };
        if (cut_short(old, program)) {
            why = "the last update has to be put back first. Start the program again";
            return false;
        }
        clear(fresh);
        clear(old);
        if (fs::exists(old, ec)) {
            why = "the last update's old files are still in use. Restart the PC and try again";
            return false;
        }
        for (const File& f : files) {
            if (!write(fresh / place(f), f, ec)) {
                why = "the new version could not be written in the program's folder (" + error_text(ec) + ")";
                clear(fresh);
                return false;
            }
        }
        if (!starts(fresh / program.filename())) {
            why = "the new version doesn't start on this PC";
            clear(fresh);
            return false;
        }

        std::vector<std::pair<fs::path, fs::path>> moved;  // from, to
        const auto swap = [&](const fs::path& from, const fs::path& to) {
            fs::create_directories(to.parent_path(), ec);
            if (ec || !move(from, to, ec)) {
                return false;
            }
            moved.emplace_back(from, to);
            return true;
        };
        for (const File& f : files) {
            const fs::path at = place(f);
            const bool there = fs::exists(fs::symlink_status(dir / at, ec));
            if ((there && !swap(dir / at, old / at)) || !swap(fresh / at, dir / at)) {
                why = at.generic_string() + " could not be replaced (" + error_text(ec) + ")";
                bool back = true;
                for (auto m = moved.rbegin(); m != moved.rend(); ++m) {
                    back = move(m->second, m->first, ec) && back;
                }
                clear(fresh);
                if (back) {
                    clear(old);
                } else {
                    why += ", and not every file could be put back: start the program again to finish that";
                }
                return false;
            }
        }
        clear(fresh);
        return true;
    }

    // At the start: a swap that ended has the old program in OLD, which can go. One that didn't is undone.
    void tidy(const fs::path& program) {
        const fs::path dir = program.parent_path();
        const fs::path old = dir / OLD_DIR;
        std::error_code ec;
        if (cut_short(old, program)) {
            std::vector<fs::path> files;
            for (auto it = fs::recursive_directory_iterator(old, ec); !ec && it != fs::recursive_directory_iterator();
                 it.increment(ec)) {
                if (!it->is_directory(ec)) {
                    files.push_back(it->path());
                }
            }
            for (const fs::path& from : files) {
                const fs::path at = from.lexically_relative(old);
                // The new one goes back into NEW first: Windows renames a DLL this program has loaded, but never
                // replaces it.
                const fs::path aside = dir / NEW_DIR / at;
                if (fs::exists(fs::symlink_status(dir / at, ec))) {
                    fs::create_directories(aside.parent_path(), ec);
                    move(dir / at, aside, ec);
                }
                if (!move(from, dir / at, ec)) {
                    std::fprintf(stderr, "[update] %s could not be put back: %s\n", at.generic_string().c_str(),
                        error_text(ec).c_str());
                    return;  // kept for the next start
                }
            }
        }
        if (fs::exists(old, ec) || fs::exists(dir / NEW_DIR, ec)) {
            state().tidying = std::thread([dir] {
                // The last version may still be ending, and Windows keeps a running program's file.
                for (int i = 0; i < 30 && !state().tidying_stop; i++) {
                    std::error_code gone, gone_too;
                    fs::remove_all(dir / NEW_DIR, gone);
                    fs::remove_all(dir / OLD_DIR, gone_too);
                    if (!gone && !gone_too) {
                        return;
                    }
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                }
            });
        }
    }

    // ---- the two threads ----

    void become(updater::Phase phase, const std::string& why = {}) {
        State& s = state();
        std::lock_guard lock(s.m);
        s.phase = phase;
        s.why = why;
        s.changed.notify_all();
    }

    void look_now() {
        std::string body, why;
        const bool answered = get(UPDATE_LIST, [&](const char* data, size_t size) {
            body.append(data, size);
            return body.size() <= LIST_LIMIT && !state().stop;
        }, why);
        std::vector<updater::Release> list;
        if (answered && !read_list(body, list)) {
            why = "GitHub's answer can't be read";
        }
        if (list.empty()) {
            std::fprintf(stderr, "[update] no list of releases: %s\n", why.c_str());
            become(updater::Phase::NoAnswer, why);
            return;
        }
        {
            State& s = state();
            std::lock_guard lock(s.m);
            s.releases = std::move(list);
        }
        become(updater::Phase::Looked);
    }

    void install_now(const updater::Release& release) {
        State& s = state();
        std::vector<uint8_t> archive;
        archive.reserve(size_t(release.size));
        std::string why;
        bool answered = get(release.archive, [&](const char* data, size_t size) {
            if (archive.size() + size > release.size) {
                return false;
            }
            archive.insert(archive.end(), data, data + size);
            s.got = archive.size();
            return !s.stop.load();
        }, why);
        if (answered && archive.size() < release.size) {  // WinHTTP takes a connection that ends early for the end
            answered = false;
            why = "the connection was lost";
        }
        {
            std::lock_guard lock(s.m);
            if (s.stop) {
                s.phase = updater::Phase::Looked;
                s.changed.notify_all();
                return;
            }
            if (answered) {
                s.phase = updater::Phase::Installing;
            }
        }
        if (!answered) {
            become(updater::Phase::Failed, "The download failed: " + why + ".");
            return;
        }
        if (netplay::hex(netplay::sha256(archive.data(), archive.size()).data(), 32) != release.sha256) {
            become(updater::Phase::Failed, "The download is damaged: it isn't the file the release has.");
            return;
        }
        const std::string top = release.archive.substr(release.archive.rfind('/') + 1);
        std::vector<File> files;
#ifdef _WIN32
        const std::string main_file = MP_PROGRAM_ID ".exe";
        const bool unpacked = unzip(archive, top.substr(0, top.size() - 4), files);
#else
        const std::string main_file = MP_PROGRAM_ID;
        const bool unpacked = untar(archive, top.substr(0, top.size() - 7), files);
#endif
        if (!unpacked) {
            become(updater::Phase::Failed, "The download can't be unpacked.");
            return;
        }
        archive = {};
        s.tidying_stop = true;
        if (s.tidying.joinable()) {
            s.tidying.join();
        }
        if (!replace(files, main_file, s.program, why)) {
            std::fprintf(stderr, "[update] %s\n", why.c_str());
            become(updater::Phase::Failed, "Not updated: " + why + ".");
            return;
        }
        become(updater::Phase::Installed);
    }

    // Starts the program again in this one's place, as the last thing it does: with the same arguments, or for its
    // launcher with --launcher alone.
    void start_again() {
        State& s = state();
#if defined(_WIN32)
        std::wstring line = s.restart_in_launcher ? L"\"" + s.program.wstring() + L"\" --launcher" : GetCommandLineW();
        STARTUPINFOW si = {};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi = {};
        if (CreateProcessW(s.program.c_str(), line.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
        } else {
            std::fprintf(stderr, "[update] the program didn't start again (Windows error %lu)\n", GetLastError());
        }
#elif defined(__linux__)
        // The same process, so whatever waits for the program (a terminal, a Steam Deck) goes on waiting. Its files and
        // sockets close, and the signals are as a program expects them.
        if (s.restart_in_launcher) {
            s.args = { s.program.string(), "--launcher" };
        }
        std::vector<char*> args;
        for (std::string& a : s.args) {
            args.push_back(a.data());
        }
        args.push_back(nullptr);
        if (DIR* fds = opendir("/proc/self/fd")) {
            while (const dirent* entry = readdir(fds)) {
                const int fd = std::atoi(entry->d_name);
                if (fd > 2) {
                    fcntl(fd, F_SETFD, fcntl(fd, F_GETFD) | FD_CLOEXEC);
                }
            }
            closedir(fds);
        }
        std::signal(SIGPIPE, SIG_DFL);
        sigset_t none;
        sigemptyset(&none);
        sigprocmask(SIG_SETMASK, &none, nullptr);
        std::fflush(nullptr);
        execv(s.program.c_str(), args.data());
        std::perror("[update] the program didn't start again");
#endif
    }

    fs::path own_file() {
#if defined(_WIN32)
        std::wstring path(32768, L'\0');
        path.resize(GetModuleFileNameW(nullptr, path.data(), DWORD(path.size())));
        return path;
#elif defined(__linux__)
        std::error_code ec;
        return fs::read_symlink("/proc/self/exe", ec);
#else
        return {};
#endif
    }
}

bool updater::begin(int argc, char** argv) {
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--version") == 0) {
            std::puts(COMBINED_VERSION);
            return false;
        }
    }
    State& s = state();
    s.launcher_asked = std::any_of(argv + 1, argv + argc, [](const char* a) { return std::strcmp(a, "--launcher") == 0; });
    s.args.assign(argv, argv + argc);
    s.program = own_file();
    std::error_code ec;
    const char* launcher = std::getenv("RECOMPLAUNCHER_DATA");
    // A release's folder has the program and assets/ side by side, and is where the program works. A build run from its
    // repository's root isn't, and nothing there is replaced.
    const bool release = ARCHIVE_END != nullptr && !s.program.empty() && s.program.has_parent_path() &&
        fs::is_directory(s.program.parent_path() / "assets", ec) &&
        fs::equivalent(s.program.parent_path(), fs::current_path(ec), ec);
#ifdef __EMSCRIPTEN__
    s.way = Way::Page;
    return true;
#endif
    if (launcher && *launcher) {
        s.way = Way::Launcher;
    } else if (release) {
        s.way = Way::Here;
        tidy(s.program);
    }
    return true;
}

void updater::end() {
    State& s = state();
    s.stop = true;
    std::unique_lock lock(s.m);
    s.changed.wait(lock, [&] { return s.phase != Phase::Installing; });
    combined_launcher_start_went_well();
    if (s.restart || s.restart_in_launcher) {
        start_again();
    }
}

updater::Way updater::way() {
    return state().way;
}

updater::View updater::view() {
    State& s = state();
    std::lock_guard lock(s.m);
    return { s.phase, s.why, s.got, s.size };
}

std::vector<updater::Release> updater::releases() {
    State& s = state();
    std::lock_guard lock(s.m);
    return s.releases;
}

void updater::look() {
    State& s = state();
    std::lock_guard lock(s.m);
    if (s.phase == Phase::Idle || s.phase == Phase::NoAnswer) {
        s.phase = Phase::Looking;
        s.why.clear();
        std::thread(look_now).detach();
    }
}

void updater::install() {
    State& s = state();
    std::lock_guard lock(s.m);
    if ((s.phase != Phase::Looked && s.phase != Phase::Failed) || s.way != Way::Here || s.releases.empty()) {
        return;
    }
    const Release& newest = s.releases.front();
    if (!newest.newer || newest.archive.empty() || newest.size > ARCHIVE_LIMIT) {
        return;
    }
    s.phase = Phase::Downloading;
    s.why.clear();
    s.got = 0;
    s.size = newest.size;
    s.stop = false;
    std::thread(install_now, newest).detach();
}

void updater::cancel() {
    State& s = state();
    std::lock_guard lock(s.m);
    if (s.phase == Phase::Downloading) {
        s.stop = true;
    }
}

void updater::restart() {
    State& s = state();
    std::lock_guard lock(s.m);
    s.restart = s.phase == Phase::Installed;
}

void updater::restart_in_launcher() {
    State& s = state();
    std::lock_guard lock(s.m);
    s.restart_in_launcher = true;
}

bool updater::launcher_asked() {
    return state().launcher_asked;
}

std::string updater::page() {
    return "https://github.com/" COMBINED_REPO "/releases/latest";
}
