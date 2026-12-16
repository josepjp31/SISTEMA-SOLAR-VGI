#pragma once

#include <unordered_map>

enum CelestialBodyId {
    CB_SOLAR_SYSTEM_BARYCENTER = 0,
    CB_SUN = 10,
    // --- INNER PLANETS ---
    CB_MERCURY = 199,
    CB_VENUS = 299,
    CB_EARTH = 399,
    CB_MARS = 499,
    // --- OUTER PLANETS---
    CB_JUPITER = 599,
    CB_SATURN = 699,
    CB_URANUS = 799,
    CB_NEPTUNE = 899,
    // --- DWARF PLANETS ---
    CB_CERES = 2000001,
    CB_PLUTO = 999,
    CB_PLUTO_BARYCENTER = 9,
    // --- SYSTEM MOONS ---
    CB_MOON = 301,       // Earth
    // Mars
    CB_PHOBOS = 401,
    CB_DEIMOS = 402,
    // Jupiter
    CB_IO = 501,
    CB_EUROPA = 502,
    CB_GANYMEDE = 503,
    CB_CALLISTO = 504,
    // Saturn
    CB_MIMAS = 601,
    CB_ENCELADUS = 602,
    CB_TETHYS = 603,
    CB_DIONE = 604,
    CB_RHEA = 605,
    CB_TITAN = 606,
    CB_HYPERION = 607,
    CB_IAPETUS = 608,
    // Uranus
    CB_ARIEL = 701,
    CB_UMBRIEL = 702,
    CB_TITANIA = 703,
    CB_OBERON = 704,
    CB_MIRANDA = 705,
    // Neptune
    CB_TRITON = 801,
    // Pluto
    CB_CHARON = 901,
    //CB_NIX = 902,
    //CB_HYDRA = 903,
    //CB_KERBEROS = 904,
    //CB_STYX = 905,
    // --- ASTRES ARTIFICIALS / NAUS ---
    CB_VOYAGER1 = -31,
    CB_VOYAGER2 = -32,
    CB_MILANO = -1000,      // Nau espacial Milano pilotable i observable com a centre
    CB_NONE = -99999
};

struct CB {
    std::string m_name;
    std::string m_id;
    //int m_id;
    bool m_hasRotFrame = false;
    std::string m_rotationFrame;
    CelestialBodyId m_orbitedObject;
    double m_period;
};

const double KM_TO_AU = 1.0 / 149597870.7;
extern CelestialBodyId globalSystemOrigin;
extern std::unordered_map<CelestialBodyId, CB> cbList;

struct CState3D {
	double x, y, z;
	double vx, vy, vz;
	CState3D() : x(0), y(0), z(0), vx(0), vy(0), vz(0) {}
    CState3D(double* state) : x(state[0]), y(state[1]), z(state[2]), vx(state[3]), vy(state[4]), vz(state[5]) {}
    CState3D(double x, double y, double z, double vx, double vy, double vz) : x(x), y(y), z(z), vx(vx), vy(vy), vz(vz) {}
    CState3D(const CState3D& state) : x(state.x), y(state.y), z(state.z), vx(state.vx), vy(state.vy), vz(state.vz) {}
};

CState3D mulState(CState3D& state, double val);

CState3D getCBstate(CelestialBodyId body, CelestialBodyId origin, double et);
glm::mat4 getCBposMat(CelestialBodyId body, CelestialBodyId origin, double et);
glm::mat4 getCBrotMat(CelestialBodyId body, double et);
double getCB_radii(CelestialBodyId body);

double calcularPeriodoOrbital(CelestialBodyId body, CelestialBodyId orbitedBody);
std::vector<CState3D> getOrbitStates(CelestialBodyId body, double et, int nStates);


void loadCspiceKernels();
void unloadCspiceKernels();
void initCBList();
