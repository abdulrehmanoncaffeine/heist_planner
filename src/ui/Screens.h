// Screens.h: one factory per screen, so App::init can build every screen without seeing their classes
#pragma once
#include "ui/App.h"
Screen* makeRunScreen(App& app); // Run: the simulation played from a plan or by hand
Screen* makePlanScreen(App& app); // Plan: danger scrubber, auto-plan, compare and the hand-drawn route
Screen* makeLoginScreen(App& app); // Login: log in, register and password recovery
