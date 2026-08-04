#pragma once

#include <string>

// Load KEY=VALUE pairs from a dotenv file into the process environment.
// Does not override variables already set in the environment.
// Returns number of new vars applied, or -1 if the file could not be opened.
int LoadDotEnvFile(const std::string& path);

// Search common locations (cwd, parents, next to the executable) and load the
// first .env found. Prints a short status line to stdout.
// Returns true if a file was loaded.
bool LoadDotEnv();
