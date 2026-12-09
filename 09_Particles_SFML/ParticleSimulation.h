#pragma once

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "../Common/SfmlHud.h"
#include "ContactStats.h"
#include "ParticleGrid.h"
#include "ParticleTypes.h"
#include "ThreadPool.h"

using namespace std;

/*
* ============================================================
* SUJET 1 - PARTICULES : LA SIMULATION (MONO ET MULTI-THREAD)
* ============================================================
*
* Une frame = 8 sous-pas. Chaque sous-pas :
*   1. Integration : la gravité, la turbulence et la souris déplacent chaque particule (intégration de Verlet)
*   2. Grille      : on range les particules dans une grille, pour ne tester que les voisines
*   3. Collisions  : deux particules qui se chevauchent sont écartées, puis on les garde dans la boîte
*   4. Cohesion    : les grains de glu proches s'attirent
*
* Multithreading : chaque étape est découpée en blocs de particules répartis sur le pool de threads.
* Règle d'or : PENDANT une étape, chaque particule n'est écrite que par UN SEUL thread (celui qui la traite),
* et ce qu'elle lit est figé (copie de départ). Pas de verrou, pas d'atomique dans les boucles chaudes,
* et le résultat ne dépend ni du nombre de threads ni de l'ordonnancement.
* Le mode mono exécute exactement le même code avec un seul participant.
*/
class ParticleSimulation
{
public:
	ParticleSimulation(const SimulationSettings& _settings, const unsigned int _seed);

	void Reset(const int _count);
	void AddParticles(const int _count);

	void SetThreading(const bool _multithreaded, const int _threadCount);
	string GetModeLabel() const;

	void Step(const float _deltaTime, const MouseInput& _mouse, FrameProfile& _profile);

	/*
	* Découpe [0, _count) en blocs de _chunkSize et les distribue dynamiquement aux threads (le premier libre prend le
	* bloc suivant : les zones denses ne déséquilibrent pas les threads). _body(début, fin, participant).
	* Sans multithread, tout s'exécute sur le thread appelant.
	*/
	template <typename Body>
	void ParallelFor(const int _count, const int _chunkSize, const Body& _body) const
	{
		if (_count <= 0)
		{
			return;
		}
		if (participantCount <= 1 || _count <= _chunkSize)
		{
			_body(0, _count, 0);
			return;
		}

		const int _chunkCount = (_count + _chunkSize - 1) / _chunkSize;
		atomic<int> _next(0);
		const auto _worker = [&](const int _participant)
			{
				for (;;)
				{
					const int _chunk = _next.fetch_add(1, memory_order_relaxed);
					if (_chunk >= _chunkCount)
					{
						break;
					}
					const int _begin = _chunk * _chunkSize;
					_body(_begin, min(_begin + _chunkSize, _count), _participant);
				}
			};
		pool.Run(_worker);
	}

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
	sf::Vector2f KeepInWorld(const sf::Vector2f& _position) const;

	SimulationSettings settings;
	unsigned int seed;
	mt19937 random; // Uniquement pour AddParticles (thread principal) : la turbulence a son propre bruit sans état
	uint64_t stepCounter = 0; // Numéro du sous-pas : sert de clé au bruit de turbulence
	vector<Particle> particles;
	vector<sf::Vector2f> scratch; // Positions après collisions (copie de travail, lue par la cohésion)
	float lastSubDeltaTime = 1.0f / 480.0f;
	ContactStats stats;
	vector<ContactStats> threadStats; // Une copie par participant
	ParticleGrid grid; // Taille de cellule = diamètre : deux particules en contact sont dans des cellules voisines

	bool multithreaded = false;
	int threadCount = 1;
	int participantCount = 1;
	mutable ThreadPool pool;
};