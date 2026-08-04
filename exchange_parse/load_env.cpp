#include "load_env.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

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

}  // namespace

int LoadDotEnvFile(const std::string& path) {
  std::ifstream in(path);
  if (!in) {
    return -1;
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
    const std::string val = Unquote(Trim(line.substr(eq + 1)));
    if (key.empty()) {
      continue;
    }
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

bool LoadDotEnv() {
  const char* candidates[] = {".env", "..\\.env", "..\\..\\.env", "exchange_parse\\.env"};
  for (const char* rel : candidates) {
    const int n = LoadDotEnvFile(rel);
    if (n >= 0) {
      std::cout << "loaded .env from \"" << rel << "\" (" << n << " new vars)"
                << std::endl;
      return true;
    }
  }
  const std::string beside = ExeDir() + ".env";
  if (!beside.empty()) {
    const int n = LoadDotEnvFile(beside);
    if (n >= 0) {
      std::cout << "loaded .env from \"" << beside << "\" (" << n << " new vars)"
                << std::endl;
      return true;
    }
  }
  std::cout << "no .env file found" << std::endl;
  return false;
}
