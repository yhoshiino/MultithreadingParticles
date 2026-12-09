#include <cstdlib>

#include "../Common/LaunchMenu.h"
#include "ParticleAppSettings.h"
#include "ParticleBench.h"
#include "ParticleTest.h"
#include "ParticleWindow.h"

/*
* ============================================================
* SUJET 1 - PARTICULES : PROGRAMME PRINCIPAL
* ============================================================
*
* Lancé avec F5, le programme affiche un menu dans la console :
*   1. la fenêtre, avec le HUD et le défi
*   2. le test : la simulation multi doit donner exactement le même résultat que la mono
*   3. le bench : 1, 2, 4 et 8 threads sans fenêtre, résultats dans bench_particules.csv
*   4. une capture d'écran automatique (capture_particules.png), puis le programme se ferme
* Les mêmes modes existent en argument (--test, --bench, --capture) pour lancer sans menu.
*
* Toujours mesurer en Release.
*/

int main(int _argc, char* _argv[])
{
	const ParticleAppSettings _settings;
	const LaunchMode _mode = LaunchMenu::Choose(_argc, _argv, _settings.title);

	int _result = EXIT_SUCCESS;
	switch (_mode)
	{
	case LaunchMode::Window:
		_result = ParticleWindow(_settings).Run(0);
		break;
	case LaunchMode::Test:
		_result = ParticleTest(_settings).Run(); 
		break;
	case LaunchMode::Bench:
		_result = ParticleBench(_settings).Run();
		break;
	case LaunchMode::Capture:
	case LaunchMode::CaptureMulti:
		_result = ParticleWindow(_settings).Run(_settings.captureFrame);
		break;
	case LaunchMode::Quit:
		break;
	}

	if (LaunchMenu::IsInteractive(_argc) && (_mode == LaunchMode::Test || _mode == LaunchMode::Bench))
	{
		LaunchMenu::WaitForEnter();
	}
	return _result;
}
