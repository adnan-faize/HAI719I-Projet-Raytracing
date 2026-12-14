#pragma once

#include "intersection.h"
#include "material.h"
#include "utils.h"
#include <glm/ext/quaternion_geometric.hpp>
#include <glm/ext/vector_float3.hpp>

class DiffuseLight : public Material {
private:
  glm::vec3 m_albedo;

public:
  DiffuseLight(const glm::vec3 &albedo) : m_albedo(albedo) {}

  bool scatter(const Ray &ray, const Intersection &intersection,
               glm::vec3 &attenuation, Ray &scattered) const override {
    auto scatter_direction = intersection.normal + random_unit_vector();

    if (glm::length(scatter_direction) < 1e-8) {
      scatter_direction = intersection.normal;
    }

    scattered = Ray(intersection.position, scatter_direction);
    attenuation = m_albedo;
    return true;
  }
};
