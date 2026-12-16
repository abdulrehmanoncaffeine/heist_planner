#pragma once
#include <string>
#include "core/Types.h"
bool saveReplay(const char* path, const std::string& level, int lootValue, const PlayerAction* acts, int n);
bool loadReplay(const char* path, std::string& level, int& lootValue, PlayerAction* acts, int& n, int maxN);