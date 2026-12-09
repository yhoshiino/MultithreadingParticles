#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "ParticleTypes.h"
#include "ThreadPool.h"

using namespace std;

/*
* Grille uniforme (taille de cellule = diamètre) construite EN PARALLELE, en tri par comptage :
*   A. chaque participant compte les particules de SON bloc d'indices par cellule (histogramme privé : pas de verrou)
*   B. on additionne les histogrammes pour obtenir le début de chaque cellule, puis la place de chaque (participant, cellule)
*   C. chaque participant range ses particules à leur place
* Les blocs sont contigus et traités dans l'ordre des indices : dans chaque cellule, les particules sont TOUJOURS triées
* par indice croissant, quel que soit le nombre de threads. L'ordre de parcours des voisines (donc l'ordre des additions
* flottantes) ne dépend donc pas du nombre de threads : c'est ce qui garde le résultat identique en mono et en multi.
*/
class ParticleGrid
{
public:
	void Configure(const float _worldWidth, const float _worldHeight, const float _cellSize)
	{
		cellSize = _cellSize;
		inverseCellSize = 1.0f / _cellSize;
		columnCount = static_cast<int>(ceil(_worldWidth / _cellSize));
		rowCount = static_cast<int>(ceil(_worldHeight / _cellSize));
		cellCount = columnCount * rowCount;
		cellStart.assign(cellCount + 1, 0);
	}

	void Build(const vector<Particle>& _particles, ThreadPool& _pool)
	{
		const int _count = static_cast<int>(_particles.size());
		const int _participants = _pool.GetParticipantCount();
		cellOf.resize(_count);
		items.resize(_count);
		histograms.resize(static_cast<size_t>(_participants) * cellCount);
		rangeSum.assign(_participants, 0);
		rangeBase.assign(_participants, 0);

		/* Bloc [début, fin) du participant _p parmi _total éléments */
		const auto _range = [_participants](const int _total, const int _p, int& _begin, int& _end)
			{
				_begin = static_cast<int>(static_cast<int64_t>(_total) * _p / _participants);
				_end = static_cast<int>(static_cast<int64_t>(_total) * (_p + 1) / _participants);
			};

		/* A. Comptage par bloc de particules */
		const auto _count_phase = [&](const int _p)
			{
				int _begin, _end;
				_range(_count, _p, _begin, _end);
				int* _histogram = &histograms[static_cast<size_t>(_p) * cellCount];
				fill(_histogram, _histogram + cellCount, 0);
				for (int _index = _begin; _index < _end; ++_index)
				{
					const int _cell = ComputeCell(_particles[_index].position);
					cellOf[_index] = _cell;
					++_histogram[_cell];
				}
			};
		_pool.Run(_count_phase);

		/* B1. Total par tranche de cellules */
		const auto _sum_phase = [&](const int _p)
			{
				int _begin, _end;
				_range(cellCount, _p, _begin, _end);
				int _sum = 0;
				for (int _cell = _begin; _cell < _end; ++_cell)
				{
					for (int _q = 0; _q < _participants; ++_q)
					{
						_sum += histograms[static_cast<size_t>(_q) * cellCount + _cell];
					}
				}
				rangeSum[_p] = _sum;
			};
		_pool.Run(_sum_phase);

		int _running = 0;
		for (int _p = 0; _p < _participants; ++_p)
		{
			rangeBase[_p] = _running;
			_running += rangeSum[_p];
		}
		cellStart[cellCount] = _running;

		/* B2. Début de chaque cellule, et place de départ de chaque (participant, cellule) */
		const auto _offset_phase = [&](const int _p)
			{
				int _begin, _end;
				_range(cellCount, _p, _begin, _end);
				int _next = rangeBase[_p];
				for (int _cell = _begin; _cell < _end; ++_cell)
				{
					cellStart[_cell] = _next;
					for (int _q = 0; _q < _participants; ++_q)
					{
						int& _slot = histograms[static_cast<size_t>(_q) * cellCount + _cell];
						const int _amount = _slot;
						_slot = _next;
						_next += _amount;
					}
				}
			};
		_pool.Run(_offset_phase);

		/* C. Rangement : chaque participant place son bloc (indices croissants) */
		const auto _scatter_phase = [&](const int _p)
			{
				int _begin, _end;
				_range(_count, _p, _begin, _end);
				int* _histogram = &histograms[static_cast<size_t>(_p) * cellCount];
				for (int _index = _begin; _index < _end; ++_index)
				{
					items[_histogram[cellOf[_index]]++] = _index;
				}
			};
		_pool.Run(_scatter_phase);
	}

	int GetColumnCount() const { return columnCount; }
	int GetRowCount() const { return rowCount; }
	float GetCellSize() const { return cellSize; }

	int CellOf(const int _index) const { return cellOf[_index]; }
	int CellX(const int _cell) const { return _cell % columnCount; }
	int CellY(const int _cell) const { return _cell / columnCount; }
	int CellAt(const int _x, const int _y) const { return _y * columnCount + _x; }
	int CellBegin(const int _cell) const { return cellStart[_cell]; }
	int CellEnd(const int _cell) const { return cellStart[_cell + 1]; }
	int ItemAt(const int _slot) const { return items[_slot]; }

private:
	int ComputeCell(const sf::Vector2f& _position) const
	{
		const int _x = clamp(static_cast<int>(_position.x * inverseCellSize), 0, columnCount - 1);
		const int _y = clamp(static_cast<int>(_position.y * inverseCellSize), 0, rowCount - 1);
		return _y * columnCount + _x;
	}

	float cellSize = 1.0f;
	float inverseCellSize = 1.0f;
	int columnCount = 1;
	int rowCount = 1;
	int cellCount = 1;

	vector<int> cellOf;      // Cellule de chaque particule
	vector<int> cellStart;   // Début de chaque cellule dans items (+1 case de fin)
	vector<int> items;       // Indices des particules, rangés par cellule
	vector<int> histograms;  // participants x cellules
	vector<int> rangeSum;
	vector<int> rangeBase;
};