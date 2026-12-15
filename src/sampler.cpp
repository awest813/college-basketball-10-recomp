// ncaabb10 - a small sampling profiler (Windows). With NCAABB10_PROFILE=1, 100 times a second it
// suspends each thread that used CPU since the last tick, reads its instruction pointer, resumes
// it and credits the cycles the thread used to that location. Every 10 seconds it logs the busiest recompiled guest functions overall and for
// the three busiest threads. Addresses in the recompiled code section resolve to sub_XXXXXXXX
// through the generated guest to host function table; others count under their module.
// NCAABB10_PROFILE=callers also walks the stack of samples that land outside the game and the
// SDK (the C runtime, the OS, the GPU driver) and logs which game or SDK function called in.
// A thread found parked in a wait (a blocking system call) used its cycles before it got there,
// so those samples are not credited to the wait: shares are of the samples that found a thread
// running, and each report says how much of the time was sampled waiting instead.

#if defined(_WIN32)

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include <windows.h>
#include <dbghelp.h>
#include <psapi.h>
#include <tlhelp32.h>

#pragma comment(lib, "dbghelp.lib")

#include <rex/logging/log_category.h>
#include <rex/ppc/recompiled_code.h>

namespace {

struct GuestFunction {
  uintptr_t host;
  uint32_t guest;
};

struct ThreadSlot {
  HANDLE handle = nullptr;
  uint64_t last_cycles = 0;
  bool primed = false;  // last_cycles holds a reading: the first one covers the thread's whole life.
  std::string name;
  std::unordered_map<uint64_t, uint64_t> hits;  // key -> CPU cycles; key: guest address or module base | 1
  std::map<std::pair<uint64_t, uint64_t>, uint64_t> via;  // (outside key, caller key) -> CPU cycles
  uint64_t samples = 0;                          // CPU cycles sampled
  uint64_t waited = 0;  // CPU cycles of ticks that found the thread parked in a wait
};

// About 0.1 ms of a 3-4 GHz core: below this a thread mostly waited during the 10 ms tick.
constexpr uint64_t kMinCycles = 400000;

class Sampler {
 public:
  explicit Sampler(bool callers) : callers_(callers) {}

  void Run() {
    BuildFunctionTable();
    FindWaitStubs();
    SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);
    symbols_ = SymInitialize(GetCurrentProcess(), nullptr, TRUE) != FALSE;
    REXLOG_INFO("ncaabb10: sampler on, {} guest functions, code {:#x}-{:#x}", functions_.size(),
                code_begin_, code_end_);
    const DWORD self = GetCurrentThreadId();
    auto window_start = std::chrono::steady_clock::now();
    auto last_refresh = window_start - std::chrono::seconds(10);
    CONTEXT context{};
    context.ContextFlags = callers_ ? CONTEXT_FULL : CONTEXT_CONTROL;
    while (true) {
      const auto now = std::chrono::steady_clock::now();
      if (now - last_refresh > std::chrono::seconds(1)) {
        RefreshThreads(self);
        if (callers_) {
          RefreshModules();
        }
        last_refresh = now;
      }
      for (auto& [tid, slot] : threads_) {
        ULONG64 cycles = 0;
        if (!QueryThreadCycleTime(slot.handle, &cycles)) {
          continue;
        }
        const uint64_t used = cycles - slot.last_cycles;
        slot.last_cycles = cycles;
        if (!slot.primed) {
          slot.primed = true;
          continue;
        }
        if (used < kMinCycles) {
          continue;  // Waiting or nearly idle since the last tick: not worth suspending.
        }
        if (SuspendThread(slot.handle) == static_cast<DWORD>(-1)) {
          continue;
        }
        const BOOL got = GetThreadContext(slot.handle, &context);
        uintptr_t caller_rip = 0;
        if (got && callers_ && !IsOurs(context.Rip)) {
          // While suspended, as the walk reads the thread's stack; it takes no lock and allocates
          // nothing, since the suspended thread may hold the loader or heap lock.
          caller_rip = CallerRip(context);
        }
        ResumeThread(slot.handle);
        if (got && InWait(context.Rip)) {
          // It ran since the last tick and is now blocked: where it ran is unknown.
          slot.waited += used;
        } else if (got) {
          // Weight by the cycles used since the last tick, so shares are shares of CPU time.
          const uint64_t key = Key(context.Rip);
          slot.hits[key] += used;
          slot.samples += used;
          if (caller_rip) {
            slot.via[{key, Key(caller_rip)}] += used;
          }
        }
      }
      if (now - window_start > std::chrono::seconds(10)) {
        Report();
        window_start = now;
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
  }

 private:
  // The system call stubs a thread blocks in. Each is a few instructions; a suspended thread
  // that waits there reports an instruction pointer just past its syscall.
  void FindWaitStubs() {
    static constexpr std::pair<const wchar_t*, const char*> kStubs[] = {
        {L"ntdll.dll", "NtWaitForSingleObject"},
        {L"ntdll.dll", "NtWaitForMultipleObjects"},
        {L"ntdll.dll", "NtWaitForAlertByThreadId"},
        {L"ntdll.dll", "NtDelayExecution"},
        {L"ntdll.dll", "NtRemoveIoCompletion"},
        {L"ntdll.dll", "NtRemoveIoCompletionEx"},
        {L"ntdll.dll", "NtSignalAndWaitForSingleObject"},
        {L"ntdll.dll", "NtWaitForKeyedEvent"},
        {L"ntdll.dll", "NtWaitForWorkViaWorkerFactory"},
        {L"win32u.dll", "NtUserMsgWaitForMultipleObjectsEx"},
        {L"win32u.dll", "NtUserGetMessage"},
    };
    for (const auto& [module_name, name] : kStubs) {
      if (HMODULE module = GetModuleHandleW(module_name)) {
        if (FARPROC stub = GetProcAddress(module, name)) {
          wait_stubs_.push_back(reinterpret_cast<uintptr_t>(stub));
        }
      }
    }
  }

  bool InWait(uintptr_t rip) const {
    for (uintptr_t stub : wait_stubs_) {
      if (rip >= stub && rip < stub + 32) {
        return true;
      }
    }
    return false;
  }

  void BuildFunctionTable() {
    for (const PPCFuncMapping* m = kPPCFuncMappings; m->address; ++m) {
      functions_.push_back({reinterpret_cast<uintptr_t>(m->host), static_cast<uint32_t>(m->address)});
    }
    std::sort(functions_.begin(), functions_.end(),
              [](const GuestFunction& a, const GuestFunction& b) { return a.host < b.host; });
    // The recompiled code section of the executable.
    auto* base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    auto* section = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section) {
      if (std::strncmp(reinterpret_cast<const char*>(section->Name), "rexguest", 8) == 0) {
        code_begin_ = reinterpret_cast<uintptr_t>(base) + section->VirtualAddress;
        code_end_ = code_begin_ + section->Misc.VirtualSize;
      }
    }
  }

  // The address ranges of the executable and the SDK modules, sorted, rebuilt with the thread list
  // while no thread is suspended.
  void RefreshModules() {
    HMODULE modules[1024];
    DWORD bytes = 0;
    if (!EnumProcessModules(GetCurrentProcess(), modules, sizeof(modules), &bytes)) {
      return;
    }
    ours_.clear();
    const HMODULE exe = GetModuleHandleW(nullptr);
    for (DWORD i = 0; i < bytes / sizeof(HMODULE) && i < 1024; ++i) {
      wchar_t path[MAX_PATH] = {};
      GetModuleFileNameW(modules[i], path, MAX_PATH);
      const wchar_t* file = wcsrchr(path, L'\\');
      file = file ? file + 1 : path;
      MODULEINFO info{};
      if ((modules[i] == exe || _wcsnicmp(file, L"rex", 3) == 0) &&
          GetModuleInformation(GetCurrentProcess(), modules[i], &info, sizeof(info))) {
        const auto begin = reinterpret_cast<uintptr_t>(info.lpBaseOfDll);
        ours_.push_back({begin, begin + info.SizeOfImage});
      }
    }
    std::sort(ours_.begin(), ours_.end());
  }

  // Whether the address is in the executable (recompiled or host code) or an SDK module. Lock free.
  bool IsOurs(uintptr_t rip) const {
    auto it = std::upper_bound(ours_.begin(), ours_.end(), std::pair{rip, UINTPTR_MAX});
    return it != ours_.begin() && rip < std::prev(it)->second;
  }

  // The address of the nearest frame up the stack that is game or SDK code, or 0.
  uintptr_t CallerRip(CONTEXT context) const {
    for (int depth = 0; depth < 32; ++depth) {
      DWORD64 image_base = 0;
      PRUNTIME_FUNCTION function = RtlLookupFunctionEntry(context.Rip, &image_base, nullptr);
      if (function) {
        void* handler_data = nullptr;
        DWORD64 establisher_frame = 0;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER, image_base, context.Rip, function, &context,
                         &handler_data, &establisher_frame, nullptr);
      } else {
        // A leaf function: the return address is on top of the stack.
        context.Rip = *reinterpret_cast<const DWORD64*>(context.Rsp);
        context.Rsp += 8;
      }
      if (!context.Rip) {
        return 0;
      }
      if (IsOurs(context.Rip)) {
        return context.Rip;
      }
    }
    return 0;
  }

  // A guest address for recompiled code, otherwise the module base with the low bit set.
  static constexpr uint64_t kSymbolFlag = uint64_t(1) << 63;

  uint64_t Key(uintptr_t rip) {
    if (rip >= code_begin_ && rip < code_end_) {
      auto it = std::upper_bound(functions_.begin(), functions_.end(), rip,
                                 [](uintptr_t value, const GuestFunction& f) { return value < f.host; });
      if (it != functions_.begin()) {
        return std::prev(it)->guest;
      }
    }
    // A host function by its symbol (PDB or export), flagged with the top bit.
    if (symbols_) {
      alignas(SYMBOL_INFO) char buffer[sizeof(SYMBOL_INFO) + 256];
      auto* symbol = reinterpret_cast<SYMBOL_INFO*>(buffer);
      symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
      symbol->MaxNameLen = 255;
      DWORD64 displacement = 0;
      if (SymFromAddr(GetCurrentProcess(), rip, &displacement, symbol)) {
        const uint64_t key = symbol->Address | kSymbolFlag;
        if (!symbol_names_.contains(key)) {
          HMODULE module = nullptr;
          GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                 GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                             reinterpret_cast<LPCWSTR>(rip), &module);
          symbol_names_[key] = Name(reinterpret_cast<uint64_t>(module) | 1) + "!" +
                               std::string(symbol->Name, symbol->NameLen);
        }
        return key;
      }
    }
    HMODULE module = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(rip), &module);
    return reinterpret_cast<uint64_t>(module) | 1;
  }

  std::string Name(uint64_t key) {
    if (key & kSymbolFlag) {
      auto it = symbol_names_.find(key);
      return it != symbol_names_.end() ? it->second : "<symbol>";
    }
    if (!(key & 1)) {
      return std::format("sub_{:08X}", key);
    }
    wchar_t path[MAX_PATH] = {};
    HMODULE module = reinterpret_cast<HMODULE>(key & ~uint64_t(1));
    if (!module || !GetModuleFileNameW(module, path, MAX_PATH)) {
      return "<unknown>";
    }
    std::string out;
    const wchar_t* file = wcsrchr(path, L'\\');
    for (const wchar_t* c = file ? file + 1 : path; *c; ++c) {
      out.push_back(*c < 128 ? static_cast<char>(*c) : '?');
    }
    return module == GetModuleHandleW(nullptr) ? out + "(host)" : out;
  }

  void RefreshThreads(DWORD self) {
    // Drop threads that have exited (their ids can be reused), after reporting what they used.
    for (auto it = threads_.begin(); it != threads_.end();) {
      DWORD code = 0;
      if (GetExitCodeThread(it->second.handle, &code) && code != STILL_ACTIVE &&
          it->second.samples == 0) {
        CloseHandle(it->second.handle);
        it = threads_.erase(it);
      } else {
        ++it;
      }
    }
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
      return;
    }
    THREADENTRY32 entry{};
    entry.dwSize = sizeof(entry);
    const DWORD pid = GetCurrentProcessId();
    for (BOOL ok = Thread32First(snapshot, &entry); ok; ok = Thread32Next(snapshot, &entry)) {
      if (entry.th32OwnerProcessID != pid || entry.th32ThreadID == self ||
          threads_.contains(entry.th32ThreadID)) {
        continue;
      }
      HANDLE handle = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION,
                                 FALSE, entry.th32ThreadID);
      if (!handle) {
        continue;
      }
      ThreadSlot slot;
      slot.handle = handle;
      slot.name = std::to_string(entry.th32ThreadID);
      PWSTR description = nullptr;
      if (SUCCEEDED(GetThreadDescription(handle, &description)) && description && *description) {
        slot.name.clear();
        for (const wchar_t* c = description; *c && slot.name.size() < 28; ++c) {
          slot.name.push_back(*c < 128 ? static_cast<char>(*c) : '?');
        }
      }
      if (description) {
        LocalFree(description);
      }
      threads_.emplace(entry.th32ThreadID, std::move(slot));
    }
    CloseHandle(snapshot);
  }

  std::string Top(const std::unordered_map<uint64_t, uint64_t>& hits, uint64_t total, size_t count) {
    std::vector<std::pair<uint64_t, uint64_t>> sorted;
    for (const auto& [key, n] : hits) {
      sorted.emplace_back(n, key);
    }
    std::sort(sorted.rbegin(), sorted.rend());
    std::string out;
    for (size_t i = 0; i < sorted.size() && i < count; ++i) {
      out += std::format("{}{} {:.1f}%", i ? ", " : "", Name(sorted[i].second),
                         100.0 * sorted[i].first / total);
    }
    return out;
  }

  void Report() {
    std::unordered_map<uint64_t, uint64_t> all;
    uint64_t total = 0, waited = 0;
    std::vector<ThreadSlot*> busy;
    for (auto& [tid, slot] : threads_) {
      for (const auto& [key, n] : slot.hits) {
        all[key] += n;
      }
      total += slot.samples;
      waited += slot.waited;
      if (slot.samples) {
        busy.push_back(&slot);
      }
    }
    if (total) {
      REXLOG_INFO("ncaabb10: profile all ({:.2f} Gcycles running, {:.0f}% more sampled waiting): {}",
                  total * 1e-9, 100.0 * waited / total, Top(all, total, 15));
      std::sort(busy.begin(), busy.end(), [](auto* a, auto* b) { return a->samples > b->samples; });
      for (size_t i = 0; i < busy.size() && i < 3; ++i) {
        REXLOG_INFO("ncaabb10: profile thread {} ({:.0f}% of total): {}", busy[i]->name,
                    100.0 * busy[i]->samples / total, Top(busy[i]->hits, busy[i]->samples, 20));
        if (!busy[i]->via.empty()) {
          std::vector<std::pair<uint64_t, std::pair<uint64_t, uint64_t>>> sorted;
          for (const auto& [keys, n] : busy[i]->via) {
            sorted.emplace_back(n, keys);
          }
          std::sort(sorted.rbegin(), sorted.rend());
          std::string out;
          for (size_t j = 0; j < sorted.size() && j < 15; ++j) {
            out += std::format("{}{} <- {} {:.1f}%", j ? ", " : "", Name(sorted[j].second.first),
                               Name(sorted[j].second.second),
                               100.0 * sorted[j].first / busy[i]->samples);
          }
          REXLOG_INFO("ncaabb10: profile thread {} callers: {}", busy[i]->name, out);
        }
      }
    }
    for (auto& [tid, slot] : threads_) {
      slot.hits.clear();
      slot.via.clear();
      slot.samples = 0;
      slot.waited = 0;
    }
  }

  std::vector<GuestFunction> functions_;
  bool callers_ = false;
  std::vector<std::pair<uintptr_t, uintptr_t>> ours_;  // [begin, end) of our modules, sorted.
  bool symbols_ = false;
  std::unordered_map<uint64_t, std::string> symbol_names_;
  std::vector<uintptr_t> wait_stubs_;
  uintptr_t code_begin_ = 0, code_end_ = 0;
  std::map<DWORD, ThreadSlot> threads_;
};

// Starts the sampler at static initialization when NCAABB10_PROFILE is set.
const bool g_sampler_started = [] {
  const char* value = std::getenv("NCAABB10_PROFILE");
  if (value && *value && *value != '0') {
    const bool callers = std::strcmp(value, "callers") == 0;
    std::thread([callers] {
      std::this_thread::sleep_for(std::chrono::seconds(3));  // Let the app set up logging.
      // Never destroyed: Run never returns, and the exit's static destructors would free the
      // sampler's tables under it.
      (new Sampler(callers))->Run();
    }).detach();
  }
  return true;
}();

}  // namespace

#endif  // _WIN32

