#pragma once

#include "intersection.h"
#include "material.h"
#include "texture.h"
#include "utils.h"
#include <glm/ext/quaternion_geometric.hpp>
#include <glm/ext/vector_float3.hpp>
#include <memory>

class Lambertian : public Material {
private:
  std::shared_ptr<Texture> m_texture;

public:
  explicit Lambertian(const glm::vec3 &albedo)
      : m_texture(std::make_shared<SolidColor>(albedo)) {}

  explicit Lambertian(std::shared_ptr<Texture> texture)
      : m_texture(std::move(texture)) {}

  bool isDiffuse() const override { return true; }
  glm::vec3 albedo(glm::vec2 uv, const glm::vec3 &position) const override {
    return m_texture->value(uv, position);
  }

  bool scatter(const Ray &ray, const Intersection &intersection,
               glm::vec3 &attenuation, Ray &scattered) const override {
    auto scatter_direction = intersection.normal + random_unit_vector();

    if (glm::length(scatter_direction) < 1e-8) {
      scatter_direction = intersection.normal;
    }

    scattered = Ray(intersection.position, scatter_direction);
    attenuation = m_texture->value(intersection.uv, intersection.position);
    return true;
  }
};
