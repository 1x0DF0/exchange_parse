// Default path: Historical API (uses free $125 data credits).
// Live GLBX.MDP3 needs a paid exchange live license — credits alone are not enough.

#include <cstdint>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <iostream>
#include <string>

#include <databento/dbn.hpp>
#include <databento/historical.hpp>
#include <databento/record.hpp>
#include <databento/symbol_map.hpp>

#include "load_env.hpp"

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
  if (GetConsoleWindow() == nullptr) {
    AllocConsole();
  }
  FILE* fp = nullptr;
  freopen_s(&fp, "CONOUT$", "w", stdout);
  freopen_s(&fp, "CONOUT$", "w", stderr);
  freopen_s(&fp, "CONIN$", "r", stdin);
  SetConsoleTitleW(L"exchange_parse - Databento historical");
#endif
  std::ios::sync_with_stdio(true);
  std::cout.setf(std::ios::unitbuf);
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
  if (g_log) {
    g_log << msg << std::endl;
  }
#ifdef _WIN32
  OutputDebugStringA((msg + "\n").c_str());
#endif
}

void PauseExit(int code) {
  Say(std::string("exit code ") + std::to_string(code));
  if (const char* headless = std::getenv("EXCHANGE_PARSE_HEADLESS");
      headless != nullptr && headless[0] != '\0') {
    return;
  }
  Say("press Enter to close...");
  std::cin.get();
}

}  // namespace

int main() {
  AttachConsoleIo();
  OpenLogFile();
  Say("=== exchange_parse boot (HISTORICAL) ===");
  Say("Free credits cover historical usage. Live CME needs a paid live license.");
  LoadDotEnv();

  int code = 0;
  try {
    const char* key_env = std::getenv("DATABENTO_API_KEY");
    if (key_env == nullptr || key_env[0] == '\0') {
      Say("FATAL: DATABENTO_API_KEY not set. Put it in repo-root .env");
      code = 1;
      PauseExit(code);
      return code;
    }
    Say(std::string("API key present (len=") +
        std::to_string(std::string(key_env).size()) + ", prefix=" +
        std::string(key_env).substr(0, 3) + "...)");

    // Small window of ES + NQ trades — burns a little of free historical credit.
    // Dates are liquid session samples from Databento's own quickstart.
    const std::string dataset = "GLBX.MDP3";
    const std::string start = "2022-06-10T14:30";
    const std::string end = "2022-06-10T14:40";

    Say("Building Historical client...");
    auto client = Historical::Builder().SetKeyFromEnv().Build();

    Say(std::string("TimeseriesGetRange ") + dataset + " " + start + " .. " + end +
        " symbols=ESM2,NQZ2 schema=Trades");
    auto store = client.TimeseriesGetRange(dataset, {start, end}, {"ESM2", "NQZ2"},
                                           Schema::Trades);

    auto symbol_map = store.GetMetadata().CreateSymbolMap();
    std::uint64_t n = 0;
    constexpr std::uint64_t kPrintLimit = 20;

    while (const Record* record = store.NextRecord()) {
      const auto& trade = record->Get<TradeMsg>();
      ++n;
      if (n <= kPrintLimit) {
        std::cout << "[" << n << "] " << symbol_map.At(trade) << " : " << trade
                  << std::endl;
      }
    }

    Say(std::string("Done. trades_read=") + std::to_string(n) +
        (n > kPrintLimit ? " (printed first " + std::to_string(kPrintLimit) + " only)"
                         : ""));
    if (n == 0) {
      Say("No trades in range — check key, credits, or symbol/date.");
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
