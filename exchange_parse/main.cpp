#include <atomic>
#include <chrono>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>

#include <databento/live.hpp>
#include <databento/symbol_map.hpp>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace databento;

namespace {

std::ofstream g_log;

void AttachConsoleIo() {
#ifdef _WIN32
  // If started with no console, create one (common when launched oddly from VS).
  if (GetConsoleWindow() == nullptr) {
    AllocConsole();
  }
  FILE* fp = nullptr;
  freopen_s(&fp, "CONOUT$", "w", stdout);
  freopen_s(&fp, "CONOUT$", "w", stderr);
  freopen_s(&fp, "CONIN$", "r", stdin);
  SetConsoleTitleW(L"exchange_parse — Databento live");
#endif
  std::ios::sync_with_stdio(true);
  std::cout.setf(std::ios::unitbuf);  // auto-flush
  std::cerr.setf(std::ios::unitbuf);
}

void OpenLogFile() {
#ifdef _WIN32
  char temp[MAX_PATH]{};
  const DWORD n = GetTempPathA(MAX_PATH, temp);
  const std::string path =
      (n > 0 && n < MAX_PATH) ? (std::string(temp) + "exchange_parse.log")
                              : std::string("exchange_parse.log");
#else
  const std::string path = "exchange_parse.log";
#endif
  g_log.open(path, std::ios::out | std::ios::trunc);
  if (g_log) {
    g_log.setf(std::ios::unitbuf);
    g_log << "log path: " << path << "\n";
  }
}

void Say(const std::string& msg) {
  std::cout << msg << std::endl;
  std::cerr << msg << std::endl;
  if (g_log) {
    g_log << msg << std::endl;
  }
#ifdef _WIN32
  OutputDebugStringA((msg + "\n").c_str());  // VS Output window (Debug)
#endif
}

void PauseExit(int code) {
  Say(std::string("exit code ") + std::to_string(code));
  const char* headless = std::getenv("EXCHANGE_PARSE_HEADLESS");
  if (headless != nullptr && headless[0] != '\0') {
    return;
  }
  Say("press Enter to close...");
#ifdef _WIN32
  // Hard to miss even if stdout is dead (skipped in headless/CI).
  MessageBoxA(nullptr,
              (std::string("exchange_parse finished.\nexit=") + std::to_string(code) +
               "\n\nAlso wrote: %TEMP%\\exchange_parse.log")
                  .c_str(),
              "exchange_parse", MB_OK | MB_ICONINFORMATION);
#endif
  std::cin.get();
}

}  // namespace

int main() {
  AttachConsoleIo();
  OpenLogFile();
  Say("=== exchange_parse boot ===");

  int code = 0;
  try {
    const char* key_env = std::getenv("DATABENTO_API_KEY");
    if (key_env == nullptr || key_env[0] == '\0') {
      Say("FATAL: DATABENTO_API_KEY is not set in this process.");
      Say("PowerShell:  $env:DATABENTO_API_KEY = \"db-...\"");
      Say("VS: right-click exchange_parse project → Properties → Debugging → Environment");
      Say("    DATABENTO_API_KEY=db-...   (check \"Merge Environment\")");
      Say("Note: env vars set in a random terminal do NOT apply to VS F5.");
      code = 1;
      PauseExit(code);
      return code;
    }
    Say(std::string("API key present (len=") +
        std::to_string(std::string(key_env).size()) + ")");

    PitSymbolMap symbol_mappings;
    std::atomic<std::uint64_t> trade_count{0};
    std::atomic<std::uint64_t> record_count{0};

    Say("Connecting to GLBX.MDP3 live gateway (can take a few seconds)...");
    auto client = LiveBuilder{}
                      .SetKeyFromEnv()
                      .SetDataset("GLBX.MDP3")
                      .BuildThreaded();
    Say(std::string("Connected. gateway=") + client.Gateway() +
        " port=" + std::to_string(client.Port()) +
        " session_id=" + std::to_string(client.SessionId()));

    auto on_record = [&](const Record& rec) {
      record_count.fetch_add(1, std::memory_order_relaxed);
      symbol_mappings.OnRecord(rec);

      if (const auto* trade = rec.GetIf<TradeMsg>()) {
        const auto n = trade_count.fetch_add(1, std::memory_order_relaxed) + 1;
        Say(std::string("[") + std::to_string(n) + "] trade " +
            symbol_mappings[trade->hd.instrument_id] + " : (TradeMsg)");
        std::cout << *trade << std::endl;
      } else if (const auto* map = rec.GetIf<SymbolMappingMsg>()) {
        std::cout << "symbol map: " << *map << std::endl;
      } else if (const auto* sys = rec.GetIf<SystemMsg>()) {
        std::cout << "system: " << *sys << std::endl;
      } else if (const auto* err = rec.GetIf<ErrorMsg>()) {
        Say(std::string("error msg from gateway"));
        std::cerr << *err << std::endl;
      }
      return KeepGoing::Continue;
    };

    auto on_exception = [](const std::exception& ex) {
      Say(std::string("live exception: ") + ex.what());
      return LiveThreaded::ExceptionAction::Stop;
    };

    Say("Subscribe ES.FUT parent trades...");
    client.Subscribe({"ES.FUT"}, Schema::Trades, SType::Parent);
    client.Start(/*metadata*/ nullptr, on_record, on_exception);

    constexpr int kSeconds = 15;
    Say(std::string("Streaming for ") + std::to_string(kSeconds) + "s...");
    std::this_thread::sleep_for(std::chrono::seconds{kSeconds});

    Say(std::string("Done. records=") + std::to_string(record_count.load()) +
        " trades=" + std::to_string(trade_count.load()));
    if (record_count.load() == 0) {
      Say("No records. Check live license for GLBX.MDP3, market hours, key perms.");
      code = 2;
    }
  } catch (const std::exception& ex) {
    Say(std::string("fatal exception: ") + ex.what());
    code = 1;
  } catch (...) {
    Say("fatal: unknown exception");
    code = 1;
  }

  PauseExit(code);
  return code;
}
