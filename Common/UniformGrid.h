#pragma once

#include <SFML/System/Vector2.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace std;

/*
* ============================================================
* GRILLE UNIFORME (rangement "counting sort")
* ============================================================
*
* On range des éléments (particules, balles) dans des cellules carrées, pour ne tester que les voisins.
* Une fois triés, les éléments de la cellule c sont ItemAt(CellBegin(c)) .. ItemAt(CellEnd(c) - 1).
*
* Deux façons de remplir la grille :
*   - Build(count, positionOf) : tout d'un coup ;
*   - Resize(count), SetCell(i, CellIndex(position)) pour chaque élément, puis Sort().
*
* Vous n'avez pas besoin de modifier ce fichier.
*/
class UniformGrid
{
public:
	void Configure(const float _width, const float _height, const float _cellSize)
	{
		cellSize = _cellSize;
		cellsX = static_cast<int>(ceil(_width / cellSize));
		cellsY = static_cast<int>(ceil(_height / cellSize));
		cellStart.assign(static_cast<size_t>(cellsX) * cellsY + 1, 0);
		cellFill.assign(static_cast<size_t>(cellsX) * cellsY, 0);
	}

	int CellIndex(const sf::Vector2f _position) const
	{
		const int _x = clamp(static_cast<int>(_position.x / cellSize), 0, cellsX - 1);
		const int _y = clamp(static_cast<int>(_position.y / cellSize), 0, cellsY - 1);
		return _y * cellsX + _x;
	}

	template <class PositionOf>
	void Build(const int _count, PositionOf _positionOf)
	{
		Resize(_count);
		for (int _index = 0; _index < _count; ++_index)
		{
			SetCell(_index, CellIndex(_positionOf(_index)));
		}
		Sort();
	}

	void Resize(const int _count)
	{
		cellOfItem.resize(_count);
		sortedItems.resize(_count);
	}

	void SetCell(const int _item, const int _cell)
	{
		cellOfItem[_item] = _cell;
	}

	/* Compter, somme cumulée, ranger : l'ordre d'arrivée est conservé dans chaque cellule */
	void Sort()
	{
		fill(cellStart.begin(), cellStart.end(), 0);
		for (const int _cell : cellOfItem)
		{
			++cellStart[_cell + 1];
		}
		for (size_t _cell = 0; _cell + 1 < cellStart.size(); ++_cell)
		{
			cellStart[_cell + 1] += cellStart[_cell];
		}
		copy(cellStart.begin(), cellStart.end() - 1, cellFill.begin());
		for (int _index = 0; _index < static_cast<int>(cellOfItem.size()); ++_index)
		{
			sortedItems[cellFill[cellOfItem[_index]]++] = _index;
		}
	}

	int CellOf(const int _item) const
	{
		return cellOfItem[_item];
	}

	int CellX(const int _cell) const
	{
		return _cell % cellsX;
	}

	int CellY(const int _cell) const
	{
		return _cell / cellsX;
	}

	int CellAt(const int _x, const int _y) const
	{
		return _y * cellsX + _x;
	}

	int GetColumnCount() const
	{
		return cellsX;
	}

	int GetRowCount() const
	{
		return cellsY;
	}

	float GetCellSize() const
	{
		return cellSize;
	}

	int CellBegin(const int _cell) const
	{
		return cellStart[_cell];
	}

	int CellEnd(const int _cell) const
	{
		return cellStart[_cell + 1];
	}

	int ItemAt(const int _slot) const
	{
		return sortedItems[_slot];
	}

private:
	float cellSize = 1.0f;
	int cellsX = 0;
	int cellsY = 0;
	vector<int> cellOfItem;
	vector<int> cellStart;
	vector<int> cellFill;
	vector<int> sortedItems;
};
