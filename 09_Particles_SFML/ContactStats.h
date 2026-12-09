#pragma once

#include <array>
#include <cstdint>
#include <mutex>
#include <string>

using namespace std;

/*
* Statistiques de contact affichées dans le HUD : nombre de contacts, pire chevauchement, histogramme.
* Thread-safe : chaque Record prend le verrou.
*/
class ContactStats
{
public:
	explicit ContactStats(const float _radius);

	void Record(const float _overlap);
	void Reset();
	string GetLine() const;

private:
	mutable mutex statsMutex;
	float radius = 1.0f;
	int64_t contacts = 0;
	float worstOverlap = 0.0f;
	array<int64_t, 8> histogram{}; // Chevauchement en huitièmes de rayon
};
