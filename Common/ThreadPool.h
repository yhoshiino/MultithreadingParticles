#pragma once

#include <thread>
#include <stop_token>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <vector>
#include <functional>
#include <exception>
#include <algorithm>

using namespace std;

/*
* ============================================================
* SOCLE COMMUN : pool de threads + file de tâches thread-safe
* ============================================================
*
* - Les workers sont créés une fois, dans le constructeur.
* - Submit() ajoute une tâche dans la file protégée par un mutex.
* - WaitIdle() attend que TOUTES les tâches soumises soient finies.
* - 0 thread = mode mono-thread : la tâche s'exécute tout de suite, sur le thread appelant.
* - Arrêt propre : le destructeur attend la fin des tâches puis joint chaque worker.
*/
class ThreadPool
{
public:
	explicit ThreadPool(const int _threadCount)
	{
		for (int _index = 0; _index < _threadCount; ++_index)
		{
			workers.emplace_back([this](stop_token _stopToken) { WorkerLoop(_stopToken); });
		}
	}

	~ThreadPool()
	{
		try
		{
			WaitIdle();
		}
		catch (...)
		{
			// Un destructeur ne doit jamais lever d'exception : on l'ignore ici
		}
		workers.clear(); // Chaque ~jthread : request_stop() puis join(). AVANT la destruction de la file et du mutex.
	}

	ThreadPool(const ThreadPool&) = delete;            // Un pool ne se copie pas : les workers pointent sur this
	ThreadPool& operator=(const ThreadPool&) = delete;

	int GetThreadCount() const
	{
		return static_cast<int>(workers.size());
	}

	bool IsMultithreaded() const
	{
		return !workers.empty();
	}

	void Submit(function<void()> _task)
	{
		if (workers.empty())
		{
			_task(); // Mode mono-thread : pas de file, pas de verrou
			return;
		}

		{
			lock_guard<mutex> _guard(tasksMutex);
			tasks.push(move(_task));
			++pendingTasks;
		}
		taskAvailable.notify_one();
	}

	/* Attend que la file soit vide ET que plus aucun worker ne travaille */
	void WaitIdle()
	{
		unique_lock<mutex> _lock(tasksMutex);
		idle.wait(_lock, [this]() { return pendingTasks == 0; });

		if (firstException)
		{
			exception_ptr _exception = firstException;
			firstException = nullptr;
			rethrow_exception(_exception); // Une tâche a levé une exception : on la relance sur le thread qui attend
		}
	}

	/*
	* Découpe [0, _count[ en lots de _batchSize et lance un lot par tâche, puis attend.
	* La taille de lot ne dépend PAS du nombre de threads : les lots sont toujours les mêmes,
	* ce qui permet d'obtenir des résultats identiques en mono-thread et en multithread.
	* _body(batchIndex, begin, end)
	*/
	void ParallelFor(const int _count, const int _batchSize, const function<void(int, int, int)>& _body)
	{
		const int _batchCount = (_count + _batchSize - 1) / _batchSize;
		for (int _batch = 0; _batch < _batchCount; ++_batch)
		{
			const int _begin = _batch * _batchSize;
			const int _end = min(_count, _begin + _batchSize);
			Submit([&_body, _batch, _begin, _end]() { _body(_batch, _begin, _end); });
		}
		WaitIdle(); // _body est capturé par référence : il doit vivre jusqu'à la fin de toutes les tâches
	}

private:
	void WorkerLoop(stop_token _stopToken)
	{
		while (true)
		{
			function<void()> _task;
			{
				unique_lock<mutex> _lock(tasksMutex);
				const bool _hasTask = taskAvailable.wait(_lock, _stopToken, [this]() { return !tasks.empty(); });
				if (!_hasTask)
				{
					return; // Arrêt demandé et file vide
				}
				_task = move(tasks.front());
				tasks.pop();
			}

			try
			{
				_task(); // HORS du verrou : les autres workers piochent pendant ce temps
			}
			catch (...)
			{
				lock_guard<mutex> _guard(tasksMutex);
				if (!firstException)
				{
					firstException = current_exception(); // Sans ça, l'exception tuerait le programme (std::terminate)
				}
			}

			{
				lock_guard<mutex> _guard(tasksMutex);
				--pendingTasks;
				if (pendingTasks == 0)
				{
					idle.notify_all();
				}
			}
		}
	}

	vector<jthread> workers;
	queue<function<void()>> tasks;
	mutex tasksMutex;                     // Protège tasks, pendingTasks et firstException
	condition_variable_any taskAvailable; // _any : se réveille aussi sur le stop_token
	condition_variable idle;
	int pendingTasks = 0;                 // Tâches soumises et pas encore finies (dans la file OU en cours)
	exception_ptr firstException;
};
