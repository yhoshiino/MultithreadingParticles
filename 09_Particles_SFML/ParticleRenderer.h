#pragma once

#include <SFML/Graphics.hpp>

#include "../Common/SfmlHud.h"
#include "ParticleSimulation.h"

using namespace std;

/*
* Fabrique les sommets à dessiner : deux triangles colorés par particule.
* La couleur dépend de la vitesse : bleu (sable) ou vert (glu) au repos, orange en mouvement.
* Le rendu lui-même (window.draw) reste sur le thread principal : SFML l'exige.
* La construction des sommets est parallélisée : chaque particule écrit ses 6 sommets, et personne d'autre.
*/
class ParticleRenderer
{
public:
	ParticleRenderer();

	void BuildVertices(const ParticleSimulation& _simulation, sf::VertexArray& _vertices, FrameProfile& _profile) const;

private:
	static constexpr int bucketCount = 251; // Vitesse arrondie par pas de 2 px/s, plafonnée à 500 px/s

	sf::Color SpeedColor(const float _speed, const Material _material) const;

	/*
	* Table des couleurs calculée une fois pour toutes (lecture seule ensuite : sûre entre threads).
	* Remplace l'unordered_map mutable de départ : il était modifié par BuildVertices, donc source de course de données,
	* et un accès par hachage coûte bien plus cher qu'un accès par indice.
	*/
	sf::Color colorTable[2][bucketCount];
};