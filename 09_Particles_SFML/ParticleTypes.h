#pragma once

#include <SFML/System/Vector2.hpp>

#include <cstdint>

/*
* ============================================================
* SUJET 1 - PARTICULES : LES DONNÉES
* ============================================================
*/

enum class Material : uint32_t // 32 bits : pas d'octets de remplissage dans Particle (l'empreinte lit tous les octets)
{
	Sand = 0,
	Goo = 1,
};

struct Particle
{
	sf::Vector2f position;
	sf::Vector2f previousPosition; // Verlet : la vitesse est (position - previousPosition) / dt
	Material material = Material::Sand;
};

struct MouseInput
{
	sf::Vector2f position;
	int direction = 0; // 1 : attire, -1 : repousse, 0 : rien
};

struct SimulationSettings
{
	float worldWidth = 1600.0f;
	float worldHeight = 900.0f;
	float radius = 2.0f;
	float gravity = 900.0f;      // Pixels / s²
	int substeps = 8;            // Plus de sous-pas = des piles plus stables, mais 8 fois le travail
	float damping = 0.999f;      // Frottement de l'air
	float turbulence = 60.0f;    // Agitation aléatoire (pixels / s²), pour que les tas ne soient pas trop réguliers
	float gooFraction = 0.25f;   // Le premier quart des particules créées est de la glu
	float gooReach = 1.6f;       // Portée de la cohésion, en diamètres
	float gooStrength = 0.015f;  // Part de l'écart corrigée à chaque sous-pas
	float mouseForce = 6000.0f;  // Clic gauche : attire, clic droit : repousse
	float mouseRadius = 180.0f;
};
