#pragma once

#include <array>
#include <cstdint>
#include <string>

using namespace std;

/*
* Statistiques de contact affichées dans le HUD : nombre de contacts, pire chevauchement, histogramme.
* Plus de verrou : chaque thread remplit SA copie (alignée sur une ligne de cache, pour éviter le faux partage),
* et la simulation fusionne les copies avec Merge. Somme et maximum ne dépendent pas de l'ordre : résultat identique.
*/
class alignas(64) ContactStats
{
public:
	explicit ContactStats(const float _radius);

	void Record(const float _overlap);
	void Merge(const ContactStats& _other);
	void Reset();
	string GetLine() const;

private:
	float radius = 1.0f;
	int64_t contacts = 0;
	float worstOverlap = 0.0f;
	array<int64_t, 8> histogram{}; // Chevauchement en huitièmes de rayon
};