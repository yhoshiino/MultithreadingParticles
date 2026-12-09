#pragma once

#include "ParticleAppSettings.h"

/*
* Le test : la simulation multi doit donner EXACTEMENT le même résultat que la mono, frame par frame.
* La souris attire au centre pendant un moment : le test couvre aussi ce chemin.
*/
class ParticleTest
{
public:
	explicit ParticleTest(const ParticleAppSettings& _settings);

	int Run() const;

private:
	const ParticleAppSettings& settings;
};
