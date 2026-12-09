#pragma once

#include <SFML/Graphics.hpp>

#include <unordered_map>

#include "../Common/SfmlHud.h"
#include "ParticleSimulation.h"

using namespace std;

/*
* Fabrique les sommets à dessiner : deux triangles colorés par particule.
* La couleur dépend de la vitesse : bleu (sable) ou vert (glu) au repos, orange en mouvement.
* Le rendu lui-même (window.draw) reste sur le thread principal : SFML l'exige.
*/
class ParticleRenderer
{
public:
	void BuildVertices(const ParticleSimulation& _simulation, sf::VertexArray& _vertices, FrameProfile& _profile) const;

private:
	sf::Color SpeedColor(const float _speed, const Material _material) const;

	/* Les couleurs déjà calculées, par vitesse arrondie : on ne refait pas le calcul à chaque particule */
	mutable unordered_map<int, sf::Color> colorCache;
};
