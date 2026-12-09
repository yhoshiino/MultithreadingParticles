#pragma once

#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "Benchmark.h"
#include "OutputFolder.h"
#include "SfmlHud.h"

using namespace std;

/*
* ============================================================
* RAPPORT DE BENCH (--bench)
* ============================================================
*
* Pour chaque nombre de threads : AddFrame() à chaque frame mesurée, puis EndRun().
* Écrit un CSV (séparateur ;, pour Excel) : le temps moyen de chaque étape, la frame médiane et le gain.
*
* Vous n'avez pas besoin de modifier ce fichier.
*/
class BenchReport
{
public:
	explicit BenchReport(const string& _csvPath)
		: csvPath(OutputFolder::PathFor(_csvPath)), csv(csvPath)
	{
	}

	void AddFrame(const FrameProfile& _profile, const double _frameMs)
	{
		frameTimes.push_back(_frameMs);
		const vector<StageTime>& _stages = _profile.GetStages();
		if (stageNames.size() < _stages.size())
		{
			stageNames.clear();
			for (const StageTime& _stage : _stages)
			{
				stageNames.push_back(_stage.name);
			}
		}
		stageSums.resize(_stages.size(), 0.0);
		for (size_t _index = 0; _index < _stages.size(); ++_index)
		{
			stageSums[_index] += _stages[_index].lastMs;
		}
	}

	void EndRun(const int _threadCount)
	{
		if (!headerWritten)
		{
			csv << "threads";
			for (const string& _name : stageNames)
			{
				csv << ";" << _name;
			}
			csv << ";frame_mediane_ms;gain\n";
			headerWritten = true;
		}

		const double _medianMs = Median(frameTimes);
		if (baseMs == 0.0)
		{
			baseMs = _medianMs; // La première série (1 thread) sert de référence
		}

		csv << _threadCount;
		cout << _threadCount << " thread(s) : ";
		for (size_t _index = 0; _index < stageSums.size(); ++_index)
		{
			const double _averageMs = stageSums[_index] / frameTimes.size();
			csv << ";" << _averageMs;
			cout << stageNames[_index] << " " << _averageMs << " ms, ";
		}
		csv << ";" << _medianMs << ";" << baseMs / _medianMs << "\n";
		cout << "frame " << _medianMs << " ms (x" << baseMs / _medianMs << ")" << endl;

		frameTimes.clear();
		stageSums.clear();
	}

	void Finish() const
	{
		cout << "Resultats dans " << csvPath << " (ouvrir avec Excel : separateur ;)" << endl;
	}

private:
	string csvPath;
	ofstream csv;
	bool headerWritten = false;
	double baseMs = 0.0;
	vector<string> stageNames;
	vector<double> stageSums;
	vector<double> frameTimes;
};
