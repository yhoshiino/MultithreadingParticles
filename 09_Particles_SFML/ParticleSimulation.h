#pragma once

#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "../Common/SfmlHud.h"
#include "../Common/UniformGrid.h"
#include "ContactStats.h"
#include "ParticleTypes.h"

using namespace std;

/*
* ============================================================
* SUJET 1 - PARTICULES : LA SIMULATION (MONO-THREAD)
* ============================================================
*
* Des dizaines de milliers de particules tombent dans une boîte et se poussent les unes les autres.
* Deux matériaux : le SABLE, et la GLU (le premier quart des particules créées), dont les grains s'attirent à distance.
* Le code est propre, mais tout tourne sur UN thread : ça rame.
* Votre travail : le rendre multithread (pool de threads, tâches), sans changer le résultat.
*
* Une frame = 8 sous-pas. Chaque sous-pas :
*   1. Integration : la gravité, la turbulence et la souris déplacent chaque particule (intégration de Verlet)
*   2. Grille      : on range les particules dans une grille, pour ne tester que les voisines
*   3. Collisions  : deux particules qui se chevauchent sont écartées, puis on les garde dans la boîte
*   4. Cohesion    : les grains de glu proches s'attirent
* Le dessin est fait par ParticleRenderer.
*/
class ParticleSimulation
{
public:
	ParticleSimulation(const SimulationSettings& _settings, const unsigned int _seed);

	void Reset(const int _count);
	void AddParticles(const int _count);

	/* Le mode et le nombre de threads choisis au clavier. À VOUS de vous en servir */
	void SetThreading(const bool _multithreaded, const int _threadCount);
	string GetModeLabel() const;

	void Step(const float _deltaTime, const MouseInput& _mouse, FrameProfile& _profile);

	const vector<Particle>& GetParticles() const
	{
		return particles;
	}

	const SimulationSettings& GetSettings() const
	{
		return settings;
	}

	float GetLastSubDeltaTime() const
	{
		return lastSubDeltaTime;
	}

	string GetStatsLine() const
	{
		return stats.GetLine();
	}

	int GetCount() const
	{
		return static_cast<int>(particles.size());
	}

	uint64_t GetChecksum() const; // Empreinte des particules : deux simulations identiques ont la même

private:
	void Integrate(const float _subDeltaTime, const MouseInput& _mouse);
	void BuildGrid();
	void SolveCollisions();
	void ApplyCohesion();
	void KeepInWorld(Particle& _particle) const;

	SimulationSettings settings;
	unsigned int seed;
	mt19937 random;
	normal_distribution<float> turbulenceNoise{ 0.0f, 1.0f };
	vector<Particle> particles;
	float lastSubDeltaTime = 1.0f / 480.0f;
	ContactStats stats;
	UniformGrid grid; // Taille de cellule = diamètre : deux particules en contact sont dans des cellules voisines

	bool multithreaded = false;
	int threadCount = 1;
};
