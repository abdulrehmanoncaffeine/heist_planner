// Theme.h: palette colours, layout sizes and font sizes shared by every screen
#pragma once
#include <SFML/Graphics/Color.hpp>

namespace Theme {
inline const sf::Color Bg(19, 12, 30);              // window background, deep purple-black
inline const sf::Color Panel(30, 18, 44);           // panel fill
inline const sf::Color PanelBorder(110, 60, 140);   // 1px panel and box border
inline const sf::Color TopBarFill(34, 20, 50);      // top bar fill
inline const sf::Color RoomFill(40, 26, 62);        // room interior, slightly lighter than the background
inline const sf::Color StartOutline(60, 220, 210);  // START room outline (cyan: the entrance)
inline const sf::Color VaultOutline(240, 190, 60);  // VAULT room outline (gold)
inline const sf::Color ExitOutline(120, 150, 255);  // EXIT room outline
inline const sf::Color RoomOutline(130, 80, 170);   // ordinary room outline (purple)
inline const sf::Color Door(150, 100, 190);         // corridor door
inline const sf::Color Locked(255, 90, 110);        // locked door (pink-red)
inline const sf::Color Vent(60, 220, 210);          // vent and player ring (cyan)
inline const sf::Color Player(60, 220, 210);        // player marker (cyan)
inline const sf::Color Guard(235, 70, 90);          // guard marker
inline const sf::Color Camera(255, 140, 60);        // camera marker (orange)
inline const sf::Color Danger(235, 70, 90, 70);     // danger overlay (alpha 70)
inline const sf::Color RouteStealth(60, 220, 210);  // stealth route (cyan)
inline const sf::Color RouteBFS(235, 70, 90);       // BFS route (pink-red)
inline const sf::Color RouteDijkstra(255, 140, 60); // Dijkstra route (orange)
inline const sf::Color Text(240, 232, 250);         // main text, near white with a lavender tint
inline const sf::Color TextDim(170, 150, 190);      // secondary text and field labels
inline const sf::Color Button(40, 28, 68);          // secondary button fill
inline const sf::Color ButtonHot(66, 42, 104);      // button fill under the mouse
inline const sf::Color Focus(255, 45, 120);         // focus outline (accent pink)
inline const sf::Color BoxOutline(110, 60, 140);    // text box outline and slider track
inline const sf::Color Accent(255, 45, 120);        // hot pink: primary button, focus, active tab
inline const sf::Color AccentHot(255, 90, 150);     // primary button under the mouse
inline const sf::Color AccentText(25, 10, 30);      // dark text on pink
inline const sf::Color Grid(110, 60, 150, 34);      // faint background grid lines
inline const sf::Color GridMajor(110, 60, 150, 56); // every fourth grid line
inline const sf::Color Radar(130, 75, 160, 160);    // concentric radar circles
inline const sf::Color RadarFaint(120, 70, 150, 90);// diagonals and faint strokes
inline const sf::Color Teal(60, 170, 170);          // login crosshair and diagonals
inline const sf::Color Cyan(60, 220, 210);          // route, current tick, exact loot
inline const sf::Color Orange(255, 140, 60);        // registration marks, cameras
inline const sf::Color Label(170, 150, 190);        // small uppercase field and mono labels
inline const sf::Color InputBg(10, 8, 16);          // text box fill
inline const sf::Color InputBorder(150, 80, 160);   // text box border
inline const sf::Color ButtonBorder(130, 80, 170);  // secondary button border
inline const sf::Color Disabled(80, 62, 98);        // disabled border and text
inline const sf::Color VaultLine(150, 90, 190, 235);// vault door line drawing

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
