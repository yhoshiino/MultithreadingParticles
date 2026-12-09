#pragma once

#include <filesystem>
#include <string>

using namespace std;

/*
* Tous les fichiers produits par les programmes (bench .csv, captures .png, traces .json)
* sont rangés dans le dossier "Resultats", à côté du projet quand on lance depuis Visual Studio.
* Vous n'avez pas besoin de modifier ce fichier.
*/
class OutputFolder
{
public:
	static constexpr const char* name = "Resultats";

	/* Le chemin du fichier dans le dossier Resultats (créé s'il n'existe pas encore) */
	static string PathFor(const string& _fileName)
	{
		error_code _error;
		filesystem::create_directories(name, _error);
		return (filesystem::path(name) / _fileName).string();
	}
};
