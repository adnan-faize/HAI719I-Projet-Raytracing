#pragma once

#include "intersection.h"
#include "material.h"
#include "utils.h"
#include <glm/ext/quaternion_geometric.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/geometric.hpp>

class Metal : public Material {
private:
  glm::vec3 m_albedo;

public:
  Metal(const glm::vec3 &albedo) : m_albedo(albedo) {}

  bool scatter(const Ray &ray, const Intersection &intersection,
               glm::vec3 &attenuation, Ray &scattered) const override {
    auto reflected = glm::reflect(ray.direction(), intersection.normal);
    scattered = Ray(intersection.position, reflected);
    attenuation = m_albedo;
    return true;
  }
};
