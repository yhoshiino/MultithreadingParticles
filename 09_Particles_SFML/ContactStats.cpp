#include "ContactStats.h"

#include <algorithm>
#include <cstdio>

ContactStats::ContactStats(const float _radius)
	: radius(_radius)
{
}

void ContactStats::Record(const float _overlap)
{
	lock_guard<mutex> _guard(statsMutex); // Plusieurs threads pourront l'appeler : on protège
	++contacts;
	worstOverlap = max(worstOverlap, _overlap);
	const int _bucket = min(static_cast<int>(_overlap / radius * 8.0f), static_cast<int>(histogram.size()) - 1);
	++histogram[_bucket];
}

void ContactStats::Reset()
{
	lock_guard<mutex> _guard(statsMutex);
	contacts = 0;
	worstOverlap = 0.0f;
	histogram.fill(0);
}

string ContactStats::GetLine() const
{
	lock_guard<mutex> _guard(statsMutex);
	const int64_t _deep = histogram[4] + histogram[5] + histogram[6] + histogram[7];
	const double _deepPercent = contacts > 0 ? 100.0 * _deep / contacts : 0.0;
	char _buffer[160];
	snprintf(_buffer, sizeof(_buffer), "Contacts/frame : %lld   pire chevauchement : %.2f px   profonds : %.1f %%",
		static_cast<long long>(contacts), worstOverlap, _deepPercent);
	return _buffer;
}
