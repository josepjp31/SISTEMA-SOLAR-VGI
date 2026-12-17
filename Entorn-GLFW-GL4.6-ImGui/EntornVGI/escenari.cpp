#include "escenari.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include <algorithm>

// Activa el shader objectiu nomes si es diferent del shader actual per evitar glUseProgram redundants
static void activarShaderSiCal(ContextRenderEscenari& ctx, GLuint shaderObjectiu)
{
	if (shaderObjectiu != 0 && ctx.shaderActualID != shaderObjectiu)
	{
		glUseProgram(shaderObjectiu);
		ctx.shaderActualID = shaderObjectiu;
	}
}

// Aplica el material blanc (1,1,1,1) i flags d'intensitat usant el cache d'uniforms (zero glGetUniformLocation)
static void aplicarMaterialCache(const CacheUniformsShader& cache, const bool sw_mater[5])
{
	if (cache.locSwIntensity != -1)
		glUniform4i(cache.locSwIntensity, sw_mater[0], sw_mater[1], sw_mater[2], sw_mater[3]);
	if (cache.locSwMaterial != -1)
		glUniform1i(cache.locSwMaterial, sw_mater[4]);

	const float em = sw_mater[0] ? 1.0f : 0.0f;
	const float am = sw_mater[1] ? 1.0f : 0.0f;
	const float di = sw_mater[2] ? 1.0f : 0.0f;
	const float sp = sw_mater[3] ? 1.0f : 0.0f;
	const float sh = sw_mater[3] ? 32.0f : 0.0f;

	if (cache.locMatEmission != -1)  glUniform4f(cache.locMatEmission, em, em, em, 1.0f);
	if (cache.locMatAmbient != -1)   glUniform4f(cache.locMatAmbient, am, am, am, 1.0f);
	if (cache.locMatDiffuse != -1)   glUniform4f(cache.locMatDiffuse, di, di, di, 1.0f);
	if (cache.locMatSpecular != -1)  glUniform4f(cache.locMatSpecular, sp, sp, sp, 1.0f);
	if (cache.locMatShininess != -1) glUniform1f(cache.locMatShininess, sh);
}


// Sincronitza matrius i llums al shader de normal mapping directament des de CPU (zero glGetUniform*)
static void SincronitzarShaderNormalMap(const CacheUniformsShader& cache, const glm::mat4& matriuVista, const ParametresIluminacioEscenari& ilum)
{
	if (cache.locProjectionMatrix != -1)
		glUniformMatrix4fv(cache.locProjectionMatrix, 1, GL_FALSE, &ilum.matriuProjeccio[0][0]);
	if (cache.locViewMatrix != -1)
		glUniformMatrix4fv(cache.locViewMatrix, 1, GL_FALSE, &matriuVista[0][0]);
	if (cache.locNormalMatrix != -1) {
		glm::mat4 nm = glm::transpose(glm::inverse(matriuVista));
		glUniformMatrix4fv(cache.locNormalMatrix, 1, GL_FALSE, &nm[0][0]);
	}
	if (cache.locLightModelAmbient != -1) {
		if (ilum.llumAmbient) glUniform4f(cache.locLightModelAmbient, 0.5f, 0.5f, 0.5f, 1.0f);
		else glUniform4f(cache.locLightModelAmbient, 0.0f, 0.0f, 0.0f, 1.0f);
	}
	if (cache.locFixedLight != -1)
		glUniform1i(cache.locFixedLight, ilum.llumFixa ? GL_TRUE : GL_FALSE);

	if (ilum.llums != nullptr) {
		const int count = (ilum.numLlums < 8) ? ilum.numLlums : 8;
		for (int i = 0; i < count; ++i) {
			const LLUM& l = ilum.llums[i];
			const CacheUniformsShader::LocLlum& loc = cache.locLlums[i];
			if (loc.swLight != -1)       glUniform1i(loc.swLight, l.encesa ? GL_TRUE : GL_FALSE);
			if (loc.position != -1)      glUniform4f(loc.position, (GLfloat)l.posicio.x, (GLfloat)l.posicio.y, (GLfloat)l.posicio.z, (GLfloat)l.posicio.w);
			if (loc.diffuse != -1)       glUniform4f(loc.diffuse, (GLfloat)l.difusa.r, (GLfloat)l.difusa.g, (GLfloat)l.difusa.b, (GLfloat)l.difusa.a);
			if (loc.specular != -1)      glUniform4f(loc.specular, (GLfloat)l.especular.r, (GLfloat)l.especular.g, (GLfloat)l.especular.b, (GLfloat)l.especular.a);
			if (loc.attenuation != -1)   glUniform3f(loc.attenuation, (GLfloat)l.atenuacio.a, (GLfloat)l.atenuacio.b, (GLfloat)l.atenuacio.c);
			if (loc.restricted != -1)    glUniform1i(loc.restricted, l.restringida ? GL_TRUE : GL_FALSE);
			if (loc.spotDirection != -1) glUniform3f(loc.spotDirection, (GLfloat)l.spotdirection.x, (GLfloat)l.spotdirection.y, (GLfloat)l.spotdirection.z);
			if (loc.spotCosCutoff != -1) glUniform1f(loc.spotCosCutoff, l.spotcoscutoff);
			if (loc.spotExponent != -1)  glUniform1f(loc.spotExponent, l.spotexponent);
		}
	}
}

void EsferaInt::drawObject(ContextRenderEscenari& ctx, const glm::mat4& matriuPare)
{
	// 1. DIBUIXAR L'ÒRBITA (nomes si mostrarOrbites esta actiu a la UI i el cos te orbita)
	if (ctx.mostrarOrbites && m_radiOrbita > 0.0)
	{
		activarShaderSiCal(ctx, ctx.shaderPhongID);
		const CacheUniformsShader* cacheOrb = ctx.cacheActual();

		// Pla orbital inclinat respecte al sistema de referencia del pare
		glm::mat4 matriuPlaOrbita = glm::rotate(matriuPare, (float)glm::radians(m_inclinacioOrbita), vec3(1.0f, 0.0f, 0.0f));
		glm::mat4 matriuOrb = glm::scale(matriuPlaOrbita, vec3((float)m_radiOrbita));

		if (cacheOrb) {
			if (cacheOrb->locTextur != -1)            glUniform1i(cacheOrb->locTextur, GL_FALSE);
			if (cacheOrb->locSwMaterial != -1)        glUniform1i(cacheOrb->locSwMaterial, GL_FALSE);
			if (cacheOrb->locSwIntensity != -1)       glUniform4i(cacheOrb->locSwIntensity, GL_TRUE, GL_FALSE, GL_FALSE, GL_FALSE);
			if (cacheOrb->locUseNormalMatrixPV != -1) glUniform1i(cacheOrb->locUseNormalMatrixPV, GL_FALSE);
			if (cacheOrb->locModelMatrix != -1)       glUniformMatrix4fv(cacheOrb->locModelMatrix, 1, GL_FALSE, &matriuOrb[0][0]);
		}

		CVAO orbitVAO = Get_VAOList(GLUT_TORUS);
		if (orbitVAO.vaoId != 0)
		{
			glBindVertexArray(orbitVAO.vaoId);
			glDrawArrays(GL_LINE_LOOP, 0, orbitVAO.nVertexs);
			glBindVertexArray(0);
		}
	}

	// 2. MATRIU DE MODEL DEL PROPI COS (usa m_trMatrix ja calculada a update() abans de la camera)
	glm::mat4 ModelMatrix = glm::rotate(m_trMatrix, (float)glm::radians(m_inclinacioEix), vec3(1.0f, 0.0f, 0.0f));
	ModelMatrix = glm::rotate(ModelMatrix, (float)glm::radians(m_angleRotacio), vec3(0.0f, 0.0f, 1.0f));
	ModelMatrix = glm::scale(ModelMatrix, vec3((float)m_radiCos));

	// 3. SELECCIÓ DE SHADER (normal mapping si disposa de mapa normal valid)
	const bool usaNormalMap = (m_normalMapID != 0 && ctx.shaderNormalMapID != 0);
	activarShaderSiCal(ctx, usaNormalMap ? ctx.shaderNormalMapID : ctx.shaderPhongID);
	const CacheUniformsShader* cache = ctx.cacheActual();

	// 4. CONFIGURACIÓ DE MATRIUS (incloent normalMatrixPV precalculada a CPU), TEXTURA DIFUSA I MAPA NORMAL
	if (cache) {
		if (cache->locModelMatrix != -1)
			glUniformMatrix4fv(cache->locModelMatrix, 1, GL_FALSE, &ModelMatrix[0][0]);

		if (cache->locUseNormalMatrixPV != -1 && cache->locUNormalMatrixPV != -1) {
			glm::mat3 normalMatPV = glm::mat3(glm::transpose(glm::inverse(ctx.matriuVista * ModelMatrix)));
			glUniform1i(cache->locUseNormalMatrixPV, GL_TRUE);
			glUniformMatrix3fv(cache->locUNormalMatrixPV, 1, GL_FALSE, &normalMatPV[0][0]);
		}

		if (m_textureID != 0)
		{
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, m_textureID);
			if (cache->locTextur != -1)  glUniform1i(cache->locTextur, GL_TRUE);
			if (cache->locTexture0 != -1) glUniform1i(cache->locTexture0, 0);
		}
		else
		{
			if (cache->locTextur != -1) glUniform1i(cache->locTextur, GL_FALSE);
		}

		if (usaNormalMap)
		{
			glActiveTexture(GL_TEXTURE1);
			glBindTexture(GL_TEXTURE_2D, m_normalMapID);
			if (cache->locNormalMap != -1) glUniform1i(cache->locNormalMap, 1);
		}

		// Combinar m_sw_mat de l'objecte amb les opcions globals del menu Visualitzacio
		bool swMatCombinat[5] = {
			m_sw_mat[0] && ctx.iluminacioSolar,
			ctx.vistaClara,
			ctx.sw_mat[2],
			ctx.sw_mat[3],
			m_sw_mat[4]
		};
		aplicarMaterialCache(*cache, swMatCombinat);
	}

	// 5. DIBUIXAR L'ESFERA
	draw_TriEBO_Object(GLU_SPHERE);

	// Restaurar estat de textures i normal matrix per seguretat
	if (cache && cache->locUseNormalMatrixPV != -1)
		glUniform1i(cache->locUseNormalMatrixPV, GL_FALSE);

	if (usaNormalMap)
	{
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, 0);
	}
	if (m_textureID != 0)
	{
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, 0);
		if (cache && cache->locTextur != -1) glUniform1i(cache->locTextur, GL_FALSE);
	}

	// 6. DIBUIXAR ELS FILLS (satèl·lits, anells, etc.) AMB LA POSICIÓ DEL PARE
	for (Object* o : m_sons)
		if (o)
			o->drawObject(ctx, m_trMatrix);
}

void EsferaInt::update(double tempsJ2000, const glm::mat4& matriuPare)
{
	if (m_radiOrbita > 0.0)
	{
		m_angleOrbita = std::fmod(m_angleOrbitaInicial + m_velAngular * tempsJ2000, 360.0);
		if (m_angleOrbita < 0.0) m_angleOrbita += 360.0;
	}

	m_angleRotacio = std::fmod(m_angleRotacioInicial + m_velRotacio * tempsJ2000, 360.0);
	if (m_angleRotacio < 0.0) m_angleRotacio += 360.0;

	// Calcular la posicio orbital global respecte a matriuPare abans de dibuixar (0 frames de lag)
	glm::mat4 matriuPlaOrbita = glm::rotate(matriuPare, (float)glm::radians(m_inclinacioOrbita), vec3(1.0f, 0.0f, 0.0f));
	float xOrb = (float)(m_radiOrbita * cos(glm::radians(m_angleOrbita)));
	float yOrb = (float)(m_radiOrbita * sin(glm::radians(m_angleOrbita)));
	glm::mat4 matriuPosicio = glm::translate(matriuPlaOrbita, vec3(xOrb, yOrb, 0.0f));

	// m_trMatrix passa nomes la posicio als fills sense inclinar els seus eixos
	m_trMatrix = matriuPare;
	m_trMatrix[3] = matriuPosicio[3];

	for (Object* son : m_sons)
		if (son) son->update(tempsJ2000, m_trMatrix);
}

void AnellInt::update(double tempsJ2000, const glm::mat4& matriuPare)
{
	m_trMatrix = matriuPare;
	for (Object* son : m_sons)
		if (son) son->update(tempsJ2000, m_trMatrix);
}

void AnellInt::drawObject(ContextRenderEscenari& ctx, const glm::mat4& matriuPare)
{
	// 1. Dibuixar amb el shader Phong estandard (suporta sw_twoSided per a superficies primes)
	activarShaderSiCal(ctx, ctx.shaderPhongID);
	const CacheUniformsShader* cache = ctx.cacheActual();

	// 2. Hereta la posició del planeta pare i aplica inclinació axial (els radis ja estan al CVAO)
	m_trMatrix = matriuPare;
	glm::mat4 ModelMatrix = glm::rotate(m_trMatrix, (float)glm::radians(m_inclinacioEix), vec3(1.0f, 0.0f, 0.0f));
	if (cache) {
		if (cache->locModelMatrix != -1)
			glUniformMatrix4fv(cache->locModelMatrix, 1, GL_FALSE, &ModelMatrix[0][0]);

		if (cache->locUseNormalMatrixPV != -1 && cache->locUNormalMatrixPV != -1) {
			glm::mat3 normalMatPV = glm::mat3(glm::transpose(glm::inverse(ctx.matriuVista * ModelMatrix)));
			glUniform1i(cache->locUseNormalMatrixPV, GL_TRUE);
			glUniformMatrix3fv(cache->locUNormalMatrixPV, 1, GL_FALSE, &normalMatPV[0][0]);
		}

		// 3. Configuració de textura difusa
		if (m_textureID != 0)
		{
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, m_textureID);
			if (cache->locTextur != -1)  glUniform1i(cache->locTextur, GL_TRUE);
			if (cache->locTexture0 != -1) glUniform1i(cache->locTexture0, 0);
		}
		else
		{
			if (cache->locTextur != -1) glUniform1i(cache->locTextur, GL_FALSE);
		}

		// 4. Combinar material amb opcions de la UI i activar il·luminació bilateral + transparència
		bool swMatAnell[5] = {
			m_sw_mat[0] && ctx.iluminacioSolar,
			ctx.vistaClara,
			ctx.sw_mat[2],
			false,
			true
		};
		aplicarMaterialCache(*cache, swMatAnell);

		if (cache->locSwTwoSided != -1) glUniform1i(cache->locSwTwoSided, GL_TRUE);
	}

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDepthMask(GL_FALSE);

	// 5. Dibuixar el CVAO propi (idèntic a draw_TriEBO_Object)
	if (m_vao.vaoId != 0)
	{
		glBindVertexArray(m_vao.vaoId);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_vao.eboId);
		glDrawElements(GL_TRIANGLES, m_vao.nIndices, GL_UNSIGNED_INT, nullptr);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
		glBindVertexArray(0);
	}

	// 6. Restaurar estats d'OpenGL i uniforms
	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
	if (cache) {
		if (cache->locSwTwoSided != -1) glUniform1i(cache->locSwTwoSided, GL_FALSE);
		if (cache->locUseNormalMatrixPV != -1) glUniform1i(cache->locUseNormalMatrixPV, GL_FALSE);
	}

	if (m_textureID != 0)
	{
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, 0);
		if (cache && cache->locTextur != -1) glUniform1i(cache->locTextur, GL_FALSE);
	}

	// 7. Propagar als fills
	for (Object* o : m_sons)
		if (o)
			o->drawObject(ctx, m_trMatrix);
}

void EsferaReal::drawObject(ContextRenderEscenari& ctx, const glm::mat4& matriuPare)
{

	// 1. DIBUIXAR L'ÒRBITA (nomes si mostrarOrbites esta actiu a la UI i el cos te orbita)
	if (ctx.mostrarOrbites && m_orbitVAO.vaoId != 0)
	{
		activarShaderSiCal(ctx, ctx.shaderPhongID);
		const CacheUniformsShader* cacheOrb = ctx.cacheActual();

		// Extraer solo la traslación de matriuPare (sin heredar la rotación axial del padre)
		glm::mat4 matriuOrb = glm::mat4(1.0f);
		matriuOrb[3] = matriuPare[3];

		if (cacheOrb) {
			if (cacheOrb->locTextur != -1)            glUniform1i(cacheOrb->locTextur, GL_FALSE);
			if (cacheOrb->locSwMaterial != -1)        glUniform1i(cacheOrb->locSwMaterial, GL_FALSE);
			if (cacheOrb->locSwIntensity != -1)       glUniform4i(cacheOrb->locSwIntensity, GL_TRUE, GL_FALSE, GL_FALSE, GL_FALSE);
			if (cacheOrb->locUseNormalMatrixPV != -1) glUniform1i(cacheOrb->locUseNormalMatrixPV, GL_FALSE);
			if (cacheOrb->locModelMatrix != -1)       glUniformMatrix4fv(cacheOrb->locModelMatrix, 1, GL_FALSE, &matriuOrb[0][0]);
		}

		if (m_orbitVAO.vaoId != 0) {
			glBindVertexArray(m_orbitVAO.vaoId);
			//glBindBuffer(GL_ARRAY_BUFFER, vboId);
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_orbitVAO.eboId);
			glDrawElements(GL_LINES, m_orbitVAO.nIndices, GL_UNSIGNED_INT, 0);
			glBindVertexArray(0);
		}

	}

	// 2. MATRIU DE MODEL DEL PROPI COS (usa m_trMatrix ja calculada a update() abans de la camera)
	glm::mat4 ModelMatrix = glm::scale(m_trMatrix, vec3(m_radiCos));

	// 3. SELECCIÓ DE SHADER (normal mapping si disposa de mapa normal valid)
	const bool usaNormalMap = (m_normalMapID != 0 && ctx.shaderNormalMapID != 0);
	activarShaderSiCal(ctx, usaNormalMap ? ctx.shaderNormalMapID : ctx.shaderPhongID);
	const CacheUniformsShader* cache = ctx.cacheActual();

	// 4. CONFIGURACIÓ DE MATRIUS (incloent normalMatrixPV precalculada a CPU), TEXTURA DIFUSA I MAPA NORMAL
	if (cache) {
		if (cache->locModelMatrix != -1)
			glUniformMatrix4fv(cache->locModelMatrix, 1, GL_FALSE, &ModelMatrix[0][0]);

		if (cache->locUseNormalMatrixPV != -1 && cache->locUNormalMatrixPV != -1) {
			glm::mat3 normalMatPV = glm::mat3(glm::transpose(glm::inverse(ctx.matriuVista * ModelMatrix)));
			glUniform1i(cache->locUseNormalMatrixPV, GL_TRUE);
			glUniformMatrix3fv(cache->locUNormalMatrixPV, 1, GL_FALSE, &normalMatPV[0][0]);
		}

		if (m_textureID != 0)
		{
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, m_textureID);
			if (cache->locTextur != -1)  glUniform1i(cache->locTextur, GL_TRUE);
			if (cache->locTexture0 != -1) glUniform1i(cache->locTexture0, 0);
		}
		else
		{
			if (cache->locTextur != -1) glUniform1i(cache->locTextur, GL_FALSE);
		}

		if (usaNormalMap)
		{
			glActiveTexture(GL_TEXTURE1);
			glBindTexture(GL_TEXTURE_2D, m_normalMapID);
			if (cache->locNormalMap != -1) glUniform1i(cache->locNormalMap, 1);
		}

		// Combinar m_sw_mat de l'objecte amb les opcions globals del menu Visualitzacio
		bool swMatCombinat[5] = {
			m_sw_mat[0] && ctx.iluminacioSolar,
			ctx.vistaClara,
			ctx.sw_mat[2],
			ctx.sw_mat[3],
			m_sw_mat[4]
		};

		aplicarMaterialCache(*cache, swMatCombinat);
	}

	// 5. DIBUIXAR L'ESFERA
	draw_TriEBO_Object(GLU_SPHERE);

	// Restaurar estat de textures i normal matrix per seguretat
	if (cache && cache->locUseNormalMatrixPV != -1)
		glUniform1i(cache->locUseNormalMatrixPV, GL_FALSE);

	if (usaNormalMap)
	{
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, 0);
	}
	if (m_textureID != 0)
	{
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, 0);
		if (cache && cache->locTextur != -1) glUniform1i(cache->locTextur, GL_FALSE);
	}

	// 6. DIBUIXAR ELS FILLS (satèl·lits, anells, etc.) AMB LA POSICIÓ DEL PARE
	for (Object* o : m_sons)
		if (o)
			o->drawObject(ctx, m_trMatrix);
}

void update_Hermitte_Patch_EBO(const CVAO& vao, int patchIdx, const CState3D& p0, const CState3D& p1, int subSteps)
{
	CPunt3D ctr[4] = {
		{ p0.x, p0.y, p0.z },
		{ p1.x, p1.y, p1.z },
		{ p0.vx, p0.vy, p0.vz },
		{ p1.vx, p1.vy, p1.vz }
	};

	std::vector<double> patchVertices;
	patchVertices.reserve(subSteps * 3);

	float pas = 1.0f / static_cast<float>(subSteps);
	for (int s = 1; s <= subSteps; ++s)
	{
		float t = (s == subSteps) ? 1.0f : (s * pas);
		CPunt3D v = Punt_Corba_Hermitte(t, ctr);
		patchVertices.push_back(v.x);
		patchVertices.push_back(v.y);
		patchVertices.push_back(v.z);
	}

	int startVertex = 1 + patchIdx * subSteps;

	glBindBuffer(GL_ARRAY_BUFFER, vao.vboId);
	glBufferSubData(
		GL_ARRAY_BUFFER,
		static_cast<GLintptr>(startVertex * 3) * sizeof(double),
		static_cast<GLsizeiptr>(patchVertices.size()) * sizeof(double),
		patchVertices.data()
	);

	// Actualizar también el vértice 0 cuando se modifica el inicio del patch 0
	if (patchIdx == 0)
	{
		double v0[3] = { p0.x, p0.y, p0.z };
		glBufferSubData(GL_ARRAY_BUFFER, 0, 3 * sizeof(double), v0);
	}

	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void EsferaReal::update(double tempsJ2000, const glm::mat4& matriuPare)
{
	CState3D state = getCBstate(m_id, globalSystemOrigin, tempsJ2000);
	mulState(state, KM_TO_AU);
	glm::vec3 pos(state.x, state.y, state.z);

	m_trMatrix = glm::translate(glm::mat4(1.0f), pos);
	m_trMatrix = m_trMatrix * getCBrotMat(m_id, tempsJ2000);

	const CB& props = cbList[m_id];
	if (props.m_orbitedObject != CB_NONE && props.m_period > 0.0 && m_nOrbitStates >= 2)
	{
		double dt = props.m_period / static_cast<double>(m_nOrbitStates);
		double halfPeriod = props.m_period * 0.5;
		double diff = tempsJ2000 - m_lastOrbit;
		int steps = static_cast<int>(std::abs(diff) / dt);

		// 1. Primera vez o salto grande (>= 25% de la órbita): regenerar completo [t - T/2, t + T/2]
		if (m_orbitVAO.vaoId == 0 || static_cast<int>(m_orbitStates.size()) != m_nOrbitStates || steps >= m_nOrbitStates / 4)
		{
			std::vector<CState3D> nuevosEstados = getOrbitStates(m_id, tempsJ2000, m_nOrbitStates);
			if (static_cast<int>(nuevosEstados.size()) >= m_nOrbitStates)
			{
				nuevosEstados.resize(m_nOrbitStates);
				nuevosEstados.push_back(nuevosEstados[0]);

				freeOrbitVAO();
				m_orbitVAO = load_Hermitte_Curve_EBO(static_cast<int>(nuevosEstados.size()), nuevosEstados, m_subSteps);

				nuevosEstados.pop_back();
				m_orbitStates = std::move(nuevosEstados);
				m_headIdx = 0;
				m_lastOrbit = tempsJ2000;
			}
		}
		// 2. Avance hacia el futuro: reemplazar extremo pasado (t - T/2) por nuevo extremo futuro (t + T/2 - dt)
		else if (diff >= dt)
		{
			for (int s = 0; s < steps; ++s)
			{
				double nextCenter = m_lastOrbit + dt;
				double newFutureTime = nextCenter + halfPeriod - dt;

				CState3D st = getCBstate(m_id, props.m_orbitedObject, newFutureTime);
				if (st.x == 0.0 && st.y == 0.0 && st.z == 0.0 &&
					st.vx == 0.0 && st.vy == 0.0 && st.vz == 0.0)
					break;

				mulState(st, KM_TO_AU);
				st.vx *= dt; st.vy *= dt; st.vz *= dt;

				m_lastOrbit = nextCenter;
				int idx = m_headIdx;
				m_orbitStates[idx] = st;
				m_headIdx = (m_headIdx + 1) % m_nOrbitStates;

				int prevIdx = (idx - 1 + m_nOrbitStates) % m_nOrbitStates;
				int nextIdx = (idx + 1) % m_nOrbitStates;

				update_Hermitte_Patch_EBO(m_orbitVAO, prevIdx, m_orbitStates[prevIdx], m_orbitStates[idx], m_subSteps);
				update_Hermitte_Patch_EBO(m_orbitVAO, idx, m_orbitStates[idx], m_orbitStates[nextIdx], m_subSteps);

				if (idx == 0)
				{
					int lastPatch = m_nOrbitStates - 1;
					update_Hermitte_Patch_EBO(m_orbitVAO, lastPatch, m_orbitStates[lastPatch], m_orbitStates[0], m_subSteps);
				}
			}
		}
		// 3. Retroceso hacia el pasado: reemplazar extremo futuro por nuevo extremo pasado (t - T/2)
		else if (diff <= -dt)
		{
			for (int s = 0; s < steps; ++s)
			{
				double prevCenter = m_lastOrbit - dt;
				double newPastTime = prevCenter - halfPeriod;

				CState3D st = getCBstate(m_id, props.m_orbitedObject, newPastTime);
				if (st.x == 0.0 && st.y == 0.0 && st.z == 0.0 &&
					st.vx == 0.0 && st.vy == 0.0 && st.vz == 0.0)
					break;

				mulState(st, KM_TO_AU);
				st.vx *= dt; st.vy *= dt; st.vz *= dt;

				m_lastOrbit = prevCenter;
				m_headIdx = (m_headIdx - 1 + m_nOrbitStates) % m_nOrbitStates;
				int idx = m_headIdx;
				m_orbitStates[idx] = st;

				int prevIdx = (idx - 1 + m_nOrbitStates) % m_nOrbitStates;
				int nextIdx = (idx + 1) % m_nOrbitStates;

				update_Hermitte_Patch_EBO(m_orbitVAO, prevIdx, m_orbitStates[prevIdx], m_orbitStates[idx], m_subSteps);
				update_Hermitte_Patch_EBO(m_orbitVAO, idx, m_orbitStates[idx], m_orbitStates[nextIdx], m_subSteps);

				if (idx == 0)
				{
					int lastPatch = m_nOrbitStates - 1;
					update_Hermitte_Patch_EBO(m_orbitVAO, lastPatch, m_orbitStates[lastPatch], m_orbitStates[0], m_subSteps);
				}
			}
		}
	}

	for (Object* son : m_sons)
		if (son) son->update(tempsJ2000, m_trMatrix);
}

void AnellReal::drawObject(ContextRenderEscenari& ctx, const glm::mat4& matriuPare) // #~#~#~#
{
	if (!m_model) return;
	activarShaderSiCal(ctx, ctx.shaderInstID);

	mat4 matrAux(1.0);
	if (m_heretaRotacio) matrAux = matriuPare;
	else matrAux[3] = matriuPare[3];
	matrAux *= m_posAnell;

	if (m_textureID != 0)
	{
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, m_textureID);
		glUniform1i(glGetUniformLocation(ctx.shaderInstID, "textur"), GL_TRUE);
		glUniform1i(glGetUniformLocation(ctx.shaderInstID, "texture0"), 0);
	}
	
	glUniformMatrix4fv(glGetUniformLocation(ctx.shaderActualID, "modelMatrix"), 1, GL_FALSE, &matrAux[0][0]);

	m_model->draw_TriVAO_OBJ_inst(ctx.shaderActualID);
}

void AnellReal::update(double tempsJ2000, const glm::mat4& matriuPare) // #~#~#~#
{
	m_posAnell = glm::rotate(m_posAnell, (float)glm::radians(m_velRotacio * (tempsJ2000-m_temps0)), glm::vec3(0.0f, 0.0f, 1.0f));
	
	m_temps0 = tempsJ2000;
}

void ModelReal::update(double tempsJ2000, const glm::mat4& matriuPare)
{
	CState3D s = getCBstate(m_id, globalSystemOrigin, tempsJ2000);
	m_teDades = (s.x != 0.0 || s.y != 0.0 || s.z != 0.0);
	mulState(s, KM_TO_AU);
	m_trMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(s.x, s.y, s.z));
	m_mostrarEtiqueta = m_teDades;

	if (m_teDades)
	{
		// Direccio cap a l'objectiu de l'antena (Terra). Es calcula en double: a 160 UA el float perd precisio
		CState3D obj = getCBstate(m_objectiuAntena, globalSystemOrigin, tempsJ2000);
		mulState(obj, KM_TO_AU);
		glm::dvec3 d(obj.x - s.x, obj.y - s.y, obj.z - s.z);
		if (glm::length(d) > 1e-12) m_dirAntena = glm::vec3(glm::normalize(d));

		double diff = tempsJ2000 - m_lastOrbit;
		int steps = static_cast<int>(std::abs(diff) / TRAJ_DT_SEC);
		int N = N_TRAJ_STATES;

		auto esEstadoValido = [](const CState3D& st) -> bool {
			return !(st.x == 0.0 && st.y == 0.0 && st.z == 0.0 &&
				st.vx == 0.0 && st.vy == 0.0 && st.vz == 0.0);
			};

		// 1. Primera vegada o salt gran (>= 25% de la finestra): regenerar complet
		if (m_orbitVAO.vaoId == 0 || static_cast<int>(m_trajStates.size()) != N || steps >= N / 4)
		{
			std::vector<CState3D> traj = getOrbitStates(m_id, tempsJ2000, N);
			int count = static_cast<int>(traj.size());
			if (count >= 2)
			{
				if (count < N)
				{
					CState3D oldest = traj.front();
					oldest.vx = oldest.vy = oldest.vz = 0.0;
					traj.insert(traj.begin(), N - count, oldest);
				}

				// Afegim 1 punt extra nomes perque el VBO/EBO tingui capacitat per a N patches circulars
				traj.push_back(traj.front());

				freeOrbitVAO();
				m_orbitVAO = load_Hermitte_Curve_EBO(static_cast<int>(traj.size()), traj, TRAJ_SUBSTEPS);

				traj.pop_back();
				m_trajStates = std::move(traj);
				m_headIdx = 0;
				m_lastOrbit = tempsJ2000;
			}
		}
		// 2. Avanc cap al futur en finestra lliscant: actualitzar nomes el nou tram final
		else if (diff >= TRAJ_DT_SEC)
		{
			for (int step = 0; step < steps; ++step)
			{
				double nextTime = m_lastOrbit + TRAJ_DT_SEC;
				CState3D stNuevo = getCBstate(m_id, globalSystemOrigin, nextTime);
				if (!esEstadoValido(stNuevo))
					break;

				mulState(stNuevo, KM_TO_AU);
				stNuevo.vx *= TRAJ_DT_SEC;
				stNuevo.vy *= TRAJ_DT_SEC;
				stNuevo.vz *= TRAJ_DT_SEC;

				m_lastOrbit = nextTime;

				int oldTailIdx = (m_headIdx - 1 + N) % N;
				int newTailIdx = m_headIdx;
				m_headIdx = (m_headIdx + 1) % N;

				m_trajStates[newTailIdx] = stNuevo;
				update_Hermitte_Patch_EBO(m_orbitVAO, oldTailIdx, m_trajStates[oldTailIdx], m_trajStates[newTailIdx], TRAJ_SUBSTEPS);
			}
		}
		// 3. Retroces cap al passat en finestra lliscant: actualitzar nomes el nou tram inicial
		else if (diff <= -TRAJ_DT_SEC)
		{
			for (int step = 0; step < steps; ++step)
			{
				double prevTime = m_lastOrbit - TRAJ_DT_SEC;
				double pastEdgeTime = prevTime - TRAJ_SPAN_SEC;

				CState3D stPasado = getCBstate(m_id, globalSystemOrigin, pastEdgeTime);
				if (esEstadoValido(stPasado))
				{
					mulState(stPasado, KM_TO_AU);
					stPasado.vx *= TRAJ_DT_SEC;
					stPasado.vy *= TRAJ_DT_SEC;
					stPasado.vz *= TRAJ_DT_SEC;
				}
				else
				{
					stPasado = m_trajStates[m_headIdx];
					stPasado.vx = stPasado.vy = stPasado.vz = 0.0;
				}

				m_lastOrbit = prevTime;

				int oldHeadIdx = m_headIdx;
				int newHeadIdx = (m_headIdx - 1 + N) % N;
				m_headIdx = newHeadIdx;

				m_trajStates[newHeadIdx] = stPasado;
				update_Hermitte_Patch_EBO(m_orbitVAO, newHeadIdx, m_trajStates[newHeadIdx], m_trajStates[oldHeadIdx], TRAJ_SUBSTEPS);
			}
		}
	}
	else if (m_orbitVAO.vaoId != 0)
	{
		freeOrbitVAO();
		m_trajStates.clear();
	}

	for (Object* son : m_sons)
		if (son) son->update(tempsJ2000, m_trMatrix);
}

void ModelReal::drawObject(ContextRenderEscenari& ctx, const glm::mat4& matriuPare)
{
	if (m_model == nullptr || !m_teDades) return;

	activarShaderSiCal(ctx, ctx.shaderPhongID);
	const CacheUniformsShader* cache = ctx.cacheActual();
	if (!cache) return;

	// 1. DIBUIXAR TRAJECTORIA (ultims 2 anys fins avui, saltant el patch de costura del ring buffer)
	if (ctx.mostrarOrbites && m_orbitVAO.vaoId != 0 && m_orbitVAO.nIndices > 0)
	{
		glm::mat4 matriuOrb = glm::mat4(1.0f);
		matriuOrb[3] = matriuPare[3];

		if (cache->locTextur != -1)            glUniform1i(cache->locTextur, GL_FALSE);
		if (cache->locSwMaterial != -1)        glUniform1i(cache->locSwMaterial, GL_FALSE);
		if (cache->locSwIntensity != -1)       glUniform4i(cache->locSwIntensity, GL_TRUE, GL_FALSE, GL_FALSE, GL_FALSE);
		if (cache->locUseNormalMatrixPV != -1) glUniform1i(cache->locUseNormalMatrixPV, GL_FALSE);
		if (cache->locModelMatrix != -1)       glUniformMatrix4fv(cache->locModelMatrix, 1, GL_FALSE, &matriuOrb[0][0]);

		glBindVertexArray(m_orbitVAO.vaoId);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_orbitVAO.eboId);

		int N = N_TRAJ_STATES;
		int idxPerPatch = m_orbitVAO.nIndices / N;
		int seamPatch = (m_headIdx - 1 + N) % N; // Patch de costura entre el final i l'inici: NO es dibuixa

		// Tram A: patches [0 .. seamPatch - 1]
		if (seamPatch > 0)
		{
			GLsizei countA = seamPatch * idxPerPatch;
			glDrawElements(GL_LINES, countA, GL_UNSIGNED_INT, (void*)0);
		}

		// Tram B: patches [seamPatch + 1 .. N - 1]
		int patchesB = (N - 1) - seamPatch;
		if (patchesB > 0)
		{
			GLsizei countB = patchesB * idxPerPatch;
			size_t offsetBytes = static_cast<size_t>(seamPatch + 1) * idxPerPatch * sizeof(GLuint);
			glDrawElements(GL_LINES, countB, GL_UNSIGNED_INT, reinterpret_cast<void*>(offsetBytes));
		}

		glBindVertexArray(0);
	}

	// 2. ORIENTACIO I MATRIU DE MODEL DE LA NAU
	// L'antena del model apunta a +Y (eix de la parabolica). Construim una base on +Y del model = direccio cap a la Terra,
	// i +Z del model queda el mes amunt possible (eix Z del mon)
	glm::vec3 eixY = m_dirAntena;
	glm::vec3 amunt = (fabs(eixY.z) > 0.99f) ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(0.0f, 0.0f, 1.0f);
	glm::vec3 eixX = glm::normalize(glm::cross(eixY, amunt));
	glm::vec3 eixZ = glm::cross(eixX, eixY);
	glm::mat4 rotAntena(glm::vec4(eixX, 0.0f), glm::vec4(eixY, 0.0f), glm::vec4(eixZ, 0.0f), glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));

	// Ordre: posicio -> orientacio cap a la Terra -> escala -> centrar
	glm::mat4 M = m_trMatrix;
	M = M * rotAntena;
	M = glm::scale(M, glm::vec3(m_escalaModel));
	M = glm::translate(M, -m_centreModel);

	if (cache->locModelMatrix != -1)
		glUniformMatrix4fv(cache->locModelMatrix, 1, GL_FALSE, &M[0][0]);
	if (cache->locUseNormalMatrixPV != -1 && cache->locUNormalMatrixPV != -1) {
		glm::mat3 nPV = glm::mat3(glm::transpose(glm::inverse(ctx.matriuVista * M)));
		glUniform1i(cache->locUseNormalMatrixPV, GL_TRUE);
		glUniformMatrix3fv(cache->locUNormalMatrixPV, 1, GL_FALSE, &nPV[0][0]);
	}

	// Sense emissio (si no, l'OBJ surt blanc) i textura modulada per la llum
	if (cache->locSwIntensity != -1) glUniform4i(cache->locSwIntensity, GL_FALSE, ctx.vistaClara, ctx.sw_mat[2], ctx.sw_mat[3]);
	if (cache->locModulate != -1)    glUniform1i(cache->locModulate, GL_TRUE);

	m_model->draw_TriVAO_OBJ(ctx.shaderPhongID);

	if (cache->locTextur != -1)            glUniform1i(cache->locTextur, GL_FALSE);
	if (cache->locUseNormalMatrixPV != -1) glUniform1i(cache->locUseNormalMatrixPV, GL_FALSE);

	for (Object* o : m_sons)
		if (o) o->drawObject(ctx, m_trMatrix);
}

// creaOrbita: genera un cercle de radi 1 al pla XY com a GL_LINE_LOOP.
// Abans les orbites eren tors 3D de gruix 0.03: vistes de lluny feien menys d'un pixel d'amplada
// i el rasteritzador les dibuixava discontinues. Una linia sempre ocupa com a minim 1 pixel continu,
// i amb el multisampling (MSAA, activat a main.cpp) les seves vores queden suavitzades.
CVAO creaOrbita()
{
	const int nSegments = 512;	// Prou punts perque no es vegin trams rectes ni a l'orbita de Neptu
	std::vector<double> vertices, normals, colors, textures;
	vertices.reserve(nSegments * 3);	normals.reserve(nSegments * 3);
	colors.reserve(nSegments * 4);		textures.reserve(nSegments * 2);

	for (int k = 0; k < nSegments; k++)
	{
		double a = 2.0 * PI * k / nSegments;
		vertices.push_back(cos(a));		vertices.push_back(sin(a));		vertices.push_back(0.0);
		// Normal cap al centre de l'orbita (el Sol): la cara de la linia que "mira" el Sol rep la llum difusa
		normals.push_back(-cos(a));		normals.push_back(-sin(a));		normals.push_back(0.0);
		colors.push_back(0.7);	colors.push_back(0.7);	colors.push_back(0.7);	colors.push_back(1.0);
		textures.push_back(0.0);	textures.push_back(0.0);
	}

	CVAO orbitVAO = load_TRIANGLES_VAO(vertices, normals, colors, textures);	// VAO generic: posicio, color, normal, textura
	orbitVAO.eboId = 0;	// load_TRIANGLES_VAO no crea EBO ni inicialitza aquest camp
	return orbitVAO;
}

void Escenari::creaEscenari(GLuint& shader_programID, GLuint& shaderNormalMapID, GLuint& shaderInstancingID, bool escalaReal)//CANVI_ESCENARIS
{
	if (m_inicialitzat) return;

	glUseProgram(shaderInstancingID);
	glBindAttribLocation(shaderInstancingID, 4, "in_instanceMatrix");
	glUniform1i(glGetUniformLocation(shaderInstancingID, "texture0"), 0);
	glUniform1i(glGetUniformLocation(shaderInstancingID, "textur"), 1);
	GLuint vvv = glGetUniformLocation(shaderInstancingID, "texture0");

	if (shaderNormalMapID != 0) {
		glUseProgram(shaderNormalMapID);
		glUniform1i(glGetUniformLocation(shaderNormalMapID, "texture0"), 0);
		glUniform1i(glGetUniformLocation(shaderNormalMapID, "normalMap"), 1);
		glUniform1i(glGetUniformLocation(shaderNormalMapID, "flag_invert_y"), GL_TRUE);

	}

	glUseProgram(shader_programID);
	glUniform1i(glGetUniformLocation(shader_programID, "texture0"), GLint(0));
	glUniform1i(glGetUniformLocation(shader_programID, "flag_invert_y"), GL_TRUE);

	// Assignacio d'identificadors, categories i ordre determinista als menus
	auto configurarMetadades = [&](CelestialBodyId id, CategoriaObjecte cat, int ordre) {
		Object* obj = obtenirObjecte(id);
		if (obj != nullptr) {
			obj->m_id = id;
			obj->m_categoria = cat;
			obj->m_ordreMenu = ordre;
		}
	};

	// VAOs compartits (creats un sol cop entre escenaris)
	GestorRecursos::AssegurarVAOsEscenari();

	loadCspiceKernels();
	initCBList();

	const double x = 360.0 / 86400; // 360 graus / dies_orbita -> velocitat en graus/dia (1s simulat = 1 dia)
	const double factorRotacio = 1.0 / 86400;
	Object* anellSat = nullptr;
	const double UA_KM = 149597870.7;
	if (escalaReal) {
		m_objectList[CB_SUN] = new EsferaReal("Sol", CB_SUN, getCB_radii(CB_SUN) > 0.0 ? getCB_radii(CB_SUN) : 1.0);
		m_objectList[CB_SUN]->m_sw_mat[0] = true;	// El Sol emet llum propia (si no, surt negre)
		// radios interior y exterior, inclinación y número de rocas, grados/s y escala, grosor y sin rotación del Sol
		Object* cinturo = new AnellReal("Cinturo d'asteroides", (char*)"Assets/rock/rock.obj", (char*)"Assets/rock/rock.png", 2.1 * UA_KM, 3.3 * UA_KM,  0.0, 5000,2.5e-6, 0.002,0.1 * UA_KM, false);         
		m_objectList[CB_MERCURY] = new EsferaReal("Mercuri", CB_MERCURY, getCB_radii(CB_MERCURY) > 0.0 ? getCB_radii(CB_MERCURY) : 1.0);
		m_objectList[CB_VENUS] = new EsferaReal("Venus", CB_VENUS, getCB_radii(CB_VENUS) > 0.0 ? getCB_radii(CB_VENUS) : 1.0);
		m_objectList[CB_EARTH] = new EsferaReal("Terra", CB_EARTH, getCB_radii(CB_EARTH) > 0.0 ? getCB_radii(CB_EARTH) : 1.0);
		m_objectList[CB_MARS] = new EsferaReal("Mart", CB_MARS, getCB_radii(CB_MARS) > 0.0 ? getCB_radii(CB_MARS) : 1.0);
		m_objectList[CB_JUPITER] = new EsferaReal("Júpiter", CB_JUPITER, getCB_radii(CB_JUPITER) > 0.0 ? getCB_radii(CB_JUPITER) : 1.0);
		m_objectList[CB_SATURN] = new EsferaReal("Saturn", CB_SATURN, getCB_radii(CB_SATURN) > 0.0 ? getCB_radii(CB_SATURN) : 1.0);
		anellSat = new AnellReal("Anells de Saturn", (char*)"Assets/rock/rock.obj", (char*)"Assets/rock/rock.png", 66900, 136770, 26.73, 10000, 0.01, 0.0000004); // #~#~#~#
		m_objectList[CB_URANUS] = new EsferaReal("Urà", CB_URANUS, getCB_radii(CB_URANUS) > 0.0 ? getCB_radii(CB_URANUS) : 1.0);
		m_objectList[CB_NEPTUNE] = new EsferaReal("Neptú", CB_NEPTUNE, getCB_radii(CB_NEPTUNE) > 0.0 ? getCB_radii(CB_NEPTUNE) : 1.0);
		m_objectList[CB_PLUTO_BARYCENTER] = new EsferaReal("", CB_PLUTO_BARYCENTER, 0.0); //##something
		m_objectList[CB_PLUTO] = new EsferaReal("Plutó", CB_PLUTO, getCB_radii(CB_PLUTO) > 0.0 ? getCB_radii(CB_PLUTO) : 1.0);
		// --- LLUNES ---
		m_objectList[CB_MOON] = new EsferaReal("Lluna", CB_MOON, getCB_radii(CB_MOON) > 0.0 ? getCB_radii(CB_MOON) : 1.0);
		// Mart
		m_objectList[CB_PHOBOS] = new EsferaReal("Fobos", CB_PHOBOS, getCB_radii(CB_PHOBOS) > 0.0 ? getCB_radii(CB_PHOBOS) : 1.0);
		m_objectList[CB_DEIMOS] = new EsferaReal("Deimos", CB_DEIMOS, getCB_radii(CB_DEIMOS) > 0.0 ? getCB_radii(CB_DEIMOS) : 1.0);
		// Júpiter
		m_objectList[CB_IO] = new EsferaReal("Io", CB_IO, getCB_radii(CB_IO) > 0.0 ? getCB_radii(CB_IO) : 1.0);
		m_objectList[CB_EUROPA] = new EsferaReal("Europa", CB_EUROPA, getCB_radii(CB_EUROPA) > 0.0 ? getCB_radii(CB_EUROPA) : 1.0);
		m_objectList[CB_GANYMEDE] = new EsferaReal("Ganímedes", CB_GANYMEDE, getCB_radii(CB_GANYMEDE) > 0.0 ? getCB_radii(CB_GANYMEDE) : 1.0);
		m_objectList[CB_CALLISTO] = new EsferaReal("Cal·listo", CB_CALLISTO, getCB_radii(CB_CALLISTO) > 0.0 ? getCB_radii(CB_CALLISTO) : 1.0);
		// Saturn
		m_objectList[CB_MIMAS] = new EsferaReal("Mimas", CB_MIMAS, getCB_radii(CB_MIMAS) > 0.0 ? getCB_radii(CB_MIMAS) : 1.0);
		m_objectList[CB_ENCELADUS] = new EsferaReal("Encèlad", CB_ENCELADUS, getCB_radii(CB_ENCELADUS) > 0.0 ? getCB_radii(CB_ENCELADUS) : 1.0);
		m_objectList[CB_TETHYS] = new EsferaReal("Tetis", CB_TETHYS, getCB_radii(CB_TETHYS) > 0.0 ? getCB_radii(CB_TETHYS) : 1.0);
		m_objectList[CB_DIONE] = new EsferaReal("Dione", CB_DIONE, getCB_radii(CB_DIONE) > 0.0 ? getCB_radii(CB_DIONE) : 1.0);
		m_objectList[CB_RHEA] = new EsferaReal("Rea", CB_RHEA, getCB_radii(CB_RHEA) > 0.0 ? getCB_radii(CB_RHEA) : 1.0);
		m_objectList[CB_TITAN] = new EsferaReal("Tità", CB_TITAN, getCB_radii(CB_TITAN) > 0.0 ? getCB_radii(CB_TITAN) : 1.0);
		m_objectList[CB_HYPERION] = new EsferaReal("Hiperió", CB_HYPERION, getCB_radii(CB_HYPERION) > 0.0 ? getCB_radii(CB_HYPERION) : 1.0);
		m_objectList[CB_IAPETUS] = new EsferaReal("Jàpet", CB_IAPETUS, getCB_radii(CB_IAPETUS) > 0.0 ? getCB_radii(CB_IAPETUS) : 1.0);
		// Urà
		m_objectList[CB_ARIEL] = new EsferaReal("Ariel", CB_ARIEL, getCB_radii(CB_ARIEL) > 0.0 ? getCB_radii(CB_ARIEL) : 1.0);
		m_objectList[CB_UMBRIEL] = new EsferaReal("Umbriel", CB_UMBRIEL, getCB_radii(CB_UMBRIEL) > 0.0 ? getCB_radii(CB_UMBRIEL) : 1.0);
		m_objectList[CB_TITANIA] = new EsferaReal("Titània", CB_TITANIA, getCB_radii(CB_TITANIA) > 0.0 ? getCB_radii(CB_TITANIA) : 1.0);
		m_objectList[CB_OBERON] = new EsferaReal("Oberó", CB_OBERON, getCB_radii(CB_OBERON) > 0.0 ? getCB_radii(CB_OBERON) : 1.0);
		m_objectList[CB_MIRANDA] = new EsferaReal("Miranda", CB_MIRANDA, getCB_radii(CB_MIRANDA) > 0.0 ? getCB_radii(CB_MIRANDA) : 1.0);
		// Neptú
		m_objectList[CB_TRITON] = new EsferaReal("Tritó", CB_TRITON, getCB_radii(CB_TRITON) > 0.0 ? getCB_radii(CB_TRITON) : 1.0);
		// Plutó
		m_objectList[CB_CHARON] = new EsferaReal("Caront", CB_CHARON, getCB_radii(CB_CHARON) > 0.0 ? getCB_radii(CB_CHARON) : 1.0);

		m_objectList[CB_SOLAR_SYSTEM_BARYCENTER] = new EsferaReal("", CB_SOLAR_SYSTEM_BARYCENTER, 0.0); //##something
		m_objectList[CB_SOLAR_SYSTEM_BARYCENTER]->addSon(m_objectList[CB_SUN]);
		configurarMetadades(CB_SOLAR_SYSTEM_BARYCENTER, CategoriaObjecte::ESTRELLA, 1);

		// Jerarquia
		m_objectList[CB_SUN]->addSon(m_objectList[CB_MERCURY]);
		m_objectList[CB_SUN]->addSon(m_objectList[CB_VENUS]);
		m_objectList[CB_SUN]->addSon(m_objectList[CB_EARTH]);
		m_objectList[CB_SUN]->addSon(m_objectList[CB_MARS]);
		m_objectList[CB_SUN]->addSon(cinturo);
		m_objectList[CB_SUN]->addSon(m_objectList[CB_JUPITER]);
		m_objectList[CB_SUN]->addSon(m_objectList[CB_SATURN]);
		m_objectList[CB_SUN]->addSon(m_objectList[CB_URANUS]);
		m_objectList[CB_SUN]->addSon(m_objectList[CB_NEPTUNE]);
		m_objectList[CB_SUN]->addSon(m_objectList[CB_PLUTO_BARYCENTER]);

		m_objectList[CB_EARTH]->addSon(m_objectList[CB_MOON]);

		m_objectList[CB_MARS]->addSon(m_objectList[CB_PHOBOS]);
		m_objectList[CB_MARS]->addSon(m_objectList[CB_DEIMOS]);

		m_objectList[CB_JUPITER]->addSon(m_objectList[CB_IO]);
		m_objectList[CB_JUPITER]->addSon(m_objectList[CB_EUROPA]);
		m_objectList[CB_JUPITER]->addSon(m_objectList[CB_GANYMEDE]);
		m_objectList[CB_JUPITER]->addSon(m_objectList[CB_CALLISTO]);

		m_objectList[CB_SATURN]->addSon(anellSat);
		m_objectList[CB_SATURN]->addSon(m_objectList[CB_MIMAS]);
		m_objectList[CB_SATURN]->addSon(m_objectList[CB_ENCELADUS]);
		m_objectList[CB_SATURN]->addSon(m_objectList[CB_TETHYS]);
		m_objectList[CB_SATURN]->addSon(m_objectList[CB_DIONE]);
		m_objectList[CB_SATURN]->addSon(m_objectList[CB_RHEA]);
		m_objectList[CB_SATURN]->addSon(m_objectList[CB_TITAN]);
		m_objectList[CB_SATURN]->addSon(m_objectList[CB_HYPERION]);
		m_objectList[CB_SATURN]->addSon(m_objectList[CB_IAPETUS]);

		m_objectList[CB_URANUS]->addSon(m_objectList[CB_ARIEL]);
		m_objectList[CB_URANUS]->addSon(m_objectList[CB_UMBRIEL]);
		m_objectList[CB_URANUS]->addSon(m_objectList[CB_TITANIA]);
		m_objectList[CB_URANUS]->addSon(m_objectList[CB_OBERON]);
		m_objectList[CB_URANUS]->addSon(m_objectList[CB_MIRANDA]);

		m_objectList[CB_NEPTUNE]->addSon(m_objectList[CB_TRITON]);

		m_objectList[CB_PLUTO_BARYCENTER]->addSon(m_objectList[CB_PLUTO]);
		m_objectList[CB_PLUTO_BARYCENTER]->addSon(m_objectList[CB_CHARON]);
	}
	else
	{
		m_objectList[CB_SUN] = new EsferaInt("Sol", 16.0, 0.0, 0.00, 0.0, 0.0, 14.184 * factorRotacio, 0.00, 0.00); m_objectList[CB_SUN]->m_sw_mat[0] = true;
		m_objectList[CB_SUN]->m_sw_mat[0] = true;	// El Sol emet llum propia (si no, surt negre)
		m_objectList[CB_MERCURY] = new EsferaInt("Mercuri", 2.0, 27.0, 252.25, x / 87.97, 0.0, 6.136 * factorRotacio, 0.03, 7.00);
		m_objectList[CB_VENUS] = new EsferaInt("Venus", 3.5, 40.0, 181.98, x / 224.70, 0.0, 1.481 * factorRotacio, 177.36, 3.39);
		m_objectList[CB_EARTH] = new EsferaInt("Terra", 3.7, 55.0, 100.46, x / 365.256, 100.46, 361.015 * factorRotacio, -23.44, 0.00);
		m_objectList[CB_MARS] = new EsferaInt("Mart", 2.8, 70.0, 355.45, x / 686.98, 0.0, 351.220 * factorRotacio, 25.19, 1.85);
		m_objectList[CB_JUPITER] = new EsferaInt("Júpiter", 9.0, 105.0, 34.40, x / 4332.59, 0.0, 871.249 * factorRotacio, 3.13, 1.30);
		m_objectList[CB_SATURN] = new EsferaInt("Saturn", 7.5, 140.0, 49.94, x / 10759.2, 0.0, 818.182 * factorRotacio, -26.73, 2.49);
		m_objectList[CB_URANUS] = new EsferaInt("Urà", 5.5, 175.0, 313.23, x / 30688.5, 0.0, 501.393 * factorRotacio, 97.77, 0.77);
		m_objectList[CB_NEPTUNE] = new EsferaInt("Neptú", 5.3, 210.0, 304.88, x / 60195.0, 0.0, 545.455 * factorRotacio, 28.32, 1.77);
		m_objectList[CB_MOON] = new EsferaInt("Lluna", 1.0, 7.0, 218.32, x / 27.322, 128.32, x / 27.322, 6.68, 5.14);
		anellSat = new AnellInt("Anells de Saturn", 9.0, 17.5, -26.73);

		// Build scene graph hierarchy
		m_objectList[CB_SUN]->addSon(m_objectList[CB_MERCURY]);
		m_objectList[CB_SUN]->addSon(m_objectList[CB_VENUS]);
		m_objectList[CB_SUN]->addSon(m_objectList[CB_EARTH]);
		m_objectList[CB_SUN]->addSon(m_objectList[CB_MARS]);
		m_objectList[CB_SUN]->addSon(m_objectList[CB_JUPITER]);
		m_objectList[CB_SUN]->addSon(m_objectList[CB_SATURN]);
		m_objectList[CB_SUN]->addSon(m_objectList[CB_URANUS]);
		m_objectList[CB_SUN]->addSon(m_objectList[CB_NEPTUNE]);

		m_objectList[CB_EARTH]->addSon(m_objectList[CB_MOON]);
		m_objectList[CB_SATURN]->addSon(anellSat);
	}

	if (escalaReal){
	// Voyager 1 i 2 (mateix model; posicio real amb SPICE, només en realista)
	const glm::vec3 centreVoyager(0.0f, 3.48f, 4.25f);
	const float escalaVoyager = 1e-6f;	// Ajustar a ull
	m_objectList[CB_VOYAGER1] = new ModelReal("Voyager 1", CB_VOYAGER1, "textures/sondes/voyager/voyager.obj", centreVoyager, escalaVoyager);
	m_objectList[CB_VOYAGER2] = new ModelReal("Voyager 2", CB_VOYAGER2, "textures/sondes/voyager/voyager.obj", centreVoyager, escalaVoyager);

	}

	configurarMetadades(CB_SUN,     CategoriaObjecte::ESTRELLA,         0);
	configurarMetadades(CB_MERCURY, CategoriaObjecte::PLANETA,          10);
	configurarMetadades(CB_VENUS,   CategoriaObjecte::PLANETA,          20);
	configurarMetadades(CB_EARTH,   CategoriaObjecte::PLANETA,          30);
	configurarMetadades(CB_MOON,    CategoriaObjecte::SATELLIT_NATURAL, 31);
	configurarMetadades(CB_MARS,    CategoriaObjecte::PLANETA,          40);
	configurarMetadades(CB_JUPITER, CategoriaObjecte::PLANETA,          50);
	configurarMetadades(CB_SATURN,  CategoriaObjecte::PLANETA,          60);
	configurarMetadades(CB_URANUS,  CategoriaObjecte::PLANETA,          70);
	configurarMetadades(CB_NEPTUNE, CategoriaObjecte::PLANETA,          80);
	configurarMetadades(CB_VOYAGER1, CategoriaObjecte::ASTRE_ARTIFICIAL, 100);
	configurarMetadades(CB_VOYAGER2, CategoriaObjecte::ASTRE_ARTIFICIAL, 101);
	if (escalaReal)
	{
		// Plutó (90)
		configurarMetadades(CB_PLUTO_BARYCENTER, CategoriaObjecte::PLANETA, 90);
		configurarMetadades(CB_PLUTO, CategoriaObjecte::PLANETA, 91);

		// Mart (40)
		configurarMetadades(CB_PHOBOS, CategoriaObjecte::SATELLIT_NATURAL, 41);
		configurarMetadades(CB_DEIMOS, CategoriaObjecte::SATELLIT_NATURAL, 42);

		// Júpiter (50)
		configurarMetadades(CB_IO, CategoriaObjecte::SATELLIT_NATURAL, 51);
		configurarMetadades(CB_EUROPA, CategoriaObjecte::SATELLIT_NATURAL, 52);
		configurarMetadades(CB_GANYMEDE, CategoriaObjecte::SATELLIT_NATURAL, 53);
		configurarMetadades(CB_CALLISTO, CategoriaObjecte::SATELLIT_NATURAL, 54);

		// Saturn (60)
		configurarMetadades(CB_MIMAS, CategoriaObjecte::SATELLIT_NATURAL, 61);
		configurarMetadades(CB_ENCELADUS, CategoriaObjecte::SATELLIT_NATURAL, 62);
		configurarMetadades(CB_TETHYS, CategoriaObjecte::SATELLIT_NATURAL, 63);
		configurarMetadades(CB_DIONE, CategoriaObjecte::SATELLIT_NATURAL, 64);
		configurarMetadades(CB_RHEA, CategoriaObjecte::SATELLIT_NATURAL, 65);
		configurarMetadades(CB_TITAN, CategoriaObjecte::SATELLIT_NATURAL, 66);
		configurarMetadades(CB_HYPERION, CategoriaObjecte::SATELLIT_NATURAL, 67);
		configurarMetadades(CB_IAPETUS, CategoriaObjecte::SATELLIT_NATURAL, 68);

		// Urà (70)
		configurarMetadades(CB_MIRANDA, CategoriaObjecte::SATELLIT_NATURAL, 71);
		configurarMetadades(CB_ARIEL, CategoriaObjecte::SATELLIT_NATURAL, 72);
		configurarMetadades(CB_UMBRIEL, CategoriaObjecte::SATELLIT_NATURAL, 73);
		configurarMetadades(CB_TITANIA, CategoriaObjecte::SATELLIT_NATURAL, 74);
		configurarMetadades(CB_OBERON, CategoriaObjecte::SATELLIT_NATURAL, 75);

		// Neptú (80)
		configurarMetadades(CB_TRITON, CategoriaObjecte::SATELLIT_NATURAL, 81);

		// Plutó (90)
		configurarMetadades(CB_CHARON, CategoriaObjecte::SATELLIT_NATURAL, 92);
	}

	// Càrrega de textures difuses compartides via GestorRecursos (zero duplicacio en VRAM entre escenaris)
	m_objectList[CB_SUN]->m_textureID     = GestorRecursos::ObtenirTextura2D("textures/sun/2k_sun.jpg");
	m_objectList[CB_MERCURY]->m_textureID = GestorRecursos::ObtenirTextura2D("textures/planet/Mercury/2k_mercury.jpg");
	m_objectList[CB_VENUS]->m_textureID   = GestorRecursos::ObtenirTextura2D("textures/planet/Venus/2k_venus_surface.jpg");
	m_objectList[CB_EARTH]->m_textureID   = GestorRecursos::ObtenirTextura2D("textures/planet/Earth/earth2048.bmp");
	m_objectList[CB_MARS]->m_textureID    = GestorRecursos::ObtenirTextura2D("textures/planet/Mars/2k_mars.jpg");
	m_objectList[CB_JUPITER]->m_textureID = GestorRecursos::ObtenirTextura2D("textures/planet/Jupiter/2k_jupiter.jpg");
	m_objectList[CB_SATURN]->m_textureID  = GestorRecursos::ObtenirTextura2D("textures/planet/Saturn/2k_saturn.jpg");
	m_objectList[CB_URANUS]->m_textureID  = GestorRecursos::ObtenirTextura2D("textures/planet/Uranus/2k_uranus.jpg");
	m_objectList[CB_NEPTUNE]->m_textureID = GestorRecursos::ObtenirTextura2D("textures/planet/Neptune/2k_neptune.jpg");
	m_objectList[CB_MOON]->m_textureID    = GestorRecursos::ObtenirTextura2D("textures/planet/Moon/2k_moon.jpg");
	if (escalaReal) {
		anellSat->m_textureID = GestorRecursos::ObtenirTextura2D("Assets/rock/rock.png");
	}
	else
		anellSat->m_textureID = GestorRecursos::ObtenirTextura2D("textures/planet/Saturn/2k_saturn_ring_alpha.png");

	// Càrrega de mapes normals compartits (i textura plana 1x1 unica per defecte)
	GLuint normalDefecte = GestorRecursos::ObtenirNormalMapPerDefecte();
	m_objectList[CB_SUN]->m_normalMapID     = normalDefecte;
	m_objectList[CB_MERCURY]->m_normalMapID = GestorRecursos::ObtenirTextura2D("textures/planet/NormalTextures/NormalMapMercury.png");
	m_objectList[CB_VENUS]->m_normalMapID   = GestorRecursos::ObtenirTextura2D("textures/planet/NormalTextures/NormalMapVenus.png");
	m_objectList[CB_EARTH]->m_normalMapID   = GestorRecursos::ObtenirTextura2D("textures/planet/NormalTextures/NormalMapEarth.png");
	m_objectList[CB_MARS]->m_normalMapID    = GestorRecursos::ObtenirTextura2D("textures/planet/NormalTextures/NormalMapMars.png");
	m_objectList[CB_JUPITER]->m_normalMapID = GestorRecursos::ObtenirTextura2D("textures/planet/NormalTextures/NormalMapJupiter.png");
	m_objectList[CB_SATURN]->m_normalMapID  = GestorRecursos::ObtenirTextura2D("textures/planet/NormalTextures/NormalMapSaturn.png");
	m_objectList[CB_URANUS]->m_normalMapID  = normalDefecte;
	m_objectList[CB_NEPTUNE]->m_normalMapID = GestorRecursos::ObtenirTextura2D("textures/planet/NormalTextures/NormalMapNeptune.png");
	m_objectList[CB_MOON]->m_normalMapID = GestorRecursos::ObtenirTextura2D("textures/planet/NormalTextures/NormalMapMoon.png");
	anellSat->m_normalMapID                 = normalDefecte;

	// Textures dels cossos que només existeixen a l'escena a escala real
	if (escalaReal)
	{
		// Plutó
		m_objectList[CB_PLUTO]->m_textureID     = GestorRecursos::ObtenirTextura2D("textures/planet/Pluto/2k_pluto_color_mapmosaic.jpg");
		m_objectList[CB_CHARON]->m_textureID    = GestorRecursos::ObtenirTextura2D("textures/planet/Charon/2k_charon_newhorizons_global_mosaic_300m_jul2017_8bit.jpg");
		// Mart
		m_objectList[CB_PHOBOS]->m_textureID    = GestorRecursos::ObtenirTextura2D("textures/planet/Phobos/2k_phobos.jpg");
		m_objectList[CB_DEIMOS]->m_textureID    = GestorRecursos::ObtenirTextura2D("textures/planet/Deimos/deimos.jpg");
		// Júpiter
		m_objectList[CB_IO]->m_textureID        = GestorRecursos::ObtenirTextura2D("textures/planet/Io/2k_io.jpg");
		m_objectList[CB_EUROPA]->m_textureID    = GestorRecursos::ObtenirTextura2D("textures/planet/Europa/2k_europa_voyager_galileossi_global_mosaic_500m.jpg");
		m_objectList[CB_GANYMEDE]->m_textureID  = GestorRecursos::ObtenirTextura2D("textures/planet/Ganymede/2k_gany_simp_2km.jpg");
		m_objectList[CB_CALLISTO]->m_textureID  = GestorRecursos::ObtenirTextura2D("textures/planet/Callisto/2k_callisto_voyager_galileossi_global_mosaic_1km.jpg");
		// Saturn
		m_objectList[CB_MIMAS]->m_textureID     = GestorRecursos::ObtenirTextura2D("textures/planet/Mimas/2k_mimas.jpg");
		m_objectList[CB_ENCELADUS]->m_textureID = GestorRecursos::ObtenirTextura2D("textures/planet/Enceladus/2k_enceladus.jpg");
		m_objectList[CB_TETHYS]->m_textureID    = GestorRecursos::ObtenirTextura2D("textures/planet/Tethys/2k_tethys.jpg");
		m_objectList[CB_DIONE]->m_textureID     = GestorRecursos::ObtenirTextura2D("textures/planet/Dione/2k_dione.jpg");
		m_objectList[CB_RHEA]->m_textureID      = GestorRecursos::ObtenirTextura2D("textures/planet/Rhea/2k_rhea.jpg");
		m_objectList[CB_TITAN]->m_textureID     = GestorRecursos::ObtenirTextura2D("textures/planet/Titan/2k_titan_iss_p19658_mosaic_global_4km.jpg");
		m_objectList[CB_HYPERION]->m_textureID  = GestorRecursos::ObtenirTextura2D("textures/planet/Hyperion/hyperion.jpg");
		m_objectList[CB_IAPETUS]->m_textureID   = GestorRecursos::ObtenirTextura2D("textures/planet/Iapetus/2k_iapetus.jpg");
		// Urà
		m_objectList[CB_ARIEL]->m_textureID     = GestorRecursos::ObtenirTextura2D("textures/planet/Ariel/ariel.jpg");
		m_objectList[CB_UMBRIEL]->m_textureID   = GestorRecursos::ObtenirTextura2D("textures/planet/Umbriel/umbriel.jpg");
		m_objectList[CB_TITANIA]->m_textureID   = GestorRecursos::ObtenirTextura2D("textures/planet/Titania/titania.jpg");
		m_objectList[CB_OBERON]->m_textureID    = GestorRecursos::ObtenirTextura2D("textures/planet/Oberon/oberon.jpg");
		m_objectList[CB_MIRANDA]->m_textureID   = GestorRecursos::ObtenirTextura2D("textures/planet/Miranda/miranda.jpg");
		// Neptú
		m_objectList[CB_TRITON]->m_textureID    = GestorRecursos::ObtenirTextura2D("textures/planet/Triton/2k_triton.jpg");
	}
	
	glBindTexture(GL_TEXTURE_2D, 0);
	m_inicialitzat = true;
}

// dibuixaEscenari: renderitza orbites (si mostrarOrbites es true des del menu Visualitzacio),
// anells de Saturn i cossos celestes amb Phong i normal mapping sense consultes glGetUniform* per frame.
void Escenari::dibuixaEscenari(GLuint sh_programID, GLuint shaderNormalMapID, GLuint instancing_programID, glm::mat4 MatriuVista, glm::mat4 MatriuTG, bool sw_mat[5], bool mostrarOrbites, const ParametresIluminacioEscenari* ilum)
{
	static CacheUniformsShader s_cachePhong;
	static CacheUniformsShader s_cacheNormalMap;
	s_cachePhong.ActualitzarSiCal(sh_programID);
	if (shaderNormalMapID != 0) {
		s_cacheNormalMap.ActualitzarSiCal(shaderNormalMapID);
	}

	// Preparamos el shader estandard (Phong) amb cache d'uniforms
	glUseProgram(sh_programID);
	if (s_cachePhong.locTextur != -1)     glUniform1i(s_cachePhong.locTextur, GL_TRUE);
	if (s_cachePhong.locModulate != -1)   glUniform1i(s_cachePhong.locModulate, GL_TRUE);
	if (s_cachePhong.locFlagInvertY != -1) glUniform1i(s_cachePhong.locFlagInvertY, GL_TRUE);
	aplicarMaterialCache(s_cachePhong, sw_mat);

	// Preparamos el shader de normal mapping una sola vegada des de CPU (zero glGetUniform*)
	GLuint shaderInicialActiu = sh_programID;
	if (shaderNormalMapID != 0)
	{
		glUseProgram(shaderNormalMapID);
		if (ilum != nullptr) {
			SincronitzarShaderNormalMap(s_cacheNormalMap, MatriuVista, *ilum);
		}
		if (s_cacheNormalMap.locTextur != -1)     glUniform1i(s_cacheNormalMap.locTextur, GL_TRUE);
		if (s_cacheNormalMap.locModulate != -1)   glUniform1i(s_cacheNormalMap.locModulate, GL_TRUE);
		if (s_cacheNormalMap.locFlagInvertY != -1) glUniform1i(s_cacheNormalMap.locFlagInvertY, GL_TRUE);
		aplicarMaterialCache(s_cacheNormalMap, sw_mat);
		shaderInicialActiu = shaderNormalMapID;
	}

	ContextRenderEscenari ctx;
	ctx.shaderPhongID = sh_programID;
	ctx.shaderNormalMapID = shaderNormalMapID;
	ctx.shaderInstID = instancing_programID;
	ctx.shaderActualID = shaderInicialActiu;
	ctx.mostrarOrbites = mostrarOrbites;
	ctx.iluminacioSolar = sw_mat[0];
	ctx.vistaClara = sw_mat[1];
	for (int k = 0; k < 5; ++k) ctx.sw_mat[k] = sw_mat[k];
	ctx.matriuVista = MatriuVista;
	ctx.cachePhong = &s_cachePhong;
	ctx.cacheNormalMap = &s_cacheNormalMap;

	// Recorregut recursiu des dels nodes arrel del graf d'escena
	for (auto& p : m_objectList)
	{
		Object* obj = p.second;
		if (!obj) continue;
		if (obj->m_parent == nullptr)
			obj->drawObject(ctx, MatriuTG);
	}

	// Restaurar estat de textures i tornar al shader Phong principal
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, 0);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, 0);

	activarShaderSiCal(ctx, sh_programID);
	if (s_cachePhong.locSwIntensity != -1)
		glUniform4i(s_cachePhong.locSwIntensity, sw_mat[0], sw_mat[1], sw_mat[2], sw_mat[3]);
	if (s_cachePhong.locSwMaterial != -1)
		glUniform1i(s_cachePhong.locSwMaterial, sw_mat[4]);
	if (s_cachePhong.locTextur != -1)
		glUniform1i(s_cachePhong.locTextur, GL_FALSE);
}

// updateVariables: avanca les orbites i rotacions dels cossos segons els controls de la UI:
// - enPausa: atura completament el moviment quan l'usuari prem Pausa o Espai (tret de forcarActualitzacio).
// - direccioTemps: +1 (endavant) o -1 (rebobinar) des del panell temporal / Backspace.
// - escalaReal + factorVelocitat: ajusta el pas orbital segons el timelapse actiu en mode ESCALA_REAL.
void Escenari::updateVariables(double t, double dt, bool enPausa, int direccioTemps, bool escalaReal, double factorVelocitat, bool forcarActualitzacio)
{
	(void)dt;
	(void)direccioTemps;
	(void)escalaReal;
	(void)factorVelocitat;

	if (m_objectList.empty() || (enPausa && !forcarActualitzacio)) return;

	for (auto& p : m_objectList)
	{
		if (p.second && p.second->m_parent == nullptr)
			p.second->update(t, glm::mat4(1.0f));
	}
}

std::vector<const Object*> Escenari::obtenirObjectesEnfocables() const
{
	std::vector<const Object*> resultat;
	resultat.reserve(m_objectList.size());
	for (const auto& p : m_objectList)
	{
		const Object* obj = p.second;
		if (obj != nullptr && obj->m_enfocable)
			resultat.push_back(obj);
	}
	std::sort(resultat.begin(), resultat.end(), [](const Object* a, const Object* b) {
		if (a->m_ordreMenu != b->m_ordreMenu)
			return a->m_ordreMenu < b->m_ordreMenu;
		return a->m_nom < b->m_nom;
	});
	return resultat;
}
