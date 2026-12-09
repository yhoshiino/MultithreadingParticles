#pragma once

#include <algorithm>
#include <thread>

using namespace std;

/* Ce que la machine offre. Vous n'avez pas besoin de modifier ce fichier. */
class HardwareInfo
{
public:
	/* Le nombre de threads logiques ; hardware_concurrency() peut renvoyer 0, on garde au moins 1 */
	static int DefaultThreadCount()
	{
		return static_cast<int>(max(1u, thread::hardware_concurrency()));
	}
};
