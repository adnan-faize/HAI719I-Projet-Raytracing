#pragma once

#include "primitive.h"
#include <glm/glm.hpp>

class Square : public Primitive {
public:
  Square(glm::vec3 &origin) : Primitive(origin) {}
  bool intersect(const Ray &ray, Intersection &intersection) const override { return false;}
};
