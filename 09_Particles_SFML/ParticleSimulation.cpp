#include "ParticleSimulation.h"

#include <algorithm>
#include <cmath>

namespace
{
	/* Bruit de turbulence SANS ÉTAT : la valeur ne dépend que de (graine, sous-pas, indice de particule). */
	uint64_t SplitMix64(uint64_t _x)
	{
		_x += 0x9E3779B97F4A7C15ull;
		_x = (_x ^ (_x >> 30)) * 0xBF58476D1CE4E5B9ull;
		_x = (_x ^ (_x >> 27)) * 0x94D049BB133111EBull;
		return _x ^ (_x >> 31);
	}

	/* Deux valeurs gaussiennes (moyenne 0, écart-type 1) par Box-Muller à partir d'un seul hash */
	void GaussianPair(const uint64_t _key, float& _first, float& _second)
	{
		const uint64_t _hash = SplitMix64(_key);
		const float _u1 = static_cast<float>((_hash >> 40) + 1) * (1.0f / 16777216.0f); // ]0, 1]
		const float _u2 = static_cast<float>(_hash & 0xFFFFFF) * (1.0f / 16777216.0f);  // [0, 1[
		const float _radius = sqrt(-2.0f * log(_u1));
		const float _angle = 6.2831853f * _u2;
		_first = _radius * cos(_angle);
		_second = _radius * sin(_angle);
	}
}

ParticleSimulation::ParticleSimulation(const SimulationSettings& _settings, const unsigned int _seed)
	: settings(_settings), seed(_seed), random(_seed), stats(_settings.radius)
{
	grid.Configure(settings.worldWidth, settings.worldHeight, settings.radius * 2.0f);
	threadStats.assign(1, ContactStats(settings.radius));
}

void ParticleSimulation::Reset(const int _count)
{
	random.seed(seed); // Même graine = même scène : indispensable pour comparer mono et multi
	stepCounter = 0;
	particles.clear();
	AddParticles(_count);
}

void ParticleSimulation::AddParticles(const int _count)
{
	/*
	* Les nouvelles particules apparaissent en haut, rangées en lignes SANS se chevaucher :
	* deux particules créées l'une sur l'autre se repousseraient violemment et tout exploserait.
	* Les premières lignes créées sont de la glu, le reste du sable.
	*/
	const float _spacing = settings.radius * 2.0f + 0.5f;
	const int _columns = static_cast<int>((settings.worldWidth - settings.radius * 2.0f) / _spacing);
	const int _rows = static_cast<int>(settings.worldHeight / _spacing);
	const int _gooCount = static_cast<int>(_count * settings.gooFraction);
	uniform_real_distribution<float> _jitter(-0.2f, 0.2f);
	uniform_real_distribution<float> _speed(-0.5f, 0.5f);

	particles.reserve(particles.size() + _count);
	for (int _index = 0; _index < _count; ++_index)
	{
		const int _column = _index % _columns;
		const int _row = (_index / _columns) % _rows;
		Particle _particle;
		_particle.position = { settings.radius + 0.5f + _column * _spacing + _jitter(random), settings.radius + 0.5f + _row * _spacing + _jitter(random) };
		_particle.previousPosition = _particle.position - sf::Vector2f(_speed(random), _speed(random));
		_particle.material = _index < _gooCount ? Material::Goo : Material::Sand;
		particles.push_back(_particle);
	}
}

void ParticleSimulation::SetThreading(const bool _multithreaded, const int _threadCount)
{
	multithreaded = _multithreaded;
	threadCount = _threadCount;
	participantCount = multithreaded ? clamp(threadCount, 1, 256) : 1;
	pool.SetWorkerCount(participantCount - 1); // Mono : aucun worker, rien ne tourne en arrière-plan
	threadStats.assign(participantCount, ContactStats(settings.radius));
}

string ParticleSimulation::GetModeLabel() const
{
	if (!multithreaded)
	{
		return "Mono";
	}
	return "Multi, " + to_string(participantCount) + " threads";
}

void ParticleSimulation::Step(const float _deltaTime, const MouseInput& _mouse, FrameProfile& _profile)
{
	const float _subDeltaTime = _deltaTime / settings.substeps;
	lastSubDeltaTime = _subDeltaTime;
	stats.Reset();

	for (int _substep = 0; _substep < settings.substeps; ++_substep)
	{
		++stepCounter;
		{
			StageScope _scope(_profile, "Integration");
			Integrate(_subDeltaTime, _mouse);
		}
		{
			StageScope _scope(_profile, "Grille");
			BuildGrid();
		}
		{
			StageScope _scope(_profile, "Collisions");
			SolveCollisions();
		}
		{
			StageScope _scope(_profile, "Cohesion");
			ApplyCohesion();
		}
	}
}

void ParticleSimulation::Integrate(const float _subDeltaTime, const MouseInput& _mouse)
{
	const float _mouseRadiusSquared = settings.mouseRadius * settings.mouseRadius;
	const float _radiusSquared = settings.radius * settings.radius;
	const uint64_t _noiseBase = SplitMix64((static_cast<uint64_t>(seed) << 32) ^ stepCounter);

	ParallelFor(static_cast<int>(particles.size()), 1024, [&](const int _begin, const int _end, const int)
		{
			for (int _index = _begin; _index < _end; ++_index)
			{
				Particle& _particle = particles[_index];
				sf::Vector2f _acceleration(0.0f, settings.gravity);

				/* Turbulence : un petit coup aléatoire, différent pour chaque particule et chaque sous-pas */
				float _noiseX, _noiseY;
				GaussianPair(_noiseBase + static_cast<uint64_t>(_index), _noiseX, _noiseY);
				_acceleration.x += _noiseX * settings.turbulence;
				_acceleration.y += _noiseY * settings.turbulence;

				if (_mouse.direction != 0)
				{
					const sf::Vector2f _toMouse = _mouse.position - _particle.position;
					const float _distanceSquared = _toMouse.x * _toMouse.x + _toMouse.y * _toMouse.y;
					if (_distanceSquared < _mouseRadiusSquared && _distanceSquared > 1.0f)
					{
						_acceleration += _toMouse / sqrt(_distanceSquared) * settings.mouseForce * static_cast<float>(_mouse.direction);
					}
				}

				/* Verlet : nouvelle position = position + vitesse + accélération * dt² */
				sf::Vector2f _velocity = (_particle.position - _particle.previousPosition) * settings.damping;

				/* Vitesse plafonnée à un rayon par sous-pas : une particule ne traverse jamais sa voisine */
				const float _stepSquared = _velocity.x * _velocity.x + _velocity.y * _velocity.y;
				if (_stepSquared > _radiusSquared)
				{
					_velocity *= settings.radius / sqrt(_stepSquared);
				}
				_particle.previousPosition = _particle.position;
				_particle.position += _velocity + _acceleration * (_subDeltaTime * _subDeltaTime);
			}
		});
}

void ParticleSimulation::BuildGrid()
{
	grid.Build(particles, pool);
}

void ParticleSimulation::SolveCollisions()
{
	/*
	* Version "par collecte" : chaque particule additionne les poussées de TOUTES ses voisines (lues dans les positions
	* de départ, figées) et n'écrit que dans scratch[elle-même]. Plus de double écriture sur la voisine, donc plus de
	* course de données. La poussée de i sur j est exactement l'opposée de celle de j sur i (mêmes opérations sur des
	* valeurs opposées) : la physique reste symétrique. Chaque contact n'est compté qu'une fois dans les statistiques.
	*/
	const float _minDistance = settings.radius * 2.0f;
	const float _minDistanceSquared = _minDistance * _minDistance;
	const int _count = static_cast<int>(particles.size());
	scratch.resize(_count);

	ParallelFor(_count, 256, [&](const int _begin, const int _end, const int _participant)
		{
			ContactStats& _local = threadStats[_participant];
			for (int _index = _begin; _index < _end; ++_index)
			{
				const sf::Vector2f _position = particles[_index].position;
				const int _cell = grid.CellOf(_index);
				const int _cellX = grid.CellX(_cell);
				const int _cellY = grid.CellY(_cell);
				sf::Vector2f _sum(0.0f, 0.0f);

				/* La cellule de la particule et ses 8 voisines */
				for (int _y = max(_cellY - 1, 0); _y <= min(_cellY + 1, grid.GetRowCount() - 1); ++_y)
				{
					for (int _x = max(_cellX - 1, 0); _x <= min(_cellX + 1, grid.GetColumnCount() - 1); ++_x)
					{
						const int _neighbor = grid.CellAt(_x, _y);
						for (int _slot = grid.CellBegin(_neighbor); _slot < grid.CellEnd(_neighbor); ++_slot)
						{
							const int _other = grid.ItemAt(_slot);
							const sf::Vector2f _delta = _position - particles[_other].position;
							const float _distanceSquared = _delta.x * _delta.x + _delta.y * _delta.y;
							if (_distanceSquared < _minDistanceSquared && _distanceSquared > 1e-6f) // Exclut aussi la particule elle-même
							{
								const float _distance = sqrt(_distanceSquared);
								const float _overlap = _minDistance - _distance;
								_sum += _delta / _distance * (0.5f * _overlap);
								if (_other > _index)
								{
									_local.Record(_overlap);
								}
							}
						}
					}
				}
				scratch[_index] = KeepInWorld(_position + _sum);
			}
		});

	/* Fusion des statistiques (entiers et maximum : l'ordre n'a aucune importance) */
	for (ContactStats& _local : threadStats)
	{
		stats.Merge(_local);
		_local.Reset();
	}
}

void ParticleSimulation::ApplyCohesion()
{
	/*
	* La glu : deux grains de glu proches (mais pas en contact) s'attirent un peu.
	* La portée dépasse une cellule : on regarde 2 cellules de chaque côté (5 x 5 cellules).
	* Même principe que les collisions : on lit scratch (positions après collisions), on écrit particles[i].position.
	*/
	const float _minDistance = settings.radius * 2.0f;
	const float _minDistanceSquared = _minDistance * _minDistance;
	const float _reach = _minDistance * settings.gooReach;
	const float _reachSquared = _reach * _reach;
	const int _cellReach = static_cast<int>(ceil(_reach / grid.GetCellSize()));
	const int _count = static_cast<int>(particles.size());

	ParallelFor(_count, 256, [&](const int _begin, const int _end, const int)
		{
			for (int _index = _begin; _index < _end; ++_index)
			{
				sf::Vector2f _position = scratch[_index];
				if (particles[_index].material == Material::Goo)
				{
					const int _cell = grid.CellOf(_index);
					const int _cellX = grid.CellX(_cell);
					const int _cellY = grid.CellY(_cell);
					sf::Vector2f _sum(0.0f, 0.0f);

					for (int _y = max(_cellY - _cellReach, 0); _y <= min(_cellY + _cellReach, grid.GetRowCount() - 1); ++_y)
					{
						for (int _x = max(_cellX - _cellReach, 0); _x <= min(_cellX + _cellReach, grid.GetColumnCount() - 1); ++_x)
						{
							const int _neighbor = grid.CellAt(_x, _y);
							for (int _slot = grid.CellBegin(_neighbor); _slot < grid.CellEnd(_neighbor); ++_slot)
							{
								const int _other = grid.ItemAt(_slot);
								if (particles[_other].material != Material::Goo)
								{
									continue;
								}
								const sf::Vector2f _delta = scratch[_other] - _position;
								const float _distanceSquared = _delta.x * _delta.x + _delta.y * _delta.y;
								if (_distanceSquared < _reachSquared && _distanceSquared > _minDistanceSquared)
								{
									const float _distance = sqrt(_distanceSquared);
									_sum += _delta / _distance * (settings.gooStrength * (_distance - _minDistance));
								}
							}
						}
					}
					_position += _sum;
				}
				particles[_index].position = _position;
			}
		});
}

sf::Vector2f ParticleSimulation::KeepInWorld(const sf::Vector2f& _position) const
{
	const float _radius = settings.radius;
	return { clamp(_position.x, _radius, settings.worldWidth - _radius), clamp(_position.y, _radius, settings.worldHeight - _radius) };
}

uint64_t ParticleSimulation::GetChecksum() const
{
	/* FNV-1a sur les octets des particules : le moindre bit différent change l'empreinte */
	uint64_t _hash = 1469598103934665603ull;
	const unsigned char* _bytes = reinterpret_cast<const unsigned char*>(particles.data());
	for (size_t _index = 0; _index < particles.size() * sizeof(Particle); ++_index)
	{
		_hash = (_hash ^ _bytes[_index]) * 1099511628211ull;
	}
	return _hash;
}