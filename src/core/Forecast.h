#pragma once

// OWNER: M1. How the planner learns where guards will be (CONTRACT, guide section 10.2).
// Pure virtual interface: the simulation (M2) implements it from live state, StaticForecast (M1) from the patrol loops.
// Not in the lab manuals (it is plain C++ inheritance). It keeps core/ free of any dependency on sim/.
class IForecast
{
public:
    // Virtual destructor so a forecaster can be deleted through this interface. O(1)
    virtual ~IForecast()
    {
    }

    // Number of guards the forecast knows about.
    virtual int nGuards() const = 0;
    // Number of cameras the forecast knows about.
    virtual int nCameras() const = 0;
    virtual int guardRoomAt(int guard, int tick) const = 0;              // room of the guard at 'tick', valid for tick >= now
    virtual bool cameraCovers(int camera, int room, int tick) const = 0; // true if the camera watches 'room' at 'tick' (false while an EMP is active)
};
