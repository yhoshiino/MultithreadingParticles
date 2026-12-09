#include "ParticleTest.h"

#include <cstdlib>
#include <iostream>

#include "../Common/HardwareInfo.h"
#include "../Common/Profiler.h"
#include "../Common/SfmlHud.h"
#include "ParticleSimulation.h"

ParticleTest::ParticleTest(const ParticleAppSettings& _settings)
	: settings(_settings)
{
}

int ParticleTest::Run() const
{
	const int _threadCount = HardwareInfo::DefaultThreadCount();
	ParticleSimulation _mono(settings.simulation, settings.seed);
	ParticleSimulation _multi(settings.simulation, settings.seed);
	_mono.Reset(settings.testCount);
	_multi.Reset(settings.testCount);
	_mono.SetThreading(false, 1);
	_multi.SetThreading(true, _threadCount);

	FrameProfile _profile;
	for (int _frame = 0; _frame < settings.testFrames; ++_frame)
	{
		MouseInput _mouse;
		if (_frame >= 100 && _frame < 160)
		{
			_mouse.position = { settings.simulation.worldWidth * 0.5f, settings.simulation.worldHeight * 0.5f };
			_mouse.direction = 1;
		}

		_mono.Step(settings.deltaTime, _mouse, _profile);
		_multi.Step(settings.deltaTime, _mouse, _profile);
		_profile.EndFrame(0.0);
		Profiler::Clear();

		if (_mono.GetChecksum() != _multi.GetChecksum())
		{
			cout << "TEST ECHOUE : mono et multi divergent a la frame " << _frame << endl;
			return EXIT_FAILURE;
		}
	}
	cout << "TEST OK : multi (" << _threadCount << " threads) == mono sur " << settings.testFrames << " frames, "
		<< settings.testCount << " particules, empreinte " << hex << _mono.GetChecksum() << dec << endl;
	return EXIT_SUCCESS;
}
