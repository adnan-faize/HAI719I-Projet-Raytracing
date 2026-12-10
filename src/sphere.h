#pragma once

#include "primitive.h"
#include <glm/glm.hpp>

class Sphere : public Primitive {
public:
  Sphere(glm::vec3 &origin) : Primitive(origin) {}

  bool intersect(const Ray &ray, Intersection &intersection) const override {
    float a = glm::dot(ray.direction(), ray.direction());
    float b = 2 * glm::dot(ray.direction(), ray.origin() - m_origin);
    float c = glm::dot(ray.origin() - m_origin, ray.origin() - m_origin) - 1.f;
    float delta = (b * b) - (4.f * a * c);

    if (delta < 0.f) {
      return false;
    }

    float t_0 = (-b - glm::sqrt(delta)) / (2.f * a);
    float t_1 = (-b + glm::sqrt(delta)) / (2.f * a);

    if (t_0 > t_1)
      std::swap(t_0, t_1);
    if (t_0 < 0.f) {
      return false;
    }

    intersection.distance = t_0;
    intersection.position = ray.at(intersection.distance);
    intersection.normal = intersection.position - m_origin;

    return true;
  }
};
