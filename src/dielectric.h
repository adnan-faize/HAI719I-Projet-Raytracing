#pragma once

#include "intersection.h"
#include "material.h"
#include "utils.h"
#include <cmath>
#include <glm/ext/vector_float3.hpp>
#include <glm/geometric.hpp>
#include <glm/glm.hpp>

class Dielectric : public Material {
private:
  float m_refraction_index;

public:
  Dielectric(float refraction_index) : m_refraction_index(refraction_index) {}

  bool scatter(const Ray &ray, const Intersection &intersection,
               glm::vec3 &attenuation, Ray &scattered) const override {
    attenuation = glm::vec3(1.f);

    glm::vec3 unit_dir = glm::normalize(ray.direction());
    glm::vec3 n = glm::normalize(intersection.normal);

    float eta;
    if (glm::dot(unit_dir, n) < 0.f) {
      eta = 1.f / m_refraction_index;
    } else {
      n = -n;
      eta = m_refraction_index;
    }

    glm::vec3 refracted = glm::refract(unit_dir, n, eta);

    if (glm::dot(refracted, refracted) < 1e-8f) {
      refracted = glm::reflect(unit_dir, n);
    }

    // Offset the origin slightly to avoid self-intersection.
    glm::vec3 origin = intersection.position + 1e-4f * n;

    scattered = Ray(origin, glm::normalize(refracted));
    return true;
  }
};
