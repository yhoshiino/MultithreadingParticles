#pragma once

#include <iostream>
#include <string>

#include "OutputFolder.h"

using namespace std;

/*
* ============================================================
* MENU DE LANCEMENT COMMUN AUX SUJETS SFML
* ============================================================
*
* - Lancé sans argument (F5 dans Visual Studio) : un menu dans la console propose les modes.
* - Lancé avec un argument (--test, --bench, --capture) : pas de menu, le mode est pris tel quel.
*
* Vous n'avez pas besoin de modifier ce fichier.
*/

enum class LaunchMode
{
	Window,       // La fenêtre, avec le HUD et le défi
	Test,         // Compare mono et multi
	Bench,        // Mesure 1, 2, 4 et 8 threads
	Capture,      // Capture d'écran automatique, puis ferme
	CaptureMulti, // Pareil, en mode multi dès le départ (argument seulement)
	Quit
};

class LaunchMenu
{
public:
	/* Le mode demandé : par l'argument s'il y en a un, sinon par le menu */
	static LaunchMode Choose(const int _argc, char* _argv[], const string& _title)
	{
		if (_argc > 1)
		{
			return FromArgument(_argv[1]);
		}
		return Ask(_title);
	}

	/* Lancé depuis le menu : la console se fermerait avant qu'on ait lu le résultat */
	static bool IsInteractive(const int _argc)
	{
		return _argc <= 1;
	}

	static void WaitForEnter()
	{
		cout << endl << "Appuyez sur Entree pour fermer..." << endl;
		string _line;
		getline(cin, _line);
	}

private:
	static LaunchMode FromArgument(const string& _argument)
	{
		if (_argument == "--test")
		{
			return LaunchMode::Test;
		}
		if (_argument == "--bench")
		{
			return LaunchMode::Bench;
		}
		if (_argument == "--capture")
		{
			return LaunchMode::Capture;
		}
		if (_argument == "--capture-multi")
		{
			return LaunchMode::CaptureMulti;
		}
		cout << "Argument inconnu : " << _argument << " (attendu : --test, --bench ou --capture)" << endl;
		return LaunchMode::Quit;
	}

	static string DigitsOnly(const string& _text)
	{
		string _digits;
		for (const char _character : _text)
		{
			if (_character >= '0' && _character <= '9')
			{
				_digits += _character;
			}
		}
		return _digits;
	}

	static void PrintMenu(const string& _title)
	{
		cout << "=== " << _title << " ===" << endl << endl
			<< "  1. Lancer la simulation" << endl
			<< "     La fenetre, avec le temps de chaque etape, le defi (touche C) et la trace (touche T)." << endl << endl
			<< "  2. Verifier le multithread" << endl
			<< "     Fait tourner la version mono et la version multi cote a cote, sans fenetre," << endl
			<< "     et verifie qu'elles donnent exactement le meme resultat. Affiche TEST OK ou TEST ECHOUE." << endl << endl
			<< "  3. Mesurer les performances" << endl
			<< "     Sans fenetre : le temps de chaque etape avec 1, 2, 4 puis 8 threads, et le gain obtenu." << endl
			<< "     Les chiffres sont aussi ecrits dans un fichier .csv (a ouvrir avec Excel) pour le rapport." << endl << endl
			<< "  4. Faire une capture d'ecran" << endl
			<< "     Ouvre la fenetre quelques secondes, enregistre une image .png pour le rapport, puis ferme." << endl << endl
			<< "  0. Quitter" << endl << endl
			<< "Les fichiers produits (.csv, .png, traces .json) vont dans le dossier " << OutputFolder::name << " du projet." << endl
			<< "Pour des mesures justes, lancez en Release." << endl << endl;
	}

	static LaunchMode Ask(const string& _title)
	{
		PrintMenu(_title);
		while (true)
		{
			cout << "Votre choix (0 a 4) : ";
			string _input;
			if (!getline(cin, _input))
			{
				return LaunchMode::Quit;
			}
			const string _line = DigitsOnly(_input); // Espaces, retour chariot ou caractère invisible : on les ignore
			if (_line == "1")
			{
				return LaunchMode::Window;
			}
			if (_line == "2")
			{
				return LaunchMode::Test;
			}
			if (_line == "3")
			{
				return LaunchMode::Bench;
			}
			if (_line == "4")
			{
				return LaunchMode::Capture;
			}
			if (_line == "0")
			{
				return LaunchMode::Quit;
			}
			cout << "Choix invalide : tapez un chiffre de 0 a 4, puis Entree." << endl;
		}
	}
};
