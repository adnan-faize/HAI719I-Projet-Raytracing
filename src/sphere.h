#pragma once

#include "primitive.h"
#include <algorithm>
#include <glm/glm.hpp>

class Sphere : public Primitive {
public:
  Sphere(std::shared_ptr<Material> material, const glm::mat4 modelMatrix)
      : Primitive(material, modelMatrix) {}

  bool intersect(const Ray &ray, float t_min, float t_max,
                 Intersection &intersection) const override {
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
    float root = t_0;
    if (root < t_min || root > t_max) {
      root = t_1; // Handle rays starting inside the sphere
      if (root < t_min || root > t_max)
        return false;
    }

    glm::vec3 localHit = localRay.at(root);
    // For a unit sphere at (0,0,0), the surface normal equals the hit point
    toWorldIntersection(ray, root, localHit, intersection);

    return true;
  }
};
