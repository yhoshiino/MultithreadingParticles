#pragma once

#include <chrono>
#include <fstream>
#include <iomanip>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

using namespace std;

/*
* ============================================================
* MINI-PROFILER PAR INSTRUMENTATION
* ============================================================
*
* - ScopedZone _zone("Integrate"); mesure le bloc courant, sur le thread courant (RAII, comme lock_guard).
* - Profiler::Save("trace.json") écrit une trace au format Chrome Trace Event.
* - On l'ouvre en glissant le fichier sur https://ui.perfetto.dev (ou edge://tracing, chrome://tracing) :
*   une ligne par thread, une barre par zone. Le fichier est lu dans le navigateur, rien n'est envoyé.
*
* Coût : chaque thread écrit dans SON buffer (thread_local), sans verrou.
* Le verrou n'est pris qu'une fois par thread, à sa première zone, pour enregistrer son buffer.
* Save() et Clear() se font quand plus aucun thread n'enregistre (par exemple après WaitIdle()).
*/

struct TraceEvent
{
	const char* name = "";   // Toujours un littéral : pas de copie de chaîne pendant la mesure
	double startUs = 0.0;    // Microsecondes depuis le lancement du programme
	double durationUs = 0.0;
};

class Profiler
{
public:
	/* Nom affiché pour la ligne du thread courant ("Main", "Worker 2"...) */
	static void SetThreadName(const string& _name)
	{
		GetBuffer().name = _name;
	}

	static double NowUs()
	{
		return chrono::duration<double, micro>(chrono::steady_clock::now() - origin).count();
	}

	static void Record(const char* _name, const double _startUs, const double _endUs)
	{
		GetBuffer().events.push_back({ _name, _startUs, _endUs - _startUs }); // SON buffer : pas de data race
	}

	static void Clear()
	{
		lock_guard<mutex> _guard(registryMutex);
		for (const unique_ptr<ThreadBuffer>& _buffer : buffers)
		{
			_buffer->events.clear();
		}
	}

	/* Vide seulement le buffer du thread appelant : sans danger même si d'autres threads mesurent en ce moment */
	static void ClearCurrentThread()
	{
		GetBuffer().events.clear();
	}

	/* Save et Clear lisent les buffers de TOUS les threads : à appeler quand les autres threads ne mesurent plus (après les join) */
	static bool Save(const string& _path)
	{
		ofstream _file(_path);
		if (!_file)
		{
			return false;
		}

		lock_guard<mutex> _guard(registryMutex);
		_file << fixed << setprecision(3); // Sinon 1234567.8 s'écrit 1.23457e+06 : précision perdue
		_file << "{\"displayTimeUnit\":\"ms\",\"traceEvents\":[\n";
		bool _first = true;
		for (const unique_ptr<ThreadBuffer>& _buffer : buffers)
		{
			if (_buffer->events.empty())
			{
				continue; // Thread d'une démo précédente, déjà terminé : pas de ligne vide dans la trace
			}

			/* Événement "M" : donne un nom à la ligne du thread */
			_file << (_first ? "" : ",\n") << "{\"name\":\"thread_name\",\"ph\":\"M\",\"pid\":1,\"tid\":" << _buffer->id
				<< ",\"args\":{\"name\":\"" << _buffer->name << "\"}}";
			_first = false;

			/* Événement "X" : une zone complète (début + durée) */
			for (const TraceEvent& _event : _buffer->events)
			{
				_file << ",\n{\"name\":\"" << _event.name << "\",\"ph\":\"X\",\"pid\":1,\"tid\":" << _buffer->id
					<< ",\"ts\":" << _event.startUs << ",\"dur\":" << _event.durationUs << "}";
			}
		}
		_file << "\n]}\n";
		return true;
	}

private:
	struct ThreadBuffer
	{
		int id = 0;
		string name;
		vector<TraceEvent> events;
	};

	static ThreadBuffer& GetBuffer()
	{
		thread_local ThreadBuffer* t_buffer = nullptr; // Une variable par thread (partie 01)
		if (t_buffer == nullptr)
		{
			lock_guard<mutex> _guard(registryMutex); // Une seule fois par thread
			unique_ptr<ThreadBuffer> _buffer = make_unique<ThreadBuffer>();
			_buffer->id = static_cast<int>(buffers.size());
			_buffer->name = "Thread " + to_string(_buffer->id);
			_buffer->events.reserve(4096);
			t_buffer = _buffer.get();
			buffers.push_back(move(_buffer)); // Le registre garde le buffer vivant même après la fin du thread
		}
		return *t_buffer;
	}

	inline static mutex registryMutex;
	inline static vector<unique_ptr<ThreadBuffer>> buffers;
	inline static const chrono::steady_clock::time_point origin = chrono::steady_clock::now();
};

/* Mesure la durée du bloc courant : début au constructeur, fin au destructeur */
class ScopedZone
{
public:
	explicit ScopedZone(const char* _name) : name(_name), startUs(Profiler::NowUs())
	{ 
	}

	~ScopedZone()
	{
		Profiler::Record(name, startUs, Profiler::NowUs());
	}

	ScopedZone(const ScopedZone&) = delete;
	ScopedZone& operator=(const ScopedZone&) = delete;

private:
	const char* name;
	double startUs;
};
