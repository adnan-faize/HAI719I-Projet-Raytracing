#pragma once

#include "primitive.h"
#include <glm/glm.hpp>

class Square : public Primitive {
private:
  glm::vec3 m_halfSize;
  glm::mat4 m_worldToLocal;
  glm::mat4 m_localToWorld;
  glm::mat3 m_normalMatrix;

public:
  Square(const glm::vec3 &origin, const glm::vec3 &rotation = glm::vec3(0.f),
         const glm::vec3 &size = glm::vec3(1.f))
      : Primitive(origin, rotation, size) {}

  bool intersect(const Ray &ray, Intersection &intersection) const override {
    Ray localRay = toLocalRay(ray);

    if (std::abs(localRay.direction().z) < 1e-6f) {
      return false;
    }

    float t = -localRay.origin().z / localRay.direction().z;
    if (t < 0.f) {
      return false;
    }

    // Check against unit bounds [-0.5, 0.5]
    glm::vec3 localHit = localRay.at(t);
    if (std::abs(localHit.x) > 0.5f || std::abs(localHit.y) > 0.5f) {
      return false;
    }

    glm::vec3 localNormal = (localRay.direction().z < 0.f)
                                ? glm::vec3(0.f, 0.f, 1.f)
                                : glm::vec3(0.f, 0.f, -1.f);

    toWorldIntersection(ray, t, localNormal, intersection);
    return true;
  }
};
