#pragma once

#include <functional>
#include <string>

#include "OutputFolder.h"
#include "Profiler.h"

using namespace std;

/*
* ============================================================
* ENREGISTREMENT D'UNE TRACE PERFETTO (touche T)
* ============================================================
*
* Start() vide les buffers, puis la trace couvre les N frames suivantes ; EndFrame() l'écrit à la fin.
* Hors trace, EndFrame() vide les buffers à chaque frame : la mémoire ne grossit pas.
*
* Attention : Profiler::Clear et Profiler::Save lisent les buffers de TOUS les threads.
* Si des threads tournent en permanence (des workers), donnez-leur SetWorkerHooks : ils seront
* arrêtés avant Clear/Save, puis relancés. Hors trace, seul le buffer du thread principal est vidé.
*
* Vous n'avez pas besoin de modifier ce fichier.
*/
class TraceRecorder
{
public:
	TraceRecorder(const string& _path, const int _frameCount)
		: path(OutputFolder::PathFor(_path)), frameCount(_frameCount)
	{
	}

	void SetWorkerHooks(const function<void()>& _stopWorkers, const function<void()>& _startWorkers)
	{
		stopWorkers = _stopWorkers;
		startWorkers = _startWorkers;
	}

	/* Renvoie le message à afficher */
	string Start()
	{
		StopWorkers();
		Profiler::Clear();
		StartWorkers();
		framesLeft = frameCount;
		return "Trace en cours...";
	}

	/* À la fin de chaque frame. Renvoie un message quand la trace vient d'être écrite, sinon "" */
	string EndFrame()
	{
		if (framesLeft == 0)
		{
			if (stopWorkers)
			{
				Profiler::ClearCurrentThread(); // Les workers mesurent peut-être en ce moment : on ne touche qu'à notre buffer
			}
			else
			{
				Profiler::Clear();
			}
			return "";
		}

		--framesLeft;
		if (framesLeft > 0)
		{
			return "";
		}

		StopWorkers();
		const bool _saved = Profiler::Save(path);
		Profiler::Clear();
		StartWorkers();
		return _saved ? "Trace ecrite : " + path + " (a glisser sur ui.perfetto.dev)" : "Trace : echec d'ecriture";
	}

private:
	void StopWorkers() const
	{
		if (stopWorkers)
		{
			stopWorkers();
		}
	}

	void StartWorkers() const
	{
		if (startWorkers)
		{
			startWorkers();
		}
	}

	string path;
	int frameCount = 60;
	int framesLeft = 0;
	function<void()> stopWorkers;
	function<void()> startWorkers;
};
