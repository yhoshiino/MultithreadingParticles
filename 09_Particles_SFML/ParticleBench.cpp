#include "ParticleBench.h"

#include <chrono>
#include <cstdlib>

#include "../Common/BenchReport.h"
#include "../Common/Profiler.h"
#include "ParticleRenderer.h"
#include "ParticleSimulation.h"

ParticleBench::ParticleBench(const ParticleAppSettings& _settings)
	: settings(_settings)
{
}

int ParticleBench::Run() const
{
	BenchReport _report("bench_particules.csv");

	for (const int _threads : settings.benchThreadCounts)
	{
		ParticleSimulation _simulation(settings.simulation, settings.seed);
		_simulation.Reset(settings.benchCount);
		_simulation.SetThreading(_threads > 1, _threads);
		const ParticleRenderer _renderer;
		FrameProfile _profile;
		sf::VertexArray _vertices;

		for (int _frame = 0; _frame < settings.benchWarmupFrames + settings.benchMeasuredFrames; ++_frame)
		{
			const auto _start = chrono::steady_clock::now();
			_simulation.Step(settings.deltaTime, MouseInput(), _profile);
			_renderer.BuildVertices(_simulation, _vertices, _profile);
			const double _frameMs = chrono::duration<double, milli>(chrono::steady_clock::now() - _start).count();
			_profile.EndFrame(_frameMs);
			Profiler::Clear();

			if (_frame >= settings.benchWarmupFrames)
			{
				_report.AddFrame(_profile, _frameMs);
			}
		}
		_report.EndRun(_threads);
	}
	_report.Finish();
	return EXIT_SUCCESS;
}
