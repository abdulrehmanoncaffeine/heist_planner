// Screens.h: one factory per screen, so App::init can build every screen without seeing their classes
#pragma once
#include "ui/App.h"
Screen* makeRunScreen(App& app); // Run: the simulation played from a plan or by hand
