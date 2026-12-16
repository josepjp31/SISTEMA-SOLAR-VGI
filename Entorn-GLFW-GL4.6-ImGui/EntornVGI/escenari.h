#pragma once

#include "framework.h"
#include "material.h"
#include "visualitzacio.h"
#include <vector>
#include "CelestialBodyData.h"
#include "GestorRecursos.h"
#include "objLoader.h"
#include <random>

// Categoria astronomica/tecnica per agrupar l'objecte als menus i gestionar l'enfocament
enum class CategoriaObjecte {
	ESTRELLA,           // Sol
	PLANETA,            // Mercuri .. Neptu
	PLANETA_NAN,        // Pluto, Ceres (quan s'incorporin)
	SATELLIT_NATURAL,   // Lluna, Caront, llunes dels gegants...
	ASTRE_ARTIFICIAL,   // Coet Milano, Voyager 1/2, ISS, sondes...
	ORNAMENTAL          // Anells planetaris, cinturons visuals (no enfocables individualment)
};

// Context compartit durant el recorregut recursiu del graf d'escena
struct ContextRenderEscenari {
	GLuint shaderPhongID = 0;       // Shader estandard (orbites, anells, objectes sense normal map)
	GLuint shaderNormalMapID = 0;   // Shader amb normal mapping per a superficies planetaries
	GLuint shaderInstID = 0;		// Shader per implementar instancing #~#~#~#
	GLuint shaderActualID = 0;      // Shader actiu en aquest moment per evitar glUseProgram redundants
	bool mostrarOrbites = true;     // Controlat pel menu Visualitzacio
	bool iluminacioSolar = true;    // sw_mat[0]: emissio del Sol i llum puntual #0
	bool vistaClara = false;        // sw_mat[1]: llum ambient global
	bool sw_mat[5] = { false, false, true, false, true };
	glm::mat4 matriuVista = glm::mat4(1.0f);
	CacheUniformsShader* cachePhong = nullptr;
	CacheUniformsShader* cacheNormalMap = nullptr;

	CacheUniformsShader* cacheActual() const {
		return (shaderActualID == shaderNormalMapID && shaderNormalMapID != 0)
			? cacheNormalMap
			: cachePhong;
	}
};

// Dades individuals de cada cos qualsevol dins de l'escenari
class Object
{
public:
	Object() {}
	Object(const std::string& nom, double scale) : m_nom(nom), m_scale(scale) {}
	Object(const Object&) = delete;
	Object& operator=(const Object&) = delete;
	virtual ~Object() {
		unloadTexture();
		unloadNormMap();
		for (Object* o : m_sons)
			delete o;
		m_sons.clear();
	}

	// Nomes allibera textures si l'objecte n'es propietari directe (les compartides les allibera GestorRecursos)
	void unloadTexture() { if (m_propietariTextures && m_textureID != 0) { glDeleteTextures(1, &m_textureID); } m_textureID = 0; }
	void unloadNormMap() { if (m_propietariTextures && m_normalMapID != 0) { glDeleteTextures(1, &m_normalMapID); } m_normalMapID = 0; }
	GLuint loadTexture(const char* filepath) {
		unloadTexture();
		if (filepath == nullptr) return 0;
		m_propietariTextures = true;
		m_textureID = loadIMA_SOIL(filepath);
		if (m_textureID == 0)
			fprintf(stderr, "No s'ha pogut carregar: %s\n", filepath);
		else {
			glBindTexture(GL_TEXTURE_2D, m_textureID);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY, 8.0f);
		}
		return m_textureID;
	}
	GLuint loadNormMap(const char* filepath) {
		unloadNormMap();
		if (filepath == nullptr) return 0;
		m_propietariTextures = true;
		m_normalMapID = loadIMA_SOIL(filepath);
		if (m_normalMapID == 0)
			fprintf(stderr, "No s'ha pogut carregar: %s\n", filepath);
		else {
			glBindTexture(GL_TEXTURE_2D, m_normalMapID);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY, 8.0f);
		}
		return m_normalMapID;
	}
	bool addSon(Object* s) {
		if (s != nullptr && s->m_parent == nullptr && s != this) {
			s->m_parent = this;
			m_sons.push_back(s);
			return true;
		}
		return false;
	}

	virtual void drawObject(ContextRenderEscenari& ctx, const glm::mat4& matriuPare) = 0;

	// Actualitza l'estat orbital/rotacional i calcula la matriu de posicio global (m_trMatrix)
	// a partir de la matriu del pare, abans de construir la camera del frame actual.
	virtual void update(double tempsJ2000, const glm::mat4& matriuPare) {
		m_trMatrix = matriuPare;
		for (Object* son : m_sons)
			if (son) son->update(tempsJ2000, m_trMatrix);
	}

	GLuint m_textureID = 0;
	GLuint m_normalMapID = 0;
	bool m_propietariTextures = false; // false quan provenen de GestorRecursos (compartides entre escenaris)

	glm::mat4 m_trMatrix = glm::mat4(1.0f);
	double m_scale = 1.0f; //Scale / radi del objecte, s'utilitza per la camara, hauria de canviar el nom pero bue. Més tard ja veig

	std::string m_nom = "";

	// Metadades unificades d'observacio i organitzacio als menus
	CelestialBodyId m_id = CB_NONE;
	CategoriaObjecte m_categoria = CategoriaObjecte::PLANETA;
	bool m_enfocable = true;        // true: apareix als menus de focus i pot ser centre de camera
	bool m_mostrarEtiqueta = true;  // true: mostra etiqueta 2D al viewport quan les etiquetes son actives
	int m_ordreMenu = 0;            // Ordre deterministic de presentacio als menus (evita ordre aleatori d'unordered_map)

	std::vector<Object*> m_sons;
	Object* m_parent = nullptr;

	bool m_sw_mat[5] = { false, true, true, true, true };
};

class EsferaInt : public Object
{
public:
	double& m_radiCos = m_scale;
	double m_radiOrbita = 0.0f;

	double m_angleOrbitaInicial = 0.0f;
	double m_angleOrbita = 0.0f;
	double m_velAngular = 0.0f;

	double m_angleRotacioInicial = 0.0f;
	double m_angleRotacio = 0.0f;
	double m_velRotacio = 0.0f;

	double m_inclinacioEix = 0.0;
	double m_inclinacioOrbita = 0.0;

	//EsferaInt() {}
	EsferaInt(const std::string& nom, double radiCos, double radiOrbita, double angleOrbita, double velAngular, double angleRotacio, double velRotacio, double inclinacioEix = 0.0, double inclinacioOrbita = 0.0) :
		Object(nom, radiCos),
		m_radiOrbita(radiOrbita),
		m_angleOrbita(angleOrbita),
		m_angleOrbitaInicial(angleOrbita),
		m_velAngular(velAngular),
		m_angleRotacio(angleRotacio),
		m_angleRotacioInicial(angleRotacio),
		m_velRotacio(velRotacio),
		m_inclinacioEix(inclinacioEix),
		m_inclinacioOrbita(inclinacioOrbita) {}

	~EsferaInt() {}

	void drawObject(ContextRenderEscenari& ctx, const glm::mat4& matriuPare) override;
	void update(double tempsJ2000, const glm::mat4& matriuPare) override;

};

class AnellInt : public Object
{
public:
	double& m_radiExtern = m_scale;
	double m_radiIntern = 0.0;
	double m_inclinacioEix = 0.0;

	CVAO m_vao;

	AnellInt(const std::string& nom, double radiIntern, double radiExtern, double inclinacioEix = 0.0) :
		Object(nom, radiExtern),
		m_radiIntern(radiIntern),
		m_inclinacioEix(inclinacioEix)
	{
		m_categoria = CategoriaObjecte::ORNAMENTAL;
		m_enfocable = false;
		m_mostrarEtiqueta = false;
		m_vao = loadgluDisk_EBO(m_radiIntern, m_radiExtern, 80, 5);
	}

	~AnellInt()
	{
		if (m_vao.vaoId != 0)
		{
			glBindVertexArray(m_vao.vaoId);
			glDisableVertexAttribArray(0);
			glDisableVertexAttribArray(1);
			glDisableVertexAttribArray(2);
			glDisableVertexAttribArray(3);

			glBindBuffer(GL_ARRAY_BUFFER, 0);
			glDeleteBuffers(1, &m_vao.vboId);
			glDeleteBuffers(1, &m_vao.eboId);

			glBindVertexArray(0);
			glDeleteVertexArrays(1, &m_vao.vaoId);

			m_vao.vaoId = 0;
			m_vao.vboId = 0;
			m_vao.eboId = 0;
			m_vao.nVertexs = 0;
			m_vao.nIndices = 0;
		}
	}

	void drawObject(ContextRenderEscenari& ctx, const glm::mat4& matriuPare) override;
	void update(double tempsJ2000, const glm::mat4& matriuPare) override;
};

class EsferaReal : public Object
{
public:
	double& m_radiCos = m_scale;
	std::vector<CState3D> m_orbitStates;
	CVAO m_orbitVAO;

	int m_nOrbitStates = 0;
	int m_subSteps = 4;

	int m_headIdx = 0;
	double m_lastOrbit = 0.0;

	static int calcularNumEstadosOrbita(double periodSeconds)
	{
		if (periodSeconds <= 0.0)
			return 0;

		double periodDays = periodSeconds / 86400.0;

		double n = 16.0 * std::pow(periodDays, 2.0 / 3.0);

		if (n < 64)
			n = 64;
		else if (n > 4096)
			n = 4096;
		return n;
	}

	static int calcularSubStepsHermite(int nStates)
	{
		if (nStates <= 128)  return 8;
		return 4;
	}

	EsferaReal(const std::string& nom, CelestialBodyId id, double radii = 0.0) :
		Object(nom, radii), 
		m_nOrbitStates(calcularNumEstadosOrbita(cbList[id].m_period)),
		m_subSteps(calcularSubStepsHermite(m_nOrbitStates))
	{
		m_id = id;
	}

	void freeOrbitVAO()
	{
		if (m_orbitVAO.vaoId != 0)
		{
			glBindVertexArray(m_orbitVAO.vaoId);
			glDisableVertexAttribArray(0);
			glDisableVertexAttribArray(1);
			glDisableVertexAttribArray(2);
			glDisableVertexAttribArray(3);

			glBindBuffer(GL_ARRAY_BUFFER, 0);
			glDeleteBuffers(1, &m_orbitVAO.vboId);
			glDeleteBuffers(1, &m_orbitVAO.eboId);

			glBindVertexArray(0);
			glDeleteVertexArrays(1, &m_orbitVAO.vaoId);

			m_orbitVAO = {};
		}
	}

	~EsferaReal() {
		freeOrbitVAO();
	}

	void drawObject(ContextRenderEscenari& ctx, const glm::mat4& matriuPare) override;
	void update(double tempsJ2000, const glm::mat4& matriuPare) override;
};

class AnellReal : public Object // #~#~#~#
{
public:
	COBJModel* m_model;
	double& m_radiExtern = m_scale;
	double m_radiIntern;
	double m_inclinacioEix = 0.0;
	int m_numAsteroides;
	double m_velRotacio;
	double m_escala;
	std::vector<mat4> m_posAsteroides; //Posicio relativa a l'anell
	//mat4* m_posAsteroides; //Posicio relativa a l'anell
	mat4 m_posAnell; //Posicio relativa al pare
	double m_temps0;
	//cinturo
	bool m_heretaRotacio;
	AnellReal(const std::string& nom, char* pathOBJ, char* pathTexture, double radiInternKm, double radiExternKm, double inclinacioEix, int numAsteroides, double velRotacio, double escala, double gruixKm = 0.0, bool heretaRotacio = true) : // #~#~#~#
		m_model(new COBJModel()),
		Object(nom, radiExternKm * KM_TO_AU),
		m_radiIntern(radiInternKm * KM_TO_AU),
		m_inclinacioEix(inclinacioEix),
		m_numAsteroides(numAsteroides),
		m_velRotacio(velRotacio),
		m_escala(escala),
		m_temps0(0)
	{
		//cinturo
		m_heretaRotacio = heretaRotacio;
		m_mostrarEtiqueta = false;

		m_enfocable = false;
		m_posAnell = mat4(1.0);
		m_posAsteroides.resize(m_numAsteroides, mat4(1.0));
		//m_posAsteroides = new mat4[numAsteroides];
		//for (int i = 0; i < numAsteroides; i++)
		//{
		//	m_posAsteroides[i] = mat4(1.0);
		//}

		std::uniform_int_distribution<int> distribution(0, 3600);
		mat4 matrAux;
		float rotacioAlpha;
		float rotacioBeta;
		float translacio;
		float radi;
		std::random_device rd;
		std::uniform_real_distribution<double> distr_angle(0, 360);
		std::uniform_real_distribution<double> distr_radius(radiInternKm, radiExternKm);
		for (int i = 0; i < m_numAsteroides; i++)
		{
			std::default_random_engine generator_angle1(rd());
			rotacioAlpha = distr_angle(generator_angle1);
			std::default_random_engine generator_angle2(rd());
			rotacioBeta = distr_angle(generator_angle2);
			std::default_random_engine generator_angle3(rd());
			translacio = distr_angle(generator_angle3);
			std::default_random_engine generator_radius(rd());
			radi = distr_radius(generator_radius);
			radi *= KM_TO_AU;

			m_posAsteroides[i] = glm::rotate(m_posAsteroides[i], glm::radians(translacio), glm::vec3(0.0f, 0.0f, 1.0f));
			std::default_random_engine generator_z(rd());
			std::uniform_real_distribution<double> distr_z(-1.0, 1.0);
			float z = static_cast<float>(distr_z(generator_z) * gruixKm * KM_TO_AU);
			m_posAsteroides[i] = glm::translate(m_posAsteroides[i], glm::vec3(radi, 0.0f, z));			m_posAsteroides[i] = glm::rotate(m_posAsteroides[i], glm::radians(rotacioBeta), glm::vec3(0.0f, 1.0f, 0.0f));
			m_posAsteroides[i] = glm::rotate(m_posAsteroides[i], glm::radians(rotacioAlpha), glm::vec3(1.0f, 0.0f, 0.0f));
			m_posAsteroides[i] = glm::scale(m_posAsteroides[i], glm::vec3(escala));
		}
		//m_textureID = loadTexture(pathTexture);
		m_model->LoadModel(pathOBJ);
		m_model->load_INSTANCES_VAO_Asteroid(0, m_posAsteroides, m_numAsteroides);
	}

	~AnellReal()
	{
		delete m_model;
		//delete[] m_posAsteroides;
	}

	void drawObject(ContextRenderEscenari& ctx, const glm::mat4& matriuPare) override;
	void update(double tempsJ2000, const glm::mat4& matriuPare) override;
};

// Objecte real carregat des d'un .obj (Voyager, sondes...). Posicio real amb SPICE.
class ModelReal : public Object
{
public:
	COBJModel* m_model = nullptr;
	glm::vec3 m_centreModel;	// Centre geometric de l'OBJ, per centrar-lo a l'origen
	float m_escalaModel;		// Escala visual: a mida real (uns 4 m) seria invisible
	bool m_teDades = false;		// false si SPICE no te dades per a aquesta data
	CelestialBodyId m_objectiuAntena = CB_EARTH;	// Cos cap on apunta l'antena (la Voyager real apunta a la Terra)
	glm::vec3 m_dirAntena = glm::vec3(0.0f, 0.0f, 1.0f);	// Direccio (unitaria) de la nau cap a l'objectiu, calculada a update()

	static constexpr double TRAJ_SPAN_SEC = 2.0 * 365.25 * 86400.0; // 2 años
	static constexpr double TRAJ_DT_SEC = 3600.0;                 // 1 hora (1800.0 para 30 min)
	static constexpr int    N_TRAJ_STATES = static_cast<int>(TRAJ_SPAN_SEC / TRAJ_DT_SEC) + 1; // 17533 puntos
	static constexpr int    TRAJ_SUBSTEPS = 2;

	CVAO m_orbitVAO = {};
	std::vector<CState3D> m_trajStates;
	int m_headIdx = 0;
	double m_lastOrbit = 0.0;

	ModelReal(const std::string& nom, CelestialBodyId id, const char* fitxerOBJ, glm::vec3 centre, float escala)
		: Object(nom, escala), m_centreModel(centre), m_escalaModel(escala)
	{
		m_id = id;
		m_model = new COBJModel;
		char ruta[_MAX_PATH];
		strcpy_s(ruta, fitxerOBJ);
		if (m_model->LoadModel(ruta) != 0) {
			fprintf(stderr, "No s'ha pogut carregar: %s\n", fitxerOBJ);
			delete m_model; m_model = nullptr;
		}
	}

	~ModelReal()
	{
		freeOrbitVAO();
		delete m_model;
	}

	void freeOrbitVAO()
	{
		if (m_orbitVAO.vaoId != 0) {
			glDeleteVertexArrays(1, &m_orbitVAO.vaoId);
			glDeleteBuffers(1, &m_orbitVAO.vboId);
			glDeleteBuffers(1, &m_orbitVAO.eboId);
			m_orbitVAO = {};
		}
	}

	void drawObject(ContextRenderEscenari& ctx, const glm::mat4& matriuPare) override;
	void update(double tempsJ2000, const glm::mat4& matriuPare) override;
};

// Gestió de l'escenari complet del Sistema Solar (cossos, òrbites, textures i actualització orbital)
class Escenari
{
public:
	Escenari() {}
	~Escenari() { alliberaEscenari(); }

	// No es permet copiar un Escenari (gestiona memoria dinamica i recursos OpenGL)
	Escenari(const Escenari&) = delete;
	Escenari& operator=(const Escenari&) = delete;

	// Inicialitza VAO, textures i cossos del sistema solar vinculant-los als shaders actius (cridat des de la UI en triar/canviar mode)
	void creaEscenari(GLuint& shader_programID, GLuint& shaderNormalMapID, GLuint& shaderInstancingID, bool escalaReal);//CANVI_ESCENARIS

	// Renderitza els cossos celestes, l'anell de Saturn i les orbites (controlades pel flag mostrarOrbites de la UI)
	void dibuixaEscenari(GLuint sh_programID, GLuint shaderNormalMapID, GLuint instancing_programID, glm::mat4 MatriuVista, glm::mat4 MatriuTG, bool sw_mat[5], bool mostrarOrbites = true, const ParametresIluminacioEscenari* ilum = nullptr);

	// Actualitza els angles orbitals i de rotacio segons els parametres temporals d'EstatSimulacio
	// (enPausa, direccioTemps [+1/-1], escalaReal i factorVelocitat del timelapse).
	// Si forcarActualitzacio es true, recalcula posicions encara que la simulacio estigui en pausa.
	void updateVariables(double et = 0, double dt = 0.016, bool enPausa = false, int direccioTemps = 1, bool escalaReal = false, double factorVelocitat = 60.0, bool forcarActualitzacio = false);

	bool esInicialitzat() const { return m_inicialitzat; }

	// Cerca segura sense inserir claus nul-les al mapa (evita crashes per nullptr)
	Object* obtenirObjecte(CelestialBodyId id) const {
		auto it = m_objectList.find(id);
		return (it != m_objectList.end()) ? it->second : nullptr;
	}

	// Retorna tots els objectes enfocables de l'escenari ordenats per m_ordreMenu
	std::vector<const Object*> obtenirObjectesEnfocables() const;

	// Retorna el radi maxim de referencia del sistema (p. ex. orbita de Neptu) per escalar vistes globals entre modes
	virtual double obtenirRadiReferenciaSistema() const { return 210.0; }

	// Allibera els objectes de l'escenari (els VAOs i textures compartides s'alliberen un sol cop a GestorRecursos::AlliberarTot).
	void alliberaEscenari() {
		if (!m_inicialitzat && m_objectList.empty()) return;

		std::vector<Object*> roots;
		for (auto& p : m_objectList)
			if (p.second && p.second->m_parent == nullptr)
				roots.push_back(p.second);

		m_objectList.clear();

		for (Object* r : roots)
			delete r;
		roots.clear();

		m_inicialitzat = false;
		unloadCspiceKernels();

	}

	bool m_inicialitzat = false; // Evita recrear i filtrar textures/objectes si l'escenari ja esta carregat
	std::unordered_map<CelestialBodyId, Object*> m_objectList;

};
