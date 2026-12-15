#pragma once

#include "intersection.h"
#include "material.h"
#include "primitive.h"
#include <memory>

class MeshPrimitive : public Primitive {
public:
  MeshPrimitive(std::shared_ptr<Material> material, const glm::mat4 modelMatrix)
      : Primitive(material, modelMatrix) {}

  bool intersect(const Ray &ray, float t_min, float t_max,
                 Intersection &intersection) const override {
    return false;
  }
};
