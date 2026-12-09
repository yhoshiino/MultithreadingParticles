#pragma once

#include "ParticleAppSettings.h"

/* Le bench : le temps de chaque étape à 1, 2, 4 et 8 threads, sans fenêtre. Écrit bench_particules.csv */
class ParticleBench
{
public:
	explicit ParticleBench(const ParticleAppSettings& _settings);

	int Run() const;

private:
	const ParticleAppSettings& settings;
};
