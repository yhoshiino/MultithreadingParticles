#pragma once

#include <vector>
#include <chrono>
#include <algorithm>
#include <functional>

using namespace std;

/* Durée d'une fonction en millisecondes, avec une horloge qui ne recule jamais */
inline double MeasureMs(const function<void()>& _function)
{
	const auto _start = chrono::steady_clock::now();
	_function();
	return chrono::duration<double, milli>(chrono::steady_clock::now() - _start).count();
}

/* Médiane : moins sensible qu'une moyenne aux frames ralenties par l'OS */
inline double Median(vector<double> _values)
{
	if (_values.empty())
	{
		return 0.0;
	}
	sort(_values.begin(), _values.end());
	const size_t _middle = _values.size() / 2;
	return (_values.size() % 2 == 1) ? _values[_middle] : (_values[_middle - 1] + _values[_middle]) / 2.0;
}
