#pragma once

#include "intersection.h"
#include "ray.h"
#include <glm/ext/vector_float3.hpp>
class Material {
public:
  virtual ~Material() = default;

  virtual glm::vec3 emitted(glm::vec2 uv, const glm::vec3 &position) const {
    return glm::vec3(0.f);
  }
  virtual bool scatter(const Ray &ray, const Intersection &intersection,
                       glm::vec3 &attenuation, Ray &scattered) const {
    return false;
  }
};
