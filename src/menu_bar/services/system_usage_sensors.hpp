#pragma once
struct UsageDetails {
    // Percent.
    int cpu = -1;
    int cpuMhz = -1;
    int cpuBaseMhz = -1;
    // Tenths of a degree, as Windows reports it (-1: it doesn't).
    int cpuTemperature = -1;
    int cores = 0;
    int threads = 0;
    int ram = -1;
    ULONGLONG ramUsed = 0;
    ULONGLONG ramTotal = 0;
    ULONGLONG ramCached = 0;
    ULONGLONG ramAvailable = 0;
    ULONGLONG commitUsed = 0;
    ULONGLONG commitLimit = 0;
    std::wstring gpuName;
    int gpu = -1;
    long long vramUsed = -1;
    long long vramTotal = -1;
    long long sharedUsed = -1;
    long long sharedTotal = -1;
    // Tenths of a degree, RPM, tenths of a percent of its power limit.
    int gpuTemperature = -1;
    int gpuFan = -1;
    int gpuPower = -1;
    // The last measures (oldest first), in percent (the temperature in
    // degrees), and when the last one came.
    std::vector<float> history[4];
    double measuredAt = 0;
};
SRWLOCK g_usageLock = SRWLOCK_INIT;
UsageDetails g_usage;
// Measured every second (with the panel open), and the GPU's details too.
std::atomic<bool> g_usageFast{false};
std::atomic<bool> g_usageGpuWanted{false};
// The processor's temperature too (only while its item is on).
std::atomic<bool> g_usageCpuTempWanted{false};

UsageDetails GetUsage() {
    AcquireSRWLockShared(&g_usageLock);
    UsageDetails usage = g_usage;
    ReleaseSRWLockShared(&g_usageLock);
    return usage;
}

struct UsageWatch {
    HWND hwnd;
    HANDLE stop;
    // Set to measure right away (the panel opened).
    HANDLE wake;
};

// The performance counters' functions, looked up once.
struct PdhApi {
    using OpenQuery_t = LONG(WINAPI*)(LPCWSTR, DWORD_PTR, HANDLE*);
    using AddCounter_t = LONG(WINAPI*)(HANDLE, LPCWSTR, DWORD_PTR, HANDLE*);
    using Collect_t = LONG(WINAPI*)(HANDLE);
    using GetValue_t = LONG(WINAPI*)(HANDLE, DWORD, LPDWORD,
                                     PDH_FMT_COUNTERVALUE*);
    using GetArray_t = LONG(WINAPI*)(HANDLE, DWORD, LPDWORD, LPDWORD, void*);
    using CloseQuery_t = LONG(WINAPI*)(HANDLE);
    HMODULE module = nullptr;
    OpenQuery_t openQuery = nullptr;
    AddCounter_t addCounter = nullptr;
    Collect_t collect = nullptr;
    GetValue_t getValue = nullptr;
    GetArray_t getArray = nullptr;
    CloseQuery_t closeQuery = nullptr;
    bool tried = false;

    bool Load() {
        if (tried) {
            return module != nullptr;
        }
        tried = true;
        module = LoadLibraryEx(L"pdh.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!module) {
            return false;
        }
        openQuery = (OpenQuery_t)GetProcAddress(module, "PdhOpenQueryW");
        addCounter =
            (AddCounter_t)GetProcAddress(module, "PdhAddEnglishCounterW");
        collect = (Collect_t)GetProcAddress(module, "PdhCollectQueryData");
        getValue =
            (GetValue_t)GetProcAddress(module, "PdhGetFormattedCounterValue");
        getArray = (GetArray_t)GetProcAddress(module,
                                              "PdhGetFormattedCounterArrayW");
        closeQuery = (CloseQuery_t)GetProcAddress(module, "PdhCloseQuery");
        if (!openQuery || !addCounter || !collect || !getValue || !getArray ||
            !closeQuery) {
            FreeLibrary(module);
            module = nullptr;
        }
        return module != nullptr;
    }
    ~PdhApi() {
        if (module) {
            FreeLibrary(module);
        }
    }
};

// A query of a few counters (wildcards allowed), opened once.
struct PdhQuery {
    PdhApi* api = nullptr;
    HANDLE query = nullptr;
    std::vector<HANDLE> counters;
    bool failed = false;

    bool Open(PdhApi& pdh, std::initializer_list<PCWSTR> paths) {
        if (query || failed) {
            return query != nullptr;
        }
        failed = true;
        if (!pdh.Load() || pdh.openQuery(nullptr, 0, &query) != ERROR_SUCCESS) {
            query = nullptr;
            return false;
        }
        api = &pdh;
        for (PCWSTR path : paths) {
            HANDLE counter = nullptr;
            if (pdh.addCounter(query, path, 0, &counter) != ERROR_SUCCESS) {
                counter = nullptr;
            }
            counters.push_back(counter);
        }
        failed = false;
        return true;
    }
    bool Collect() { return query && api->collect(query) == ERROR_SUCCESS; }
    // PDH_FMT_DOUBLE.
    double Value(size_t index) {
        PDH_FMT_COUNTERVALUE value{};
        if (index >= counters.size() || !counters[index] ||
            api->getValue(counters[index], 0x00000200, nullptr, &value) !=
                ERROR_SUCCESS ||
            value.CStatus != ERROR_SUCCESS) {
            return -1;
        }
        return value.doubleValue;
    }
    // Each instance's value (PDH_FMT_LARGE or PDH_FMT_DOUBLE).
    std::vector<std::pair<std::wstring, double>> Values(size_t index) {
        std::vector<std::pair<std::wstring, double>> values;
        constexpr LONG kMoreData = (LONG)0x800007D2;
        DWORD size = 0;
        DWORD count = 0;
        if (index >= counters.size() || !counters[index] ||
            api->getArray(counters[index], 0x00000200, &size, &count,
                          nullptr) != kMoreData ||
            !size) {
            return values;
        }
        std::vector<BYTE> buffer(size);
        if (api->getArray(counters[index], 0x00000200, &size, &count,
                          buffer.data()) != ERROR_SUCCESS) {
            return values;
        }
        auto* items = (PDH_FMT_COUNTERVALUE_ITEM_W*)buffer.data();
        for (DWORD i = 0; i < count; i++) {
            if (items[i].FmtValue.CStatus == ERROR_SUCCESS && items[i].szName) {
                values.push_back(
                    {items[i].szName, items[i].FmtValue.doubleValue});
            }
        }
        return values;
    }
    ~PdhQuery() {
        if (query) {
            api->closeQuery(query);
        }
    }
};

// The display driver's figures (d3dkmthk.h).
struct KmtOpenAdapterFromLuid {
    LUID luid;
    UINT adapter;
};
struct KmtQueryAdapterInfo {
    UINT adapter;
    UINT type;
    void* data;
    UINT size;
};
struct KmtSegmentSizeInfo {
    ULONGLONG dedicatedVideoMemory;
    ULONGLONG dedicatedSystemMemory;
    ULONGLONG sharedSystemMemory;
};
struct KmtAdapterPerfData {
    UINT physicalAdapterIndex;
    ULONGLONG memoryFrequency;
    ULONGLONG maxMemoryFrequency;
    ULONGLONG maxMemoryFrequencyOC;
    ULONGLONG memoryBandwidth;
    ULONGLONG pcieBandwidth;
    ULONG fanRPM;
    ULONG power;
    ULONG temperature;
    UCHAR powerStateOverride;
};
struct KmtCloseAdapter {
    UINT adapter;
};
// KMTQAITYPE_GETSEGMENTSIZE and KMTQAITYPE_ADAPTERPERFDATA.
constexpr UINT kKmtSegmentSize = 3;
constexpr UINT kKmtAdapterPerfData = 62;

// The GPU's total memories, and its temperature, fan and power, by its LUID
// (as in its counters' names: "luid_0x00000000_0x0000AD41_phys_0").
void ReadGpuDriverFigures(const std::wstring& instance, UsageDetails* usage) {
    unsigned long high = 0, low = 0;
    if (swscanf_s(instance.c_str(), L"luid_0x%lx_0x%lx", &high, &low) != 2) {
        return;
    }
    HMODULE gdi = GetModuleHandle(L"gdi32.dll");
    using Open_t = LONG(WINAPI*)(KmtOpenAdapterFromLuid*);
    using Query_t = LONG(WINAPI*)(KmtQueryAdapterInfo*);
    using Close_t = LONG(WINAPI*)(KmtCloseAdapter*);
    auto open = gdi ? (Open_t)GetProcAddress(gdi, "D3DKMTOpenAdapterFromLuid")
                    : nullptr;
    auto query =
        gdi ? (Query_t)GetProcAddress(gdi, "D3DKMTQueryAdapterInfo") : nullptr;
    auto close =
        gdi ? (Close_t)GetProcAddress(gdi, "D3DKMTCloseAdapter") : nullptr;
    KmtOpenAdapterFromLuid opened{};
    opened.luid.LowPart = low;
    opened.luid.HighPart = (LONG)high;
    if (!open || !query || !close || open(&opened) != 0) {
        return;
    }
    KmtSegmentSizeInfo sizes{};
    KmtQueryAdapterInfo sizeQuery{opened.adapter, kKmtSegmentSize, &sizes,
                                  sizeof(sizes)};
    if (query(&sizeQuery) == 0) {
        usage->vramTotal = (long long)sizes.dedicatedVideoMemory;
        usage->sharedTotal = (long long)sizes.sharedSystemMemory;
    }
    KmtAdapterPerfData perf{};
    KmtQueryAdapterInfo perfQuery{opened.adapter, kKmtAdapterPerfData, &perf,
                                  sizeof(perf)};
    if (query(&perfQuery) == 0) {
        usage->gpuTemperature = perf.temperature ? (int)perf.temperature : -1;
        usage->gpuFan = (int)perf.fanRPM;
        usage->gpuPower = (int)perf.power;
    }
    KmtCloseAdapter closing{opened.adapter};
    close(&closing);
}

// The GPU's name, by its LUID (DXGI, loaded once).
std::wstring GpuName(const std::wstring& instance) {
    unsigned long high = 0, low = 0;
    if (swscanf_s(instance.c_str(), L"luid_0x%lx_0x%lx", &high, &low) != 2) {
        return {};
    }
    HMODULE dxgi =
        LoadLibraryEx(L"dxgi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!dxgi) {
        return {};
    }
    std::wstring name;
    using Create_t = HRESULT(WINAPI*)(REFIID, void**);
    auto create = (Create_t)GetProcAddress(dxgi, "CreateDXGIFactory1");
    winrt::com_ptr<IDXGIFactory1> factory;
    if (create && SUCCEEDED(create(__uuidof(IDXGIFactory1), factory.put_void()))) {
        winrt::com_ptr<IDXGIAdapter1> adapter;
        for (UINT i = 0;
             factory->EnumAdapters1(i, adapter.put()) == S_OK; i++) {
            DXGI_ADAPTER_DESC1 desc{};
            if (SUCCEEDED(adapter->GetDesc1(&desc)) &&
                desc.AdapterLuid.LowPart == low &&
                (unsigned long)desc.AdapterLuid.HighPart == high) {
                name = desc.Description;
            }
            adapter = nullptr;
        }
    }
    factory = nullptr;
    FreeLibrary(dxgi);
    return name;
}

// The cores and threads, once.
void CountCores(UsageDetails* usage) {
    DWORD size = 0;
    GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &size);
    std::vector<BYTE> buffer(size);
    if (size &&
        GetLogicalProcessorInformationEx(
            RelationProcessorCore,
            (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)buffer.data(), &size)) {
        for (DWORD at = 0; at < size;) {
            auto* info =
                (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)(buffer.data() + at);
            usage->cores++;
            at += info->Size;
        }
    }
    usage->threads = (int)GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
}

// The thermal zones seen so far (see CpuTemperatureFrom): each one's first
// figure, the ones whose figure has changed since, and when the first one
// was seen. Many motherboards report a fixed figure in a zone (#7685: 17
// degrees all the time), which never changes: it is never taken for the
// processor's.
struct ThermalZoneWatch {
    struct Zone {
        std::wstring name;
        double first = 0;
        bool moved = false;
    };
    std::vector<Zone> zones;
    double since = 0;

    bool AnyMoved() const {
        for (const Zone& zone : zones) {
            if (zone.moved) {
                return true;
            }
        }
        return false;
    }
};

// With no zone that changes after this long, Windows is taken as not
// reporting the processor's temperature (see UsageThreadProc).
constexpr double kThermalStuckSeconds = 300;
// Ruled out for only fixed figures: looked at again this often, from a fresh
// watch (a real zone in whole degrees can stay flat on an idle PC).
constexpr double kThermalLookAgainSeconds = 600;

// The processor's temperature, in tenths of a degree, from the thermal
// zones Windows reports (their counter gives kelvin): the hottest believable
// one. -1 when there is none or none is believable (under 20 degrees, below
// the room's, or over 120: many PCs report an empty or a fixed figure).
// With `watch`, only zones whose figure has changed since it first saw them
// (at `now`) count.
int CpuTemperatureFrom(
    const std::vector<std::pair<std::wstring, double>>& zones,
    ThermalZoneWatch* watch = nullptr,
    double now = 0) {
    int hottest = -1;
    for (const auto& zone : zones) {
        if (watch) {
            ThermalZoneWatch::Zone* seen = nullptr;
            for (ThermalZoneWatch::Zone& known : watch->zones) {
                if (known.name == zone.first) {
                    seen = &known;
                    break;
                }
            }
            if (!seen) {
                watch->zones.push_back({zone.first, zone.second});
                if (!watch->since) {
                    watch->since = now;
                }
                continue;
            }
            if (std::fabs(seen->first - zone.second) >= 0.05) {
                seen->moved = true;
            }
            if (!seen->moved) {
                continue;
            }
        }
        const int tenths = (int)std::lround((zone.second - 273.15) * 10);
        if (tenths >= 200 && tenths <= 1200) {
            hottest = std::max(hottest, tenths);
        }
    }
    return hottest;
}

// Reads the thermal zones' counter (opened on the first call): the
// processor's temperature in tenths of a degree, or -1. Only what Windows
// itself reports: no driver, no admin.
int ReadCpuTemperature(PdhApi& pdh,
                       PdhQuery& query,
                       ThermalZoneWatch* watch = nullptr) {
    if (!query.Open(pdh, {L"\\Thermal Zone Information(*)\\Temperature"}) ||
        !query.Collect()) {
        return -1;
    }
    return CpuTemperatureFrom(query.Values(0), watch, NowSeconds());
}

// Finds out once whether Windows reports a temperature, for the settings
// (see g_cpuTempFound), before the item was ever on; on a thread of its
// own of the settings (ControlPanel::StartWorker).
DWORD WINAPI CpuTempProbeProc(LPVOID) {
    {
        PdhApi pdh;
        PdhQuery query;
        // (Twice, a moment apart: a counter may need a second reading.)
        ReadCpuTemperature(pdh, query);
        Sleep(200);
        const int tenths = ReadCpuTemperature(pdh, query);
        // (Unless the usage thread has found out meanwhile.)
        int unknown = -1;
        g_cpuTempFound.compare_exchange_strong(unknown,
                                               tenths >= 0 ? 1 : 0);
    }
    g_cpuTempProbing = false;
    return 0;
}

DWORD WINAPI UsageThreadProc(LPVOID parameter) {
    const UsageWatch watch = *(UsageWatch*)parameter;
    delete (UsageWatch*)parameter;
    auto ticks = [](const FILETIME& time) {
        return ((ULONGLONG)time.dwHighDateTime << 32) | time.dwLowDateTime;
    };
    FILETIME idle, kernel, user;
    GetSystemTimes(&idle, &kernel, &user);
    ULONGLONG lastIdle = ticks(idle);
    ULONGLONG lastBusy = ticks(kernel) + ticks(user);
    PdhApi pdh;
    PdhQuery cpuQuery;
    PdhQuery gpuQuery;
    PdhQuery thermalQuery;
    int thermalMisses = 0;
    ThermalZoneWatch thermalWatch;
    // When it was ruled out for only fixed figures (0: it wasn't).
    double thermalStuckAt = 0;
    UsageDetails usage;
    CountCores(&usage);
    std::wstring gpuInstance;
    using GetPerformanceInfo_t = BOOL(WINAPI*)(PPERFORMANCE_INFORMATION, DWORD);
    auto getPerformanceInfo = (GetPerformanceInfo_t)GetProcAddress(
        GetModuleHandle(L"kernel32.dll"), "K32GetPerformanceInfo");
    auto keep = [](std::vector<float>& history, float value) {
        history.push_back(value);
        if (history.size() > kUsageHistory) {
            history.erase(history.begin());
        }
    };
    // The first a moment after starting.
    DWORD wait = 500;
    const HANDLE handles[] = {watch.stop, watch.wake};
    for (;;) {
        const DWORD woke = WaitForMultipleObjects(2, handles, FALSE, wait);
        if (woke != WAIT_TIMEOUT && woke != WAIT_OBJECT_0 + 1) {
            break;
        }
        wait = g_usageFast ? 1000 : 2000;
        // The processor (the kernel's time includes the idle time), and its
        // frequency now: its base one times how hard it runs.
        if (GetSystemTimes(&idle, &kernel, &user)) {
            const ULONGLONG nowIdle = ticks(idle);
            const ULONGLONG nowBusy = ticks(kernel) + ticks(user);
            const ULONGLONG total = nowBusy - lastBusy;
            const ULONGLONG idleTime = nowIdle - lastIdle;
            if (total > 0 && idleTime <= total) {
                usage.cpu =
                    (int)std::lround(100.0 * (total - idleTime) / total);
            }
            lastIdle = nowIdle;
            lastBusy = nowBusy;
        }
        if (cpuQuery.Open(
                pdh, {L"\\Processor Information(_Total)\\Processor Frequency",
                      L"\\Processor Information(_Total)\\% Processor "
                      L"Performance"}) &&
            cpuQuery.Collect()) {
            const double base = cpuQuery.Value(0);
            const double performance = cpuQuery.Value(1);
            usage.cpuBaseMhz = base > 0 ? (int)std::lround(base) : -1;
            usage.cpuMhz = base > 0 && performance > 0
                               ? (int)std::lround(base * performance / 100)
                               : -1;
        }
        // The memory.
        MEMORYSTATUSEX memory{sizeof(memory)};
        if (GlobalMemoryStatusEx(&memory)) {
            usage.ram = (int)memory.dwMemoryLoad;
            usage.ramTotal = memory.ullTotalPhys;
            usage.ramAvailable = memory.ullAvailPhys;
            usage.ramUsed = memory.ullTotalPhys - memory.ullAvailPhys;
        }
        PERFORMANCE_INFORMATION performance{sizeof(performance)};
        if (getPerformanceInfo &&
            getPerformanceInfo(&performance, sizeof(performance))) {
            usage.ramCached =
                (ULONGLONG)performance.SystemCache * performance.PageSize;
            usage.commitUsed =
                (ULONGLONG)performance.CommitTotal * performance.PageSize;
            usage.commitLimit =
                (ULONGLONG)performance.CommitLimit * performance.PageSize;
        }
        // The GPU with the most video memory in use, and how busy its 3D
        // engines are.
        if (g_usageGpuWanted &&
            gpuQuery.Open(pdh, {L"\\GPU Adapter Memory(*)\\Dedicated Usage",
                                L"\\GPU Adapter Memory(*)\\Shared Usage",
                                L"\\GPU Engine(*engtype_3D)\\Utilization "
                                L"Percentage"}) &&
            gpuQuery.Collect()) {
            double most = -1;
            std::wstring instance;
            for (const auto& [name, value] : gpuQuery.Values(0)) {
                if (value > most) {
                    most = value;
                    instance = name;
                }
            }
            usage.vramUsed = most >= 0 ? (long long)most : -1;
            usage.sharedUsed = -1;
            for (const auto& [name, value] : gpuQuery.Values(1)) {
                if (name == instance) {
                    usage.sharedUsed = (long long)value;
                }
            }
            // The engines are named "pid_..._luid_0x..._phys_0_eng_..".
            const size_t luid = instance.find(L"_phys");
            const std::wstring prefix =
                luid == std::wstring::npos ? instance : instance.substr(0, luid);
            double busy = 0;
            bool any = false;
            for (const auto& [name, value] : gpuQuery.Values(2)) {
                if (!prefix.empty() && name.find(prefix) != std::wstring::npos) {
                    busy += value;
                    any = true;
                }
            }
            usage.gpu = any ? (int)std::lround(std::min(busy, 100.0)) : -1;
            if (instance != gpuInstance) {
                gpuInstance = instance;
                usage.gpuName = GpuName(instance);
            }
            ReadGpuDriverFigures(instance, &usage);
        } else if (!g_usageGpuWanted) {
            usage.vramUsed = usage.sharedUsed = -1;
            usage.gpu = -1;
            usage.gpuTemperature = -1;
        }
        // The processor's temperature, only as Windows reports it (a
        // thermal zone's counter; many PCs have none, and then it isn't
        // read again). One empty reading doesn't hide it: two in a row do,
        // until it reads again (one read before, like before a sleep). Only
        // zones that change count: with none after kThermalStuckSeconds
        // (only fixed figures), it isn't reported either, and is looked at
        // again every kThermalLookAgainSeconds.
        if (thermalStuckAt > 0 &&
            NowSeconds() - thermalStuckAt >= kThermalLookAgainSeconds) {
            thermalStuckAt = 0;
            thermalWatch = {};
            int stuck = 0;
            g_cpuTempFound.compare_exchange_strong(stuck, -1);
        }
        if (g_usageCpuTempWanted && g_cpuTempFound != 0) {
            const int tenths =
                ReadCpuTemperature(pdh, thermalQuery, &thermalWatch);
            if (tenths >= 0) {
                usage.cpuTemperature = tenths;
                thermalMisses = 0;
                g_cpuTempFound = 1;
            } else if (!thermalWatch.zones.empty() &&
                       !thermalWatch.AnyMoved()) {
                // (Zones seen, none changed yet: waiting for one to, not a
                // miss; with none after kThermalStuckSeconds, only fixed
                // figures.)
                if (NowSeconds() - thermalWatch.since >= kThermalStuckSeconds) {
                    usage.cpuTemperature = -1;
                    g_cpuTempFound = 0;
                    thermalStuckAt = NowSeconds();
                }
            } else if (++thermalMisses >= 2) {
                usage.cpuTemperature = -1;
                if (g_cpuTempFound != 1) {
                    g_cpuTempFound = 0;
                }
            }
        } else if (!g_usageCpuTempWanted) {
            usage.cpuTemperature = -1;
            thermalMisses = 0;
        }
        keep(usage.history[0], (float)std::max(usage.cpu, 0));
        keep(usage.history[1], (float)std::max(usage.ram, 0));
        if (usage.gpu >= 0) {
            keep(usage.history[2], (float)usage.gpu);
        }
        if (usage.gpuTemperature >= 0) {
            keep(usage.history[3], usage.gpuTemperature / 10.0f);
        }
        usage.measuredAt = NowSeconds();
        AcquireSRWLockExclusive(&g_usageLock);
        g_usage = usage;
        ReleaseSRWLockExclusive(&g_usageLock);
        PostMessage(watch.hwnd, WM_APP_USAGE, 0, 0);
    }
    return 0;
}

// What the processor, the memory or the GPU is doing, out of its item on the
// pill: graphs of the last measures (moving along as new ones come), and the
// figures in tiles.
constexpr float kUsageWidth = 330;
// Bytes a second received and sent, once a second while they're measured (see
// Island::UpdateNetSpeedWatch), the newest last.
std::vector<float> g_netDownHistory;
std::vector<float> g_netUpHistory;
std::wstring FormatRate(double bytes);

class UsagePanel : public Panel {
   public:
    enum class Kind { Cpu, Ram, Gpu, Net };
    void SetKind(Kind kind) {
        m_kind = kind;
        if (IsOpen()) {
            Layout();
            Render();
        }
    }
    Kind GetKind() const { return m_kind; }
    // New measures came.
    void Refresh() {
        if (IsOpen()) {
            m_usage = GetUsage();
            if (m_usage.measuredAt != m_shownAt) {
                m_shownAt = m_usage.measuredAt;
                // (The network's graphs move with their own measure.)
                if (m_kind != Kind::Net) {
                    m_shift = 1;
                }
            }
            Layout();
            StartIslandAnimation();
        }
    }
    // The network measured again (see Island::OnNetSpeedTimer).
    void RefreshNet() {
        if (IsOpen() && m_kind == Kind::Net) {
            m_shift = 1;
            StartIslandAnimation();
        }
    }

   protected:
    void Prepare(float scale) override {
        if (FormatsStale(scale)) {
            m_tileTexts.clear();
            m_titleFormat = MakeFormat(L"Segoe UI Variable Text",
                                       DWRITE_FONT_WEIGHT_SEMI_BOLD, 14 * scale,
                                       DWRITE_TEXT_ALIGNMENT_LEADING);
            m_labelFormat =
                MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                           11 * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
            m_valueFormat = MakeFormat(L"Segoe UI Variable Display",
                                       DWRITE_FONT_WEIGHT_SEMI_BOLD, 17 * scale,
                                       DWRITE_TEXT_ALIGNMENT_LEADING);
            m_tabFormat = MakeFormat(L"Segoe UI Variable Text",
                                     DWRITE_FONT_WEIGHT_SEMI_BOLD, 12 * scale);
            if (!m_tabular &&
                SUCCEEDED(m_dwrite->CreateTypography(m_tabular.put()))) {
                m_tabular->AddFontFeature(
                    {DWRITE_FONT_FEATURE_TAG_TABULAR_FIGURES, 1});
            }
        }
        m_usage = GetUsage();
        Layout();
    }

    void OnOpen() override {
        m_usage = GetUsage();
        m_shownAt = m_usage.measuredAt;
        m_shift = 0;
        m_hover = -1;
        Layout();
    }

    // Measured only while it's open, when it's not on the pill (see
    // Island::UpdateUsageWatch).
    void OnClose() override { TellOwner(); }

    // A tab for each of them, to see another one in the same panel; or the
    // button to Task Manager.
    int HitTest(POINT pt) const {
        if (m_kind == Kind::Net && PointInRect(pt, m_taskManager)) {
            return kTaskManagerHit;
        }
        if (!PointInRect(pt, m_tabsRect)) {
            return -1;
        }
        const float segment = (m_tabsRect.right - m_tabsRect.left) / kTabs;
        return std::clamp((int)((pt.x - m_tabsRect.left) / segment), 0,
                          kTabs - 1);
    }

    bool OnMouseMove(POINT pt) override {
        return SetHover(m_hover, HitTest(pt));
    }

    bool OnMouseLeave() override {
        return SetHover(m_hover, -1);
    }

    bool OnMouseUp(POINT pt) override {
        const int hit = HitTest(pt);
        if (hit == kTaskManagerHit) {
            OpenTaskManager();
        } else if (hit >= 0 && hit != (int)m_kind) {
            SetKind((Kind)hit);
            TellOwner();
        }
        return false;
    }

    bool AnimateContents(double dt) override {
        // The graphs move along by one measure.
        if (m_shift > 0) {
            m_shift = std::max(0.0, m_shift - dt / 0.45);
            return true;
        }
        return false;
    }

    void Draw(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) override;

   private:
    struct Tile {
        PCWSTR label;
        std::wstring value;
    };
    std::vector<Tile> Tiles() const;
    // A tile's label and value laid out (fitted to it), kept while their
    // texts, room and formats stay: the graphs slide at the frame rate.
    struct TileText {
        std::wstring label;
        std::wstring value;
        float room = 0;
        float scale = 0;
        IDWriteTextFormat* labelFormat = nullptr;
        IDWriteTextFormat* valueFormat = nullptr;
        winrt::com_ptr<IDWriteTextLayout> labelLayout;
        winrt::com_ptr<IDWriteTextLayout> valueLayout;
    };
    // Smaller when too long for the tile, never cut.
    winrt::com_ptr<IDWriteTextLayout> FittedText(const std::wstring& text,
                                                 IDWriteTextFormat* format,
                                                 float room,
                                                 float height,
                                                 bool figures) const {
        winrt::com_ptr<IDWriteTextLayout> layout;
        if (FAILED(m_dwrite->CreateTextLayout(
                text.c_str(), (UINT32)text.size(), format, room, height,
                layout.put()))) {
            return layout;
        }
        const DWRITE_TEXT_RANGE all{0, (UINT32)text.size()};
        if (figures && m_tabular) {
            layout->SetTypography(m_tabular.get(), all);
        }
        layout->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        DWRITE_TEXT_METRICS metrics{};
        layout->GetMetrics(&metrics);
        if (metrics.widthIncludingTrailingWhitespace > room) {
            layout->SetFontSize(
                format->GetFontSize() *
                    std::max(0.55f,
                             room / metrics.widthIncludingTrailingWhitespace),
                all);
        }
        return layout;
    }
    // Tile `i`'s texts (kept in m_tileTexts[i]).
    const TileText& TileTextOf(size_t i, const Tile& tile, float room) {
        if (m_tileTexts.size() <= i) {
            m_tileTexts.resize(i + 1);
        }
        TileText& entry = m_tileTexts[i];
        if (entry.labelLayout && entry.valueLayout && entry.room == room &&
            entry.scale == m_scale &&
            entry.labelFormat == m_labelFormat.get() &&
            entry.valueFormat == m_valueFormat.get() &&
            entry.label == tile.label && entry.value == tile.value) {
            return entry;
        }
        const float s = m_scale;
        // Left in the left column, right in the right one.
        const auto alignment = i % 2 ? DWRITE_TEXT_ALIGNMENT_TRAILING
                                     : DWRITE_TEXT_ALIGNMENT_LEADING;
        m_labelFormat->SetTextAlignment(alignment);
        m_valueFormat->SetTextAlignment(alignment);
        entry = {tile.label,
                 tile.value,
                 room,
                 s,
                 m_labelFormat.get(),
                 m_valueFormat.get(),
                 FittedText(tile.label, m_labelFormat.get(), room,
                            std::round(16 * s), false),
                 FittedText(tile.value, m_valueFormat.get(), room,
                            std::round(24 * s), true)};
        m_labelFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        m_valueFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        return entry;
    }
    static constexpr int kTabs = 4;
    static constexpr int kTaskManagerHit = kTabs;

    void TellOwner() {
        if (HWND island = IslandWindow(m_owner)) {
            PostMessage(island, WM_APP_USAGE_PANEL, 0, 0);
        }
    }

    void Layout() {
        const float s = m_scale;
        const float width = std::round(kUsageWidth * s);
        const float padding = std::round(14 * s);
        float y = padding;
        m_tabsRect = {padding, y, width - padding, y + std::round(28 * s)};
        y += std::round(38 * s);
        m_title = {padding, y, width - padding, y + std::round(22 * s)};
        y += std::round(30 * s);
        m_graphs.clear();
        const float graph = std::round(62 * s);
        const int graphs =
            m_kind == Kind::Net ||
                    (m_kind == Kind::Gpu && !m_usage.history[3].empty())
                ? 2
                : 1;
        for (int i = 0; i < graphs; i++) {
            y += std::round(16 * s);
            m_graphs.push_back({padding, y, width - padding, y + graph});
            y += graph + std::round(8 * s);
        }
        const size_t tiles = Tiles().size();
        const float tile = std::round(56 * s);
        const float gap = std::round(8 * s);
        m_tiles.clear();
        const float half = (width - padding * 2 - gap) / 2;
        for (size_t i = 0; i < tiles; i++) {
            const float left = padding + (half + gap) * (i % 2);
            m_tiles.push_back({std::round(left), y, std::round(left + half),
                               y + tile});
            if (i % 2 == 1 || i + 1 == tiles) {
                y += tile + gap;
            }
        }
        if (m_kind == Kind::Net) {
            m_taskManager = {padding, y, width - padding,
                             y + std::round(32 * s)};
            y += std::round(32 * s) + gap;
        }
        y += padding - gap;
        m_size = {(LONG)width, (LONG)std::ceil(y)};
    }

    void DrawTabs(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush);
    void DrawGraph(ID2D1RenderTarget* target,
                   ID2D1SolidColorBrush* brush,
                   const D2D1_RECT_F& rect,
                   const std::vector<float>& values,
                   float top,
                   D2D1_COLOR_F color,
                   PCWSTR label);

    Kind m_kind = Kind::Cpu;
    int m_hover = -1;
    D2D1_RECT_F m_tabsRect{};
    D2D1_RECT_F m_taskManager{};
    winrt::com_ptr<IDWriteTextFormat> m_tabFormat;
    UsageDetails m_usage;
    double m_shownAt = 0;
    // How far the graphs still have to move along (1 to 0).
    double m_shift = 0;
    winrt::com_ptr<IDWriteTextFormat> m_titleFormat;
    winrt::com_ptr<IDWriteTextFormat> m_labelFormat;
    winrt::com_ptr<IDWriteTextFormat> m_valueFormat;
    winrt::com_ptr<IDWriteTypography> m_tabular;
    D2D1_RECT_F m_title{};
    std::vector<D2D1_RECT_F> m_graphs;
    std::vector<D2D1_RECT_F> m_tiles;
    std::vector<TileText> m_tileTexts;
};

// "6.3 GB", "414 MB".
std::wstring BytesText(long long bytes) {
    if (bytes < 0) {
        return L"–";
    }
    WCHAR text[32];
    if (bytes >= 1000LL * 1024 * 1024) {
        swprintf_s(text, L"%.1f GB", bytes / (1024.0 * 1024 * 1024));
    } else {
        swprintf_s(text, L"%lld MB", bytes / (1024 * 1024));
    }
    return text;
}

// "4.5MB/s", or a dash before the first measure.
std::wstring NetRateText(const std::vector<float>& history, bool peak) {
    if (history.empty()) {
        return L"–";
    }
    const float rate = peak ? *std::max_element(history.begin(), history.end())
                            : history.back();
    return FormatRate(rate) + L"B/s";
}

// Defined further down.
bool UsesFahrenheit();
std::wstring Degrees(double celsius);

// A temperature in tenths of a degree Celsius, as the weather shows it:
// "41°C", or in °F.
std::wstring TemperatureText(int tenths) {
    return Degrees(tenths / 10.0) + (UsesFahrenheit() ? L"F" : L"C");
}

