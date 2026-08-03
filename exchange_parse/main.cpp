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
  if (GetConsoleWindow() == nullptr) {
    AllocConsole();
  }
  FILE* fp = nullptr;
  freopen_s(&fp, "CONOUT$", "w", stdout);
  freopen_s(&fp, "CONOUT$", "w", stderr);
  freopen_s(&fp, "CONIN$", "r", stdin);
  SetConsoleTitleW(L"exchange_parse - Databento live");
#endif
  std::ios::sync_with_stdio(true);
  std::cout.setf(std::ios::unitbuf);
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
  // Single stream only — writing cout+cerr doubled every line in the console.
  std::cout << msg << std::endl;
  if (g_log) {
    g_log << msg << std::endl;
  }
#ifdef _WIN32
  OutputDebugStringA((msg + "\n").c_str());
#endif
}

std::string Trim(std::string s) {
  while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' ' ||
                        s.back() == '\t')) {
    s.pop_back();
  }
  size_t i = 0;
  while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) {
    ++i;
  }
  return s.substr(i);
}

// Strip optional surrounding single/double quotes.
std::string Unquote(std::string s) {
  if (s.size() >= 2) {
    const char a = s.front();
    const char b = s.back();
    if ((a == '"' && b == '"') || (a == '\'' && b == '\'')) {
      return s.substr(1, s.size() - 2);
    }
  }
  return s;
}

bool SetProcessEnv(const std::string& key, const std::string& value) {
#ifdef _WIN32
  return _putenv_s(key.c_str(), value.c_str()) == 0;
#else
  return setenv(key.c_str(), value.c_str(), 1) == 0;
#endif
}

// Minimal dotenv: KEY=VALUE lines, # comments, blank lines ignored.
// Returns number of vars applied.
int LoadDotEnvFile(const std::string& path) {
  std::ifstream in(path);
  if (!in) {
    return -1;  // missing
  }
  int applied = 0;
  std::string line;
  while (std::getline(in, line)) {
    line = Trim(line);
    if (line.empty() || line[0] == '#') {
      continue;
    }
    if (line.rfind("export ", 0) == 0) {
      line = Trim(line.substr(7));
    }
    const auto eq = line.find('=');
    if (eq == std::string::npos) {
      continue;
    }
    const std::string key = Trim(line.substr(0, eq));
    std::string val = Unquote(Trim(line.substr(eq + 1)));
    if (key.empty()) {
      continue;
    }
    // Do not override a var already set in the real process environment.
    if (const char* existing = std::getenv(key.c_str());
        existing != nullptr && existing[0] != '\0') {
      continue;
    }
    if (SetProcessEnv(key, val)) {
      ++applied;
    }
  }
  return applied;
}

std::string ExeDir() {
#ifdef _WIN32
  char buf[MAX_PATH]{};
  const DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
  if (n == 0 || n >= MAX_PATH) {
    return {};
  }
  std::string path(buf, n);
  const auto slash = path.find_last_of("\\/");
  if (slash == std::string::npos) {
    return {};
  }
  return path.substr(0, slash + 1);
#else
  return {};
#endif
}

// Search order: cwd, repo-ish parents, next to the .exe
void LoadDotEnv() {
  const char* candidates[] = {
      ".env",
      "..\\.env",
      "..\\..\\.env",
      "exchange_parse\\.env",
  };
  for (const char* rel : candidates) {
    const int n = LoadDotEnvFile(rel);
    if (n >= 0) {
      Say(std::string("loaded .env from \"") + rel + "\" (" + std::to_string(n) +
          " new vars)");
      return;
    }
  }
  const std::string beside = ExeDir() + ".env";
  if (!beside.empty()) {
    const int n = LoadDotEnvFile(beside);
    if (n >= 0) {
      Say(std::string("loaded .env from \"") + beside + "\" (" + std::to_string(n) +
          " new vars)");
      return;
    }
  }
  Say("no .env file found (checked cwd / parents / next to exe)");
}

void PauseExit(int code) {
  Say(std::string("exit code ") + std::to_string(code));
  const char* headless = std::getenv("EXCHANGE_PARSE_HEADLESS");
  if (headless != nullptr && headless[0] != '\0') {
    return;
  }
  Say("press Enter to close...");
  std::cin.get();
}

}  // namespace

int main() {
  AttachConsoleIo();
  OpenLogFile();
  Say("=== exchange_parse boot ===");
  LoadDotEnv();

  int code = 0;
  try {
    const char* key_env = std::getenv("DATABENTO_API_KEY");
    if (key_env == nullptr || key_env[0] == '\0') {
      Say("FATAL: DATABENTO_API_KEY is not set.");
      Say("Create a file at the repo root:");
      Say("  C:\\Users\\leoga\\source\\repos\\exchange_parse\\.env");
      Say("containing one line:");
      Say("  DATABENTO_API_KEY=db-your-key-here");
      Say("Or in PowerShell BEFORE the exe (order matters):");
      Say("  $env:DATABENTO_API_KEY = \"db-...\"");
      Say("  .\\build\\Release\\exchange_parse.exe");
      code = 1;
      PauseExit(code);
      return code;
    }
    Say(std::string("API key present (len=") +
        std::to_string(std::string(key_env).size()) + ", prefix=" +
        std::string(key_env).substr(0, 3) + "...)");

    PitSymbolMap symbol_mappings;
    std::atomic<std::uint64_t> trade_count{0};
    std::atomic<std::uint64_t> record_count{0};

    Say("Connecting to GLBX.MDP3 live gateway...");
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
            symbol_mappings[trade->hd.instrument_id]);
        std::cout << *trade << std::endl;
      } else if (const auto* map = rec.GetIf<SymbolMappingMsg>()) {
        std::cout << "symbol map: " << *map << std::endl;
      } else if (const auto* sys = rec.GetIf<SystemMsg>()) {
        std::cout << "system: " << *sys << std::endl;
      } else if (const auto* err = rec.GetIf<ErrorMsg>()) {
        Say("error msg from gateway");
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
