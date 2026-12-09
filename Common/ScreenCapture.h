#pragma once

#include <SFML/Graphics.hpp>

#include <string>

#include "OutputFolder.h"

using namespace std;

/*
* Capture d'écran (F12, ou --capture) pour le rapport.
* À appeler AVANT window.display(), tant que l'image est encore dans le tampon.
* Vous n'avez pas besoin de modifier ce fichier.
*/
class ScreenCapture
{
public:
	/* Renvoie le message à afficher */
	static string Save(const sf::RenderWindow& _window, const string& _path)
	{
		sf::Texture _texture(_window.getSize());
		_texture.update(_window);
		const string _fullPath = OutputFolder::PathFor(_path);
		const bool _saved = _texture.copyToImage().saveToFile(_fullPath);
		return _saved ? "Capture ecrite : " + _fullPath : "Capture : echec d'ecriture";
	}
};
