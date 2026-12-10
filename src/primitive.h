#pragma once

#include "intersection.h"
#include "ray.h"
#include <glm/glm.hpp>

class Primitive {
protected:
  Primitive() { m_origin = glm::vec3(0.f, 0.f, 0.f); }
  Primitive(glm::vec3 &origin) : m_origin(origin) {}

public:
  virtual ~Primitive() = default;

  glm::vec3 m_origin;
  virtual bool intersect(const Ray &ray, Intersection &intersection) const = 0;
};
