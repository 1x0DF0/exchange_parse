#include <atomic>
#include <chrono>
#include <cstdlib>
#include <databento/live.hpp>
#include <databento/symbol_map.hpp>
#include <exception>
#include <iostream>
#include <string>
#include <thread>

using namespace databento;

namespace {
// Flush every line so VS "Start Without Debugging" shows output immediately.
void Log(const std::string& msg) {
  std::cout << msg << std::endl;
}
}  // namespace

int main() {
  try {
    const char* key_env = std::getenv("DATABENTO_API_KEY");
    if (key_env == nullptr || key_env[0] == '\0') {
      std::cerr
          << "DATABENTO_API_KEY is not set.\n"
          << "  PowerShell:  $env:DATABENTO_API_KEY = \"db-...\"\n"
          << "  Or VS: Project Properties → Debugging → Environment\n"
          << "         DATABENTO_API_KEY=db-...\n";
      return 1;
    }
    Log(std::string("API key present (len=") + std::to_string(std::string(key_env).size()) +
        ")");

    PitSymbolMap symbol_mappings;
    std::atomic<std::uint64_t> trade_count{0};
    std::atomic<std::uint64_t> record_count{0};

    Log("Connecting to GLBX.MDP3 live gateway...");
    auto client = LiveBuilder{}
                      .SetKeyFromEnv()
                      .SetDataset("GLBX.MDP3")
                      .BuildThreaded();
    Log(std::string("Connected. gateway=") + client.Gateway() +
        " port=" + std::to_string(client.Port()) +
        " session_id=" + std::to_string(client.SessionId()));

    auto on_record = [&](const Record& rec) {
      record_count.fetch_add(1, std::memory_order_relaxed);
      symbol_mappings.OnRecord(rec);

      if (const auto* trade = rec.GetIf<TradeMsg>()) {
        const auto n = trade_count.fetch_add(1, std::memory_order_relaxed) + 1;
        std::cout << "[" << n << "] trade "
                  << symbol_mappings[trade->hd.instrument_id] << " : " << *trade
                  << std::endl;
      } else if (const auto* map = rec.GetIf<SymbolMappingMsg>()) {
        std::cout << "symbol map: " << *map << std::endl;
      } else if (const auto* sys = rec.GetIf<SystemMsg>()) {
        std::cout << "system: " << *sys << std::endl;
      } else if (const auto* err = rec.GetIf<ErrorMsg>()) {
        std::cerr << "error msg: " << *err << std::endl;
      }
      return KeepGoing::Continue;
    };

    auto on_exception = [](const std::exception& ex) {
      std::cerr << "live exception: " << ex.what() << std::endl;
      return LiveThreaded::ExceptionAction::Stop;
    };

    Log("Subscribe ES.FUT parent trades...");
    client.Subscribe({"ES.FUT"}, Schema::Trades, SType::Parent);
    client.Start(/*metadata*/ nullptr, on_record, on_exception);

    constexpr int kSeconds = 15;
    Log(std::string("Streaming for ") + std::to_string(kSeconds) + "s...");
    std::this_thread::sleep_for(std::chrono::seconds{kSeconds});

    Log(std::string("Done. records=") + std::to_string(record_count.load()) +
        " trades=" + std::to_string(trade_count.load()));
    if (record_count.load() == 0) {
      std::cerr
          << "No records received. Check: live license for GLBX.MDP3, market hours, "
             "API key permissions.\n";
      return 2;
    }
    return 0;
  } catch (const std::exception& ex) {
    std::cerr << "fatal: " << ex.what() << std::endl;
    return 1;
  }
}
