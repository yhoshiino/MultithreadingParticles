#include "ParticleRenderer.h"

#include <algorithm>
#include <cmath>

ParticleRenderer::ParticleRenderer()
{
	for (int _material = 0; _material < 2; ++_material)
	{
		for (int _bucket = 0; _bucket < bucketCount; ++_bucket)
		{
			const float _t = min(static_cast<float>(_bucket * 2) / 500.0f, 1.0f);
			colorTable[_material][_bucket] = _material == static_cast<int>(Material::Goo)
				? sf::Color(static_cast<uint8_t>(80 + 175 * _t), static_cast<uint8_t>(200 - 70 * _t), static_cast<uint8_t>(110 - 50 * _t))
				: sf::Color(static_cast<uint8_t>(60 + 195 * _t), static_cast<uint8_t>(150 - 20 * _t), static_cast<uint8_t>(255 - 195 * _t));
		}
	}
}

void ParticleRenderer::BuildVertices(const ParticleSimulation& _simulation, sf::VertexArray& _vertices, FrameProfile& _profile) const
{
	StageScope _scope(_profile, "Sommets");

	const vector<Particle>& _particles = _simulation.GetParticles();
	const float _radius = _simulation.GetSettings().radius;
	const float _subDeltaTime = _simulation.GetLastSubDeltaTime();

	_vertices.setPrimitiveType(sf::PrimitiveType::Triangles);
	_vertices.resize(_particles.size() * 6);

	_simulation.ParallelFor(static_cast<int>(_particles.size()), 2048, [&](const int _begin, const int _end, const int)
		{
			for (int _index = _begin; _index < _end; ++_index)
			{
				const Particle& _particle = _particles[_index];
				const sf::Vector2f _velocity = (_particle.position - _particle.previousPosition) / _subDeltaTime;
				const float _speed = sqrt(_velocity.x * _velocity.x + _velocity.y * _velocity.y);
				const sf::Color _color = SpeedColor(_speed, _particle.material);

				/* Un carré = deux triangles */
				const float _left = _particle.position.x - _radius;
				const float _right = _particle.position.x + _radius;
				const float _top = _particle.position.y - _radius;
				const float _bottom = _particle.position.y + _radius;
				const size_t _first = static_cast<size_t>(_index) * 6;
				_vertices[_first + 0] = sf::Vertex{ { _left, _top }, _color };
				_vertices[_first + 1] = sf::Vertex{ { _right, _top }, _color };
				_vertices[_first + 2] = sf::Vertex{ { _right, _bottom }, _color };
				_vertices[_first + 3] = sf::Vertex{ { _left, _top }, _color };
				_vertices[_first + 4] = sf::Vertex{ { _right, _bottom }, _color };
				_vertices[_first + 5] = sf::Vertex{ { _left, _bottom }, _color };
			}
		});
}

sf::Color ParticleRenderer::SpeedColor(const float _speed, const Material _material) const
{
	const int _bucket = min(static_cast<int>(_speed * 0.5f), bucketCount - 1);
	return colorTable[static_cast<int>(_material)][_bucket];
}