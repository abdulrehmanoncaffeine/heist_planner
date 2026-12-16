// Theme.h: palette colours, layout sizes and font sizes shared by every screen
#pragma once
#include <SFML/Graphics/Color.hpp>

namespace Theme {
inline const sf::Color Bg(14, 17, 28);              // window background
inline const sf::Color Panel(24, 28, 44);           // right panel and text box fill
inline const sf::Color RoomFill(36, 42, 66);        // room interior
inline const sf::Color StartOutline(80, 200, 120);  // START room outline
inline const sf::Color VaultOutline(240, 190, 60);  // VAULT room outline
inline const sf::Color ExitOutline(90, 160, 240);   // EXIT room outline
inline const sf::Color RoomOutline(70, 78, 110);    // ordinary room outline
inline const sf::Color Door(120, 130, 160);         // corridor door
inline const sf::Color Locked(230, 170, 60);        // locked door
inline const sf::Color Vent(90, 200, 220);          // vent
inline const sf::Color Player(80, 220, 140);        // player marker
inline const sf::Color Guard(235, 80, 80);          // guard marker
inline const sf::Color Camera(255, 210, 80);        // camera marker
inline const sf::Color Danger(235, 80, 80, 70);     // danger overlay (alpha 70)
inline const sf::Color RouteStealth(80, 220, 140);  // stealth route
inline const sf::Color RouteBFS(235, 80, 80);       // BFS route
inline const sf::Color RouteDijkstra(240, 160, 60); // Dijkstra route
inline const sf::Color Text(225, 230, 245);         // main text
inline const sf::Color TextDim(140, 150, 175);      // secondary text
inline const sf::Color Button(45, 55, 100);         // button fill
inline const sf::Color ButtonHot(70, 90, 160);      // button fill under the mouse
inline const sf::Color Focus(110, 140, 255);        // focus outline
inline const sf::Color BoxOutline(60, 66, 96);      // text box outline and slider track

inline const int WIN_W = 1280;        // window width
inline const int WIN_H = 720;         // window height
inline const int TOP_H = 60;          // top bar height
inline const int MAP_W = 900;         // map viewport width
inline const int MAP_BOTTOM = 650;    // map viewport bottom edge
inline const int PANEL_X = 920;       // right panel left edge
inline const int PANEL_W = 340;       // right panel width
inline const int STRIP_Y = 650;       // bottom strip top edge

inline const unsigned int SIZE_TITLE = 24; // heading size
inline const unsigned int SIZE_BODY = 18;  // body text size
inline const unsigned int SIZE_SMALL = 14; // small label size
}
