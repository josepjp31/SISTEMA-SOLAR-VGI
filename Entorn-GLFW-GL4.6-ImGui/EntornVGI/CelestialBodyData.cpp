#include <string>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "CelestialBodyData.h"

// NASA CSPICE C API
extern "C" {
#include "cspice\SpiceUsr.h"
}

CelestialBodyId globalSystemOrigin = CB_SUN;

std::unordered_map<CelestialBodyId, CB> cbList;

void initCBList()
{
    cbList = 
    {

        { CB_SOLAR_SYSTEM_BARYCENTER, { "SOLAR SYSTEM BARYCENTER", "0", false, "", CB_NONE, calcularPeriodoOrbital(CB_SOLAR_SYSTEM_BARYCENTER, CB_NONE) } },
        { CB_PLUTO_BARYCENTER,        {"PLUTO BARYCENTER",        "9", false, "", CB_SUN, calcularPeriodoOrbital(CB_PLUTO_BARYCENTER, CB_SUN)} },

            // --- SOL Y PLANETAS ---
        { CB_SUN,     {"SUN",     "10",  true, "IAU_SUN",     CB_SOLAR_SYSTEM_BARYCENTER, calcularPeriodoOrbital(CB_SUN, CB_SOLAR_SYSTEM_BARYCENTER)} },
        { CB_MERCURY, {"MERCURY", "199", true, "IAU_MERCURY", CB_SUN, calcularPeriodoOrbital(CB_MERCURY, CB_SUN)} },
        { CB_VENUS,   {"VENUS",   "299", true, "IAU_VENUS",   CB_SUN, calcularPeriodoOrbital(CB_VENUS, CB_SUN)} },
        { CB_EARTH,   {"EARTH",   "399", true, "IAU_EARTH",   CB_SUN, calcularPeriodoOrbital(CB_EARTH, CB_SUN)} },
        { CB_MARS,    {"MARS",    "499", true, "IAU_MARS",    CB_SUN, calcularPeriodoOrbital(CB_MARS, CB_SUN)} },
        { CB_JUPITER, {"JUPITER", "599", true, "IAU_JUPITER", CB_SUN, calcularPeriodoOrbital(CB_JUPITER, CB_SUN)} },
        { CB_SATURN,  {"SATURN",  "699", true, "IAU_SATURN",  CB_SUN, calcularPeriodoOrbital(CB_SATURN, CB_SUN)} },
        { CB_URANUS,  {"URANUS",  "799", true, "IAU_URANUS",  CB_SUN, calcularPeriodoOrbital(CB_URANUS, CB_SUN)} },
        { CB_NEPTUNE, {"NEPTUNE", "899", true, "IAU_NEPTUNE", CB_SUN, calcularPeriodoOrbital(CB_NEPTUNE, CB_SUN)} },
        { CB_PLUTO,   {"PLUTO",   "999", true, "IAU_PLUTO",   CB_PLUTO_BARYCENTER, calcularPeriodoOrbital(CB_PLUTO, CB_PLUTO_BARYCENTER)} },

            // --- PLANETAS ENANOS ---
        { CB_CERES, {"CERES", "2000001", true, "IAU_CERES", CB_SUN, calcularPeriodoOrbital(CB_CERES, CB_SUN)} },

            // --- TIERRA ---
        { CB_MOON, {"MOON", "301", true, "IAU_MOON", CB_EARTH, calcularPeriodoOrbital(CB_MOON, CB_EARTH)} },

            // --- MARTE ---
        { CB_PHOBOS, {"PHOBOS", "401", true, "IAU_PHOBOS", CB_MARS, calcularPeriodoOrbital(CB_PHOBOS, CB_MARS)} },
        { CB_DEIMOS, {"DEIMOS", "402", true, "IAU_DEIMOS", CB_MARS, calcularPeriodoOrbital(CB_DEIMOS, CB_MARS)} },

            // --- JÚPITER ---
        { CB_IO,       {"IO",       "501", true, "IAU_IO",       CB_JUPITER, calcularPeriodoOrbital(CB_IO, CB_JUPITER)} },
        { CB_EUROPA,   {"EUROPA",   "502", true, "IAU_EUROPA",   CB_JUPITER, calcularPeriodoOrbital(CB_EUROPA, CB_JUPITER)} },
        { CB_GANYMEDE, {"GANYMEDE", "503", true, "IAU_GANYMEDE", CB_JUPITER, calcularPeriodoOrbital(CB_GANYMEDE, CB_JUPITER)} },
        { CB_CALLISTO, {"CALLISTO", "504", true, "IAU_CALLISTO", CB_JUPITER, calcularPeriodoOrbital(CB_CALLISTO, CB_JUPITER)} },

            // --- SATURNO ---
        { CB_MIMAS,     {"MIMAS",     "601", true, "IAU_MIMAS",     CB_SATURN, calcularPeriodoOrbital(CB_MIMAS, CB_SATURN)} },
        { CB_ENCELADUS, {"ENCELADUS", "602", true, "IAU_ENCELADUS", CB_SATURN, calcularPeriodoOrbital(CB_ENCELADUS, CB_SATURN)} },
        { CB_TETHYS,    {"TETHYS",    "603", true, "IAU_TETHYS",    CB_SATURN, calcularPeriodoOrbital(CB_TETHYS, CB_SATURN)} },
        { CB_DIONE,     {"DIONE",     "604", true, "IAU_DIONE",     CB_SATURN, calcularPeriodoOrbital(CB_DIONE, CB_SATURN)} },
        { CB_RHEA,      {"RHEA",      "605", true, "IAU_RHEA",      CB_SATURN, calcularPeriodoOrbital(CB_RHEA, CB_SATURN)} },
        { CB_TITAN,     {"TITAN",     "606", true, "IAU_TITAN",     CB_SATURN, calcularPeriodoOrbital(CB_TITAN, CB_SATURN)} },
        { CB_HYPERION,  {"HYPERION",  "607", true, "IAU_HYPERION",  CB_SATURN, calcularPeriodoOrbital(CB_HYPERION, CB_SATURN)} },
        { CB_IAPETUS,   {"IAPETUS",   "608", true, "IAU_IAPETUS",   CB_SATURN, calcularPeriodoOrbital(CB_IAPETUS, CB_SATURN)} },

            // --- URANO ---
        { CB_ARIEL,   {"ARIEL",   "701", true, "IAU_ARIEL",   CB_URANUS, calcularPeriodoOrbital(CB_ARIEL, CB_URANUS)} },
        { CB_UMBRIEL, {"UMBRIEL", "702", true, "IAU_UMBRIEL", CB_URANUS, calcularPeriodoOrbital(CB_UMBRIEL, CB_URANUS)} },
        { CB_TITANIA, {"TITANIA", "703", true, "IAU_TITANIA", CB_URANUS, calcularPeriodoOrbital(CB_TITANIA, CB_URANUS)} },
        { CB_OBERON,  {"OBERON",  "704", true, "IAU_OBERON",  CB_URANUS, calcularPeriodoOrbital(CB_OBERON, CB_URANUS)} },
        { CB_MIRANDA, {"MIRANDA", "705", true, "IAU_MIRANDA", CB_URANUS, calcularPeriodoOrbital(CB_MIRANDA, CB_URANUS)} },

            // --- NEPTUNO ---
        { CB_TRITON, {"TRITON", "801", true, "IAU_TRITON", CB_NEPTUNE, calcularPeriodoOrbital(CB_TRITON, CB_NEPTUNE)} },

            // --- PLUTÓN ---
        { CB_CHARON, {"CHARON", "901", true, "IAU_CHARON", CB_PLUTO_BARYCENTER, calcularPeriodoOrbital(CB_CHARON, CB_PLUTO_BARYCENTER)} },

            // --- ASTRES ARTIFICIALS / NAUS ---
        { CB_VOYAGER1, {"VOYAGER1", "-31", false, "", CB_NONE, calcularPeriodoOrbital(CB_VOYAGER1, CB_NONE)} },
        { CB_VOYAGER2, {"VOYAGER2", "-32", false, "", CB_NONE, calcularPeriodoOrbital(CB_VOYAGER2, CB_NONE)} },

    };
}

std::string kernels[] = { 
    "cbdata\\naif0012.tls",
    "cbdata\\pck00011.tpc",
    "cbdata\\de440.bsp",
    "cbdata\\outer_planets_lite_1800_2200.bsp",
 //   "cbdata\\1000036.bsp",
 //   "cbdata\\codes_300ast_20100725.bsp",
 //   "cbdata\\plu060.bsp",
    "cbdata\\Voyager_1.a54206u_V0.2_merged.bsp",	// Voyager 1 des del llancament (1977); vgr1.x2100 el substitueix a partir de 1981
    "cbdata\\Voyager_2.m05016u.merged.bsp",		// Voyager 2 des del llancament (1977); vgr2.x2100 el substitueix a partir de 1989
    "cbdata\\vgr1.x2100.bsp",
    "cbdata\\vgr2.x2100.bsp",
	"cbdata\\gm_de440.tpc",
    "cbdata\\mars_moons_1800_2200.bsp",
    "cbdata\\jup_moons_1800_2200.bsp",
    "cbdata\\sat_moons_1800_2200.bsp",
    "cbdata\\ura_moons_1800_2200.bsp",
    "cbdata\\nep_moons_1800_2200.bsp",
    "cbdata\\plu_moons_1800_2200.bsp"
    ""
};

void loadCspiceKernels()
{
    for (std::string &file : kernels)
        furnsh_c(file.c_str());
    erract_c("SET", 0, (char*)"RETURN");
    errprt_c("SET", 0, (char*)"NONE");
}

void unloadCspiceKernels()
{
    kclear_c();
}

double calcularPeriodoOrbital(CelestialBodyId body, CelestialBodyId orbitedBody)
{
    double period = 0.0;

    if (orbitedBody != CB_NONE)
    {
        CState3D st = getCBstate(body, orbitedBody, 0.0);
        double state[6] = { st.x, st.y, st.z, st.vx, st.vy, st.vz };
        double GM_parent = 0.0, GM_body = 0.0;
        SpiceInt dim = 0;

        bodvcd_c(orbitedBody, "GM", 1, &dim, &GM_parent);
        if (!failed_c())
        {
            bodvcd_c(body, "GM", 1, &dim, &GM_body);
            if (failed_c()) { reset_c(); GM_body = 0.0; }

            double GM_eff = GM_parent + GM_body;
            if (orbitedBody >= 0 && orbitedBody <= 9)
            {
                double ratio = (GM_parent - GM_body) / GM_parent;
                GM_eff = GM_parent * ratio * ratio * ratio;
            }

            double osc[SPICE_OSCLTX_NELTS];
            oscltx_c(state, 0.0, GM_eff, osc);
            if (!failed_c() && osc[10] > 0.0)
                period = osc[10];
            else
                reset_c();
        }
        else
        {
            reset_c();
        }
    }

    return period;
}

CState3D getCBstate(CelestialBodyId body, CelestialBodyId origin, double et)
{
    double state[6] = {0,0,0,0,0,0}, lt;

    //spkezr_c(std::to_string(cbList[body].m_id).c_str(), et, "ECLIPJ2000", "NONE", std::to_string(cbList[origin].m_id).c_str(), state, &lt);
    spkez_c(body, et, "ECLIPJ2000", "NONE", origin, state, &lt);
    if (failed_c()) {
        reset_c();
        return CState3D(state);
    }
	CState3D res = CState3D(state);

    return res;
}

CState3D mulState(CState3D &state, double val)
{
	state.x *= val; state.y *= val; state.z *= val;
	state.vx *= val; state.vy *= val; state.vz *= val;
	return state;
}

glm::mat4 getCBposMat(CelestialBodyId body, CelestialBodyId origin, double et)
{
    CState3D state = getCBstate(body, origin, et);
    glm::vec3 v(state.x * KM_TO_AU, state.y * KM_TO_AU, state.z * KM_TO_AU);
    return glm::translate(glm::mat4(1.0f), v);
}

glm::mat4 getCBrotMat(CelestialBodyId body, double et)
{
    double rot[3][3] = {};
    glm::mat4 rotationMatrix = glm::mat4(1.0f);
    
    if (!cbList[body].m_hasRotFrame)
        return rotationMatrix;

    pxform_c(cbList[body].m_rotationFrame.c_str(), "ECLIPJ2000", et, rot);
    if (failed_c())
    {
        reset_c();
        return rotationMatrix;
    }

	rotationMatrix = glm::mat4(glm::transpose(glm::make_mat3(&rot[0][0])));

    return rotationMatrix;
}

std::vector<CState3D> getTrajectoryStates(CelestialBodyId body, double et, int nStates)
{
    std::vector<CState3D> states;
    if (nStates < 2)
        return states;

    constexpr double TWO_YEARS_SEC = 2.0 * 365.25 * 86400.0;
    double dt = TWO_YEARS_SEC / static_cast<double>(nStates - 1);
    double time = et - TWO_YEARS_SEC;

    states.reserve(nStates);
    for (int i = 0; i < nStates; ++i)
    {
        // En el último paso forzamos 'et' exacto para evitar deriva de coma flotante
        double tEval = (i == nStates - 1) ? et : time;

        CState3D state = getCBstate(body, globalSystemOrigin, tEval);
        if (state.x == 0.0 && state.y == 0.0 && state.z == 0.0 &&
            state.vx == 0.0 && state.vy == 0.0 && state.vz == 0.0)
        {
            // Si antes de los 2 años aún no hay datos en el kernel SPICE, saltamos ese tramo
            time += dt;
            continue;
        }

        mulState(state, KM_TO_AU);
        state.vx *= dt;
        state.vy *= dt;
        state.vz *= dt;
        states.push_back(state);
        time += dt;
    }

    return states;
}

std::vector<CState3D> getOrbitStates(CelestialBodyId body, double et, int nStates)
{
    CB& props = cbList[body];
    std::vector<CState3D> states;

    if (nStates < 2 || body == globalSystemOrigin)
        return states;

    bool isClosedOrbit = (props.m_orbitedObject != CB_NONE && props.m_period > 0.0);
    CelestialBodyId referenceBody = isClosedOrbit ? props.m_orbitedObject : globalSystemOrigin;

    constexpr double TWO_YEARS_SEC = 2.0 * 365.25 * 86400.0;
    double span = isClosedOrbit ? props.m_period : TWO_YEARS_SEC;
    double dt = span / static_cast<double>(isClosedOrbit ? nStates : (nStates - 1));
    double time = isClosedOrbit ? (et - props.m_period * 0.5) : (et - TWO_YEARS_SEC);

    states.reserve(isClosedOrbit ? (nStates + 1) : nStates);

    for (int i = 0; i < nStates; ++i)
    {
        // En trayectoria abierta aseguramos que el último punto sea exactamente 'et'
        double tEval = (!isClosedOrbit && i == nStates - 1) ? et : time;

        CState3D state = getCBstate(body, referenceBody, tEval);
        if (state.x == 0.0 && state.y == 0.0 && state.z == 0.0 &&
            state.vx == 0.0 && state.vy == 0.0 && state.vz == 0.0)
        {
            if (isClosedOrbit)
                return std::vector<CState3D>(); // Una órbita cerrada incompleta no es válida

            time += dt;
            continue; // En trayectoria abierta saltamos fechas sin datos en el kernel
        }

        mulState(state, KM_TO_AU);
        state.vx *= dt;
        state.vy *= dt;
        state.vz *= dt;
        states.push_back(state);
        time += dt;
    }

    // Solo cerramos el bucle si es una órbita periódica
    if (isClosedOrbit && static_cast<int>(states.size()) == nStates)
        states.push_back(states[0]);

    return states;
}

double getCB_radii(CelestialBodyId body)
{
    const CB& props = cbList[body];

    double radii[3] = { 0.0 };
    SpiceInt dimReturned = 0;

    bodvrd_c(props.m_id.c_str(), "RADII", 3, &dimReturned, radii);

    if (failed_c() || dimReturned < 3)
    {
        reset_c();
        return -1.0;
    }

    // Media aritmética de los 3 semiejes (ecuatorial X, ecuatorial Y, polar Z)
    double meanRadiusKm = (radii[0] + radii[1] + radii[2]) / 3.0;
    double radiusInAU = meanRadiusKm * KM_TO_AU;

    return radiusInAU;
}
