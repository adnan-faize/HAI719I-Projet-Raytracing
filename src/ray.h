#pragma once

#include <glm/ext/vector_float3.hpp>
#include <glm/glm.hpp>

class Ray {
public:
  Ray() {}
  Ray(const glm::vec3 &origin, const glm::vec3 &direction)
      : origin(origin), direction(direction) {}

  const glm::vec3 &getOrigin() const { return origin; }
  const glm::vec3 &getDirection() const { return direction; }

  glm::vec3 at(float t) const { return origin + t * direction; }

private:
  glm::vec3 origin;
  glm::vec3 direction;
};
