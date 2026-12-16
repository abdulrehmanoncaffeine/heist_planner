// Screens.h: one factory per screen, so App::init can build every screen without seeing their classes
#pragma once
#include "ui/App.h"
Screen* makeRunScreen(App& app); // Run: the simulation played from a plan or by hand
Screen* makePlanScreen(App& app); // Plan: danger scrubber, auto-plan, compare and the hand-drawn route
Screen* makeLoginScreen(App& app); // Login: log in, register and password recovery
Screen* makeMenuScreen(App& app); // Menu: role-based main menu
Screen* makeLevelsScreen(App& app); // Level select: one card per level with its best score
Screen* makeResultScreen(App& app); // Result: outcome, score breakdown, rank and replay save
Screen* makeBoardScreen(App& app); // Leaderboard: top 10 per level with merge-sort buttons
Screen* makeReplayScreen(App& app); // Replay: step, step back and scrub through a run
Screen* makeBenchScreen(App& app); // Benchmark: sort table, bar chart and planner timings
Screen* makeChiefScreen(App& app); // Security Chief: edit loops and cameras, test and save
Screen* makeAdminScreen(App& app); // Admin: users, levels, leaderboard reset and statistics
