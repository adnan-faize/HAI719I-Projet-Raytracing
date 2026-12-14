#pragma once

#include "primitive.h"
#include <algorithm>
#include <glm/glm.hpp>

class Sphere : public Primitive {
public:
  Sphere(std::shared_ptr<Material> material, const glm::vec3 &origin,
         const glm::vec3 &rotation = glm::vec3(0.f),
         const glm::vec3 &size = glm::vec3(1.f))
      : Primitive(material, origin, rotation, size) {}

  bool intersect(const Ray &ray, Intersection &intersection) const override {
    Ray localRay = toLocalRay(ray);

    // Standard unit-sphere intersection at origin (0,0,0) with radius 1
    float a = glm::dot(localRay.direction(), localRay.direction());
    float b = 2.f * glm::dot(localRay.direction(), localRay.origin());
    float c = glm::dot(localRay.origin(), localRay.origin()) - 1.f;
    float delta = (b * b) - (4.f * a * c);

    if (delta < 0.f) {
      return false;
    }

    float t_0 = (-b - glm::sqrt(delta)) / (2.f * a);
    float t_1 = (-b + glm::sqrt(delta)) / (2.f * a);

    if (t_0 > t_1)
      std::swap(t_0, t_1);
    if (t_0 < 1e-4f) {
      t_0 = t_1; // Handle rays starting inside the sphere
      if (t_0 < 1e-4f)
        return false;
    }

    glm::vec3 localHit = localRay.at(t_0);
    // For a unit sphere at (0,0,0), the surface normal equals the hit point
    toWorldIntersection(ray, t_0, localHit, intersection);

    return true;
  }
};
