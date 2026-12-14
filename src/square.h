#pragma once

#include "primitive.h"
#include <glm/glm.hpp>

class Square : public Primitive {
public:
  Square(std::shared_ptr<Material> material, const glm::mat4 modelMatrix)
      : Primitive(material, modelMatrix) {}

  bool intersect(const Ray &ray, Intersection &intersection) const override {
    Ray localRay = toLocalRay(ray);

    if (std::abs(localRay.direction().z) < 1e-6f) {
      return false;
    }

    float t = -localRay.origin().z / localRay.direction().z;
    if (t < 1e-4f) {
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
