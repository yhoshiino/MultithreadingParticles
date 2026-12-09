#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <thread>
#include <vector>

#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
#include <intrin.h> // _mm_pause
#endif

#include "../Common/Profiler.h"

/*
* Pool de threads persistants, pour le fork-join : Run(corps) exécute corps(0) sur le thread appelant
* et corps(1..N) sur les N workers, puis attend que tout le monde ait fini.
*
* Pourquoi pas std::thread à chaque étape ? Une frame = 8 sous-pas x ~6 étapes : créer des threads à chaque fois
* coûterait plus cher que le travail. Les workers restent donc vivants, tournent un court instant en attente active
* (pour réagir en quelques centaines de nanosecondes), puis dorment sur une condition_variable (pas de CPU brûlé
* pendant le rendu SFML, par exemple).
*/
class ThreadPool
{
public:
	ThreadPool() = default;
	ThreadPool(const ThreadPool&) = delete;
	ThreadPool& operator=(const ThreadPool&) = delete;

	~ThreadPool()
	{
		Shutdown();
	}

	/* Nombre de participants à Run : les workers + le thread appelant */
	int GetParticipantCount() const
	{
		return static_cast<int>(workers.size()) + 1;
	}

	void SetWorkerCount(const int _count)
	{
		const size_t _wanted = _count > 0 ? static_cast<size_t>(_count) : 0;
		if (_wanted == workers.size())
		{
			return;
		}
		Shutdown();
		/* Le worker part de la génération courante : il ne peut pas rater un Run lancé juste après */
		const uint64_t _startGeneration = generation.load(std::memory_order_acquire);
		for (size_t _index = 0; _index < _wanted; ++_index)
		{
			workers.emplace_back(&ThreadPool::WorkerLoop, this, static_cast<int>(_index) + 1, _startGeneration);
		}
	}

	/* _body(participant) est appelé une fois par participant, de 0 (thread appelant) à GetParticipantCount() - 1 */
	template <typename Body>
	void Run(const Body& _body)
	{
		if (workers.empty())
		{
			_body(0);
			return;
		}

		context = &_body;
		invoke = [](const void* _context, const int _participant) { (*static_cast<const Body*>(_context))(_participant); };
		pending.store(static_cast<int>(workers.size()), std::memory_order_relaxed);
		{
			/* Le verrou évite qu'un worker qui s'endort rate ce réveil */
			std::lock_guard<std::mutex> _lock(mutex);
			generation.fetch_add(1, std::memory_order_release);
		}
		wake.notify_all();

		_body(0);

		int _spins = 0;
		while (pending.load(std::memory_order_acquire) > 0)
		{
			Pause();
			if (++_spins > 4096) // Plus de threads que de coeurs : on laisse la place aux workers
			{
				std::this_thread::yield();
				_spins = 0;
			}
		}
	}

private:
	static void Pause()
	{
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
		_mm_pause();
#elif defined(__x86_64__) || defined(__i386__)
		__builtin_ia32_pause();
#else
		std::this_thread::yield();
#endif
	}

	void Shutdown()
	{
		if (workers.empty())
		{
			return;
		}
		{
			std::lock_guard<std::mutex> _lock(mutex);
			stopping.store(true, std::memory_order_release);
		}
		wake.notify_all();
		for (std::thread& _worker : workers)
		{
			_worker.join();
		}
		workers.clear();
		stopping.store(false, std::memory_order_release);
	}

	/* Faux quand le pool s'arrête */
	bool WaitForNewGeneration(uint64_t& _seen)
	{
		const auto _start = std::chrono::steady_clock::now();
		int _spins = 0;
		while (generation.load(std::memory_order_acquire) == _seen)
		{
			if (stopping.load(std::memory_order_acquire))
			{
				return false;
			}
			Pause();
			if ((++_spins & 255) == 0 && std::chrono::steady_clock::now() - _start > std::chrono::microseconds(200))
			{
				std::unique_lock<std::mutex> _lock(mutex);
				wake.wait(_lock, [&] { return generation.load(std::memory_order_acquire) != _seen || stopping.load(std::memory_order_acquire); });
			}
		}
		_seen = generation.load(std::memory_order_acquire);
		return true;
	}

	void WorkerLoop(const int _index, uint64_t _seen)
	{
		char _name[32];
		std::snprintf(_name, sizeof(_name), "Worker %d", _index);
		Profiler::SetThreadName(_name);

		while (WaitForNewGeneration(_seen))
		{
			invoke(context, _index);
			pending.fetch_sub(1, std::memory_order_acq_rel);
		}
	}

	std::vector<std::thread> workers;
	std::mutex mutex;
	std::condition_variable wake;
	std::atomic<uint64_t> generation{ 0 };
	std::atomic<int> pending{ 0 };
	std::atomic<bool> stopping{ false };
	const void* context = nullptr;
	void (*invoke)(const void*, int) = nullptr;
};