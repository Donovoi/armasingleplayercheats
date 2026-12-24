// Omega Kit native memory observer. Watches one game handle until exit.
// No injection, address-space access, working-set trimming or process control.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define PSAPI_VERSION 2
#include <windows.h>
#include <psapi.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

namespace {
constexpr unsigned interval = 2000;
constexpr unsigned warmup = 45000;
constexpr unsigned traceLimit = 512 * 1024;
constexpr int lowCommit = 1024, clearCommit = 1536;
enum Level { normal, sustained, runaway, low };

struct Memory {
    int committed, resident, available, headroom;
};

int mib(ULONGLONG bytes) {
    ULONGLONG value = bytes >> 20;
    return value > INT_MAX ? INT_MAX : static_cast<int>(value);
}

bool readMemory(HANDLE process, Memory& m) {
    PROCESS_MEMORY_COUNTERS_EX p{};
    p.cb = sizeof(p);
    MEMORYSTATUSEX ram{};
    ram.dwLength = sizeof(ram);
    PERFORMANCE_INFORMATION perf{};
    perf.cb = sizeof(perf);
    if (!GetProcessMemoryInfo(process, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&p), p.cb)
        || !GlobalMemoryStatusEx(&ram) || !GetPerformanceInfo(&perf, perf.cb)
        || !perf.PageSize || !perf.CommitLimit) return false;
    // ullAvailPageFile can reflect the observer's own limit. Use system totals.
    SIZE_T pages = perf.CommitLimit > perf.CommitTotal ? perf.CommitLimit - perf.CommitTotal : 0;
    m = {mib(p.PrivateUsage), mib(p.WorkingSetSize), mib(ram.ullAvailPhys), mib(pages * perf.PageSize)};
    return true;
}

struct Alarm {
    Level level = normal;
    int growth = 0, seconds = 0;
};

class Trend {
    struct Sample { ULONGLONG ms; int mb; };
    // Fixed storage covers 5 minutes even with a growing game heap.
    Sample samples[151]{};
    int count = 0, consecutiveLow = 0, recovering = 0;
    Level candidate = normal;
    Alarm current{};

    int rises(int intervals, int threshold) const {
        int n = 0;
        for (int i = count - intervals; i < count; ++i)
            if (samples[i].mb - samples[i-1].mb >= threshold) ++n;
        return n;
    }

    Alarm window(int intervals) const {
        const Sample& first = samples[count-1-intervals];
        const Sample& last = samples[count-1];
        int delta = last.mb - first.mb;
        return {normal, delta > 0 ? delta : 0, static_cast<int>((last.ms - first.ms + 500) / 1000)};
    }

public:
    // Called once per sample. No growth decisions across sleep or missed samples.
    Alarm update(ULONGLONG elapsed, int committed, int headroom) {
        if (count && elapsed - samples[count-1].ms > interval * 2) {
            count = consecutiveLow = recovering = 0;
        }
        if (count && samples[0].ms < warmup) count = 0;
        if (count == 151) {
            for (int i = 1; i < count; ++i) samples[i-1] = samples[i];
            --count;
        }
        samples[count++] = {elapsed, committed};
        Alarm next = window(count > 31 ? 30 : count - 1);
        if (count >= 31 && next.seconds <= 72 && next.growth >= 512
            && rises(30, 4) >= 20 && rises(6, 4) >= 3)
            next.level = sustained;
        // Catch slower accumulation across ten independent half-minute
        // blocks. Require a recent rise so a plateau can clear the warning.
        if (count == 151 && next.level == normal) {
            Alarm longRun = window(150);
            int blocks = 0;
            for (int i = 15; i <= 150; i += 15)
                if (samples[i].mb - samples[i-15].mb >= 16) ++blocks;
            if (longRun.seconds <= 360 && longRun.growth >= 384 && blocks >= 9
                && window(15).growth >= 16) {
                next = longRun;
                next.level = sustained;
            }
        }
        if (count >= 7) {
            Alarm fast = window(6);
            if (fast.seconds <= 15 && fast.growth >= 1024 && rises(6, 32) >= 5) {
                next = fast;
                next.level = runaway;
            }
        }
        // Commit exhaustion can affect the entire PC, even during initial loading.
        if (headroom <= lowCommit) {
            if (consecutiveLow < 2) ++consecutiveLow;
        } else consecutiveLow = 0;
        if (consecutiveLow >= 2 || (current.level == low && headroom <= clearCommit)) next.level = low;

        if (next.level < current.level) {
            if (candidate != next.level) recovering = 0;
            candidate = next.level;
            if (++recovering < 3) return current;
        }
        recovering = 0;
        current = next;
        return current;
    }
};

bool digits(const wchar_t* s, size_t min, size_t max) {
    size_t n = wcslen(s);
    if (n < min || n > max) return false;
    for (size_t i = 0; i < n; ++i) if (s[i] < L'0' || s[i] > L'9') return false;
    return true;
}

bool gameImage(HANDLE process) {
    wchar_t name[32768];
    DWORD length = _countof(name);
    if (!QueryFullProcessImageNameW(process, 0, name, &length)) return false;
    const wchar_t* base = wcsrchr(name, L'\\');
    return base && (!_wcsicmp(base+1, L"ArmaReforgerSteam.exe")
        || !_wcsicmp(base+1, L"ArmaReforgerSteamDiag.exe"));
}

using Path = wchar_t[1024];

bool atomicWrite(const wchar_t* path, const char* data, int bytes) {
    Path pending;
    if (bytes <= 0 || _snwprintf(pending, _countof(pending), L"%ls.%lu.tmp",
        path, GetCurrentProcessId()) < 0) return false;
    HANDLE f = CreateFileW(pending, GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    bool ok = WriteFile(f, data, bytes, &written, nullptr) && written == static_cast<DWORD>(bytes);
    CloseHandle(f);
    if (ok && MoveFileExW(pending, path, MOVEFILE_REPLACE_EXISTING)) return true;
    DeleteFileW(pending);
    return false; // The reader may still hold the previous snapshot. Retry at the next sample.
}

struct Output {
    Path live, incident, trace, previous;
    char session[17]{};
    unsigned seq = 0;
    Level last = normal;

    bool setup(const wchar_t* dir, const wchar_t* id) {
        if (!digits(id, 8, 16) || !*dir || wcslen(dir) > _countof(live) - 80) return false;
        DWORD flags = GetFileAttributesW(dir);
        if (flags == INVALID_FILE_ATTRIBUTES || !(flags & FILE_ATTRIBUTE_DIRECTORY)) return false;
        for (int i = 0; id[i]; ++i) session[i] = static_cast<char>(id[i]);
        _snwprintf(live, _countof(live), L"%ls\\OmegaMemory-%ls.txt", dir, id);
        _snwprintf(incident, _countof(incident), L"%ls\\OmegaMemoryLast.txt", dir);
        _snwprintf(trace, _countof(trace), L"%ls\\OmegaMemory.csv", dir);
        _snwprintf(previous, _countof(previous), L"%ls\\OmegaMemoryPrevious.csv", dir);
        return true;
    }

    void append(const char* line, int bytes) {
        static const char header[] =
            "UTC,session,seq,privateMiB,workingMiB,availablePhysicalMiB,commitHeadroomMiB,level,growthMiB,windowSec\r\n";
        if (bytes <= 0) return;
        for (int attempt = 0; attempt < 2; ++attempt) {
            HANDLE f = CreateFileW(trace, FILE_APPEND_DATA | FILE_READ_ATTRIBUTES,
                FILE_SHARE_READ, nullptr, OPEN_ALWAYS, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
            if (f == INVALID_HANDLE_VALUE) return;
            BY_HANDLE_FILE_INFORMATION info{};
            if (!GetFileInformationByHandle(f, &info) || info.nNumberOfLinks != 1
                || (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
                CloseHandle(f);
                return;
            }
            if (info.nFileSizeHigh || info.nFileSizeLow > traceLimit - bytes) {
                CloseHandle(f);
                if (attempt || !MoveFileExW(trace, previous, MOVEFILE_REPLACE_EXISTING)) return;
                continue;
            }
            DWORD written = 0;
            if (!info.nFileSizeLow) WriteFile(f, header, sizeof(header)-1, &written, nullptr);
            WriteFile(f, line, bytes, &written, nullptr);
            CloseHandle(f);
            return;
        }
    }

    bool publish(Memory m, Alarm alarm) {
        ++seq;
        char line[256], stamp[20];
        SYSTEMTIME utc;
        GetSystemTime(&utc);
        snprintf(stamp, sizeof(stamp), "%04u%02u%02u%02u%02u%02u",
            utc.wYear, utc.wMonth, utc.wDay, utc.wHour, utc.wMinute, utc.wSecond);
        int n = snprintf(line, sizeof(line), "1|%s|%u|%d|%d|%d|%d|%d|%d|%d",
            session, seq, m.committed, m.resident, m.available, m.headroom,
            alarm.level, alarm.growth, alarm.seconds);
        bool ok = atomicWrite(live, line, n);
        if (alarm.level != normal) {
            int extra = snprintf(line+n, sizeof(line)-n, "|%s", stamp);
            atomicWrite(incident, line, n+extra);
        }
        if (seq % 5 == 1 || alarm.level != normal || last != alarm.level) {
            n = snprintf(line, sizeof(line), "%s,%s,%u,%d,%d,%d,%d,%d,%d,%d\r\n",
                stamp, session, seq, m.committed, m.resident, m.available, m.headroom,
                alarm.level, alarm.growth, alarm.seconds);
            append(line, n);
        }
        last = alarm.level;
        return ok;
    }
};

int watch(DWORD pid, const wchar_t* id, const wchar_t* dir) {
    Output out{};
    if (!out.setup(dir, id)) return 2;
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, pid);
    if (!process) return 3;
    if (!gameImage(process)) { CloseHandle(process); return 4; }
    Trend trend;
    ULONGLONG start = GetTickCount64();
    DWORD wait = WaitForSingleObject(process, 0);
    bool published = false;
    while (wait == WAIT_TIMEOUT) {
        Memory m{};
        if (readMemory(process, m)) {
            Alarm alarm = trend.update(GetTickCount64()-start, m.committed, m.headroom);
            if (out.publish(m, alarm)) published = true;
        }
        wait = WaitForSingleObject(process, interval);
    }
    CloseHandle(process);
    if (published) DeleteFileW(out.live);
    return wait == WAIT_OBJECT_0 ? 0 : 5;
}

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "Failed line %d: %s\n", __LINE__, #expr); return 1; } } while (0)
int selfTest(const wchar_t* dir) {
    Trend load, slow, fast, pressure, gap, boundary;
    Alarm a;
    for (unsigned i = 0; i < 100; ++i) {
        int mb = i < 23 ? 200 * i : (i < 42 ? 5000 : 11000);
        CHECK(load.update(i*interval, mb, 4000).level == normal);
    }
    for (unsigned i = 0; i <= 29; ++i) {
        a = boundary.update(i*interval, 512 + 240*i, 4000);
        CHECK(a.level == (i < 29 ? normal : runaway));
    }
    for (unsigned i = 0; i <= 30; ++i) {
        a = slow.update(warmup + i*interval, 5400 + 19*i, 4000);
        CHECK(a.level == (i == 30 ? sustained : normal));
    }
    CHECK(a.growth == 570 && a.seconds == 60);
    for (unsigned i = 31; i < 43; ++i) a = slow.update(warmup + i*interval, 5970, 4000);
    CHECK(a.level == normal);
    Trend drift, step;
    for (unsigned i = 0; i <= 150; ++i) {
        a = drift.update(warmup + i*interval, 5400 + 3*i, 4000);
        CHECK(a.level == (i == 150 ? sustained : normal));
        CHECK(step.update(warmup + i*interval, i < 90 ? 5400 : 8000, 4000).level == normal);
    }
    CHECK(a.growth == 450 && a.seconds == 300);
    for (unsigned i = 151; i < 170; ++i) a = drift.update(warmup + i*interval, 5850, 4000);
    CHECK(a.level == normal);
    // Original shutdown's approximate observed rate, used here as synthetic private growth.
    for (unsigned i = 0; i <= 6; ++i) {
        a = fast.update(warmup + i*interval, 13882 + 538*i, 4000);
        CHECK(a.level == (i == 6 ? runaway : normal));
    }
    CHECK(a.growth == 3228 && a.seconds == 12);
    for (unsigned i = 7; i <= 10; ++i) {
        a = fast.update(warmup + i*interval, 17110, 4000);
        CHECK(a.level == (i < 10 ? runaway : normal));
    }
    for (unsigned i = 0; i < 6; ++i) CHECK(gap.update(warmup+i*interval, 6000+500*i, 4000).level == normal);
    CHECK(gap.update(warmup+30000, 9000, 4000).level == normal);
    CHECK(pressure.update(0, 4000, 1024).level == normal);
    CHECK(pressure.update(2000, 4000, 1010).level == low);
    CHECK(pressure.update(4000, 4000, 1536).level == low);
    CHECK(pressure.update(6000, 4000, 4096).level == low);
    CHECK(pressure.update(8000, 4000, 4096).level == low);
    CHECK(pressure.update(10000, 4000, 4096).level == normal);
    CHECK(!digits(L"123/5678", 8, 16));
    CHECK(!digits(L"1234567", 8, 16));
    CHECK(!digits(L"12345678901234567", 8, 16));
    HANDLE self = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, GetCurrentProcessId());
    CHECK(self != nullptr);
    Memory m{};
    CHECK(readMemory(self, m));
    CloseHandle(self);
    CHECK(m.available > 0 && m.resident > 0);
    if (dir) {
        // The optional directory is dedicated to tests. Never reuse an existing folder.
        CHECK(CreateDirectoryW(dir, nullptr));
        Output out{};
        CHECK(out.setup(dir, L"0123456789"));
        CHECK(out.publish({8000, 5400, 7000, 20000}, {runaway, 3096, 12}));
        CHECK(out.publish({8100, 5410, 7100, 21000}, {}));
        char line[256]{};
        FILE* f = _wfopen(out.live, L"rb");
        CHECK(f && fgets(line, sizeof(line), f));
        fclose(f);
        CHECK(!strcmp(line, "1|0123456789|2|8100|5410|7100|21000|0|0|0"));
        f = _wfopen(out.incident, L"rb");
        CHECK(f && fgets(line, sizeof(line), f));
        fclose(f);
        const char* expected = "1|0123456789|1|8000|5400|7000|20000|2|3096|12|";
        CHECK(!strncmp(line, expected, strlen(expected)) && strlen(line) == strlen(expected)+14);
        CHECK(GetFileAttributesW(out.trace) != INVALID_FILE_ATTRIBUTES);
    }
    puts("Memory observer tests passed.");
    return 0;
}
} // namespace

int wmain(int argc, wchar_t** argv) {
    if ((argc == 2 || argc == 3) && !wcscmp(argv[1], L"--self-test"))
        return selfTest(argc == 3 ? argv[2] : nullptr);
    if (argc != 4 || !digits(argv[1], 1, 10)) return 2;
    ULONGLONG pid = _wcstoui64(argv[1], nullptr, 10);
    if (!pid || pid > MAXDWORD) return 2;
    return watch(static_cast<DWORD>(pid), argv[2], argv[3]);
}
