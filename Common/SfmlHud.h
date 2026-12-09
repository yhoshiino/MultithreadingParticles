#pragma once

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "Profiler.h"

using namespace std;

/*
* ============================================================
* HUD COMMUN AUX SUJETS SFML
* ============================================================
*
* - FrameProfile : le temps de chaque étape de la frame (Intégration, Collisions, Rendu...).
* - StageScope : mesure un bloc et l'ajoute à l'étape (RAII, comme ScopedZone, qu'il crée aussi pour la trace).
* - Hud : dessine les FPS, une barre par étape et le budget de 16,7 ms (60 FPS).
* - Challenge : le défi. On ajoute des entités tant que le programme tient 60 FPS ; le record est le score.
*
* Vous n'avez pas besoin de modifier ce fichier.
*/

/* Le budget d'une frame à 60 FPS */
struct FrameBudget
{
	static constexpr double milliseconds = 1000.0 / 60.0;
};

/* ---------- Temps par étape ---------- */

struct StageTime
{
	const char* name = "";
	double currentMs = 0.0; // Somme de la frame en cours (une étape peut être mesurée plusieurs fois par frame)
	double lastMs = 0.0;    // Valeur exacte de la dernière frame terminée
	double smoothMs = 0.0;  // Valeur lissée, lisible à l'écran
};

class FrameProfile
{
public:
	void Record(const char* _name, const double _ms)
	{
		for (StageTime& _stage : stages)
		{
			if (strcmp(_stage.name, _name) == 0)
			{
				_stage.currentMs += _ms;
				return;
			}
		}
		stages.push_back({ _name, _ms, 0.0, 0.0 }); // Première fois : l'ordre d'affichage suit l'ordre d'exécution
	}

	void EndFrame(const double _frameMs)
	{
		for (StageTime& _stage : stages)
		{
			_stage.lastMs = _stage.currentMs;
			_stage.smoothMs = (smoothFrameMs == 0.0) ? _stage.lastMs : _stage.smoothMs * 0.92 + _stage.lastMs * 0.08;
			_stage.currentMs = 0.0;
		}
		smoothFrameMs = (smoothFrameMs == 0.0) ? _frameMs : smoothFrameMs * 0.92 + _frameMs * 0.08;
		history[historyIndex] = _frameMs;
		historyIndex = (historyIndex + 1) % history.size();
	}

	/* Les 240 dernières frames, de la plus ancienne à la plus récente : pour voir les à-coups */
	vector<double> GetHistory() const
	{
		vector<double> _ordered;
		for (size_t _index = 0; _index < history.size(); ++_index)
		{
			_ordered.push_back(history[(historyIndex + _index) % history.size()]);
		}
		return _ordered;
	}

	const vector<StageTime>& GetStages() const
	{
		return stages;
	}

	double GetSmoothFrameMs() const
	{
		return smoothFrameMs;
	}

private:
	vector<StageTime> stages;
	double smoothFrameMs = 0.0;
	vector<double> history = vector<double>(240, 0.0);
	size_t historyIndex = 0;
};

/* Mesure le bloc courant : pour le HUD (chrono) et pour la trace Perfetto (ScopedZone) */
class StageScope
{
public:
	StageScope(FrameProfile& _profile, const char* _name)
		: profile(_profile), name(_name), zone(_name), start(chrono::steady_clock::now())
	{
	}

	~StageScope()
	{
		profile.Record(name, chrono::duration<double, milli>(chrono::steady_clock::now() - start).count());
	}

	StageScope(const StageScope&) = delete;
	StageScope& operator=(const StageScope&) = delete;

private:
	FrameProfile& profile;
	const char* name;
	ScopedZone zone;
	chrono::steady_clock::time_point start;
};

/* ---------- Le défi : combien d'entités à 60 FPS ? ---------- */

class Challenge
{
public:
	/* _unit : ce qu'on fait monter ("particules", "px/s"...) ; _minimumStep : le plus petit ajout */
	explicit Challenge(const string& _unit = "entites", const int _minimumStep = 500)
		: unit(_unit), minimumStep(_minimumStep)
	{
	}

	void Start()
	{
		active = true;
		heldCount = 0;
		windowMs = 0.0;
		windowFrames = 0;
		failingMs = 0.0;
	}

	void Stop()
	{
		active = false;
	}

	bool IsActive() const
	{
		return active;
	}

	int GetBest() const
	{
		return best;
	}

	/*
	* Appelé à chaque frame. Renvoie de combien augmenter (0 la plupart du temps).
	* _frameOk : condition en plus des 60 FPS, propre au sujet (false = cette frame compte comme ratée)
	*/
	int Update(const double _frameMs, const int _count, const bool _frameOk = true)
	{
		if (!active)
		{
			return 0;
		}

		/* On juge sur une demi-seconde, pas sur une frame : une frame lente isolée ne compte pas */
		windowMs += _frameMs;
		++windowFrames;
		windowOk = windowOk && _frameOk;
		if (windowMs < 500.0)
		{
			return 0;
		}
		const double _averageMs = windowMs / windowFrames;
		const bool _held = _averageMs <= FrameBudget::milliseconds && windowOk;
		windowMs = 0.0;
		windowFrames = 0;
		windowOk = true;

		if (_held)
		{
			heldCount = _count;
			failingMs = 0.0;
			return max(minimumStep, _count / 20); // +5 % : la montée accélère quand le programme est rapide
		}

		failingMs += 500.0;
		if (failingMs >= 2000.0) // 2 secondes sous les 60 FPS : fin du défi
		{
			active = false;
			best = max(best, heldCount);
		}
		return 0;
	}

	string GetStatus() const
	{
		if (active)
		{
			return "Defi en cours : tenu avec " + to_string(heldCount) + " " + unit;
		}
		return best > 0 ? "Record : " + to_string(best) + " " + unit : "C : lancer le defi";
	}

private:
	string unit;
	int minimumStep = 500;
	bool windowOk = true;
	bool active = false;
	int heldCount = 0;
	int best = 0;
	double windowMs = 0.0;
	int windowFrames = 0;
	double failingMs = 0.0;
};

/* ---------- L'affichage ---------- */

struct HudInfo
{
	string title;
	vector<string> lines;    // Informations du sujet (nombre d'entités, mode, threads...)
	string controls;         // Rappel des touches ('\n' pour passer à la ligne)
};

class Hud
{
public:
	bool Load()
	{
		/* Police de Windows : rien à fournir avec le projet */
		loaded = font.openFromFile("C:/Windows/Fonts/consola.ttf") || font.openFromFile("C:/Windows/Fonts/arial.ttf");
		return loaded;
	}

	void Draw(sf::RenderTarget& _target, const HudInfo& _info, const FrameProfile& _profile)
	{
		if (!loaded)
		{
			return;
		}

		const vector<StageTime>& _stages = _profile.GetStages();
		const float _left = 16.0f;
		const float _top = 12.0f;
		const float _lineHeight = 22.0f;
		const float _barLeft = _left + 170.0f;
		const float _pixelsPerMs = 18.0f; // 16,7 ms = 300 pixels
		const size_t _controlLines = count(_info.controls.begin(), _info.controls.end(), '\n') + 1;
		const float _height = 70.0f + _lineHeight * (_info.lines.size() + _stages.size()) + 19.0f * _controlLines;

		sf::RectangleShape _panel({ 620.0f, _height });
		_panel.setPosition({ _left - 8.0f, _top - 6.0f });
		_panel.setFillColor(sf::Color(10, 22, 40, 210));
		_target.draw(_panel);

		const double _frameMs = _profile.GetSmoothFrameMs();
		const double _fps = _frameMs > 0.0 ? 1000.0 / _frameMs : 0.0;
		const sf::Color _fpsColor = _frameMs <= FrameBudget::milliseconds ? sf::Color(120, 230, 140) : sf::Color(255, 138, 91);

		float _y = _top;
		DrawText(_target, _info.title, { _left, _y }, 22, sf::Color(91, 200, 238));
		char _buffer[64];
		snprintf(_buffer, sizeof(_buffer), "%5.0f FPS  %6.2f ms", _fps, _frameMs);
		DrawText(_target, _buffer, { _left + 330.0f, _y }, 22, _fpsColor);
		_y += 32.0f;

		for (const string& _line : _info.lines)
		{
			DrawText(_target, _line, { _left, _y }, 17, sf::Color(234, 244, 251));
			_y += _lineHeight;
		}
		_y += 6.0f;

		/* Une barre par étape ; le trait vertical marque le budget de 60 FPS */
		const float _barsTop = _y;
		for (const StageTime& _stage : _stages)
		{
			snprintf(_buffer, sizeof(_buffer), "%-11s %6.2f", _stage.name, _stage.smoothMs);
			DrawText(_target, _buffer, { _left, _y }, 16, sf::Color(169, 192, 214));
			const float _width = min(400.0f, static_cast<float>(_stage.smoothMs) * _pixelsPerMs);
			sf::RectangleShape _bar({ max(1.0f, _width), 14.0f });
			_bar.setPosition({ _barLeft, _y + 4.0f });
			_bar.setFillColor(sf::Color(91, 200, 238));
			_target.draw(_bar);
			_y += _lineHeight;
		}
		sf::RectangleShape _budget({ 2.0f, _y - _barsTop });
		_budget.setPosition({ _barLeft + static_cast<float>(FrameBudget::milliseconds) * _pixelsPerMs, _barsTop });
		_budget.setFillColor(sf::Color(255, 138, 91));
		_target.draw(_budget);
		_y += 4.0f;

		DrawText(_target, _info.controls, { _left, _y }, 15, sf::Color(127, 152, 178));

		DrawFrameGraph(_target, _profile, { _target.getSize().x - 16.0f - 480.0f, 12.0f });
	}

	/* Une barre par frame : une frame au-dessus de la ligne orange a raté les 60 FPS (un à-coup) */
	void DrawFrameGraph(sf::RenderTarget& _target, const FrameProfile& _profile, const sf::Vector2f _position)
	{
		const float _width = 480.0f;
		const float _height = 100.0f;
		const float _pixelsPerMs = _height / 50.0f; // 50 ms en haut du graphe

		sf::RectangleShape _panel({ _width + 16.0f, _height + 34.0f });
		_panel.setPosition({ _position.x - 8.0f, _position.y - 6.0f });
		_panel.setFillColor(sf::Color(10, 22, 40, 210));
		_target.draw(_panel);

		const vector<double> _history = _profile.GetHistory();
		const float _barWidth = _width / _history.size();
		double _worstMs = 0.0;
		for (size_t _index = 0; _index < _history.size(); ++_index)
		{
			_worstMs = max(_worstMs, _history[_index]);
			const float _barHeight = min(_height, static_cast<float>(_history[_index]) * _pixelsPerMs);
			sf::RectangleShape _bar({ max(1.0f, _barWidth - 0.5f), _barHeight });
			_bar.setPosition({ _position.x + _index * _barWidth, _position.y + _height - _barHeight });
			_bar.setFillColor(_history[_index] <= FrameBudget::milliseconds ? sf::Color(91, 200, 238) : sf::Color(255, 138, 91));
			_target.draw(_bar);
		}

		sf::RectangleShape _budget({ _width, 1.0f });
		_budget.setPosition({ _position.x, _position.y + _height - static_cast<float>(FrameBudget::milliseconds) * _pixelsPerMs });
		_budget.setFillColor(sf::Color(255, 138, 91));
		_target.draw(_budget);

		char _buffer[64];
		snprintf(_buffer, sizeof(_buffer), "Temps par frame, pire : %.1f ms", _worstMs);
		DrawText(_target, _buffer, { _position.x, _position.y + _height + 4.0f }, 15, sf::Color(169, 192, 214));
	}

private:
	void DrawText(sf::RenderTarget& _target, const string& _string, const sf::Vector2f _position, const unsigned int _size, const sf::Color _color)
	{
		sf::Text _text(font, _string, _size);
		_text.setPosition(_position);
		_text.setFillColor(_color);
		_target.draw(_text);
	}

	sf::Font font;
	bool loaded = false;
};
