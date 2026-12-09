#pragma once

#include <SFML/Graphics.hpp>

#include <chrono>
#include <string>

#include "../Common/SfmlHud.h"
#include "../Common/TraceRecorder.h"
#include "ParticleAppSettings.h"
#include "ParticleRenderer.h"
#include "ParticleSimulation.h"

using namespace std;

/*
* La fenêtre : clavier, souris, simulation, rendu, HUD et défi.
* Touches : M mono/multi, Haut/Bas threads, C défi, T trace, R reset, Espace pause, F12 capture.
* Souris : clic gauche attire, clic droit repousse.
*/
class ParticleWindow
{
public:
	explicit ParticleWindow(const ParticleAppSettings& _settings);

	/* _autoCaptureFrame > 0 : capture l'écran à cette frame puis ferme */
	int Run(const int _autoCaptureFrame);

private:
	void HandleEvents();
	void HandleKey(const sf::Keyboard::Key _key);
	MouseInput ReadMouse() const;
	void Render(const int _autoCaptureFrame);
	void EndFrame();
	void ApplyThreading();

	const ParticleAppSettings& settings;
	ParticleSimulation simulation;
	ParticleRenderer renderer;
	sf::RenderWindow window;
	Hud hud;
	FrameProfile profile;
	Challenge challenge;
	TraceRecorder trace;
	sf::VertexArray vertices;

	bool multithreaded = false;
	int threadCount = 1;
	bool paused = false;
	bool screenshotRequested = false;
	int frameIndex = 0;
	string message;
	chrono::steady_clock::time_point frameStart;
};
