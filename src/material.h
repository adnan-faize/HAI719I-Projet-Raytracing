#pragma once

#include "intersection.h"
#include "ray.h"
#include "texture.h"
#include "utils.h"
#include <glm/ext/vector_float3.hpp>
#include <memory>

class Material {
public:
  virtual ~Material() = default;

  virtual glm::vec3 emitted(glm::vec2 uv, const glm::vec3 &position) const {
    return glm::vec3(0.f);
  }
  virtual bool isDiffuse() const { return false; }
  virtual glm::vec3 albedo(glm::vec2, const glm::vec3 &) const {
    return glm::vec3(0.75f);
  }
  virtual bool scatter(const Ray &ray, const Intersection &intersection,
                       glm::vec3 &attenuation, Ray &scattered) const {
    return false;
  }
  virtual bool scatterDeterministic(const Ray &ray,
                                    const Intersection &intersection,
                                    glm::vec3 &attenuation1, Ray &ray1,
                                    glm::vec3 &attenuation2, Ray &ray2,
                                    bool &hasSecondRay) const {
    hasSecondRay = false;
    return scatter(ray, intersection, attenuation1, ray1);
  }
};

class DiffuseLight : public Material {
public:
  explicit DiffuseLight(const glm::vec3 &emit)
      : m_texture(std::make_shared<SolidColor>(emit)) {}

  explicit DiffuseLight(std::shared_ptr<Texture> texture)
      : m_texture(std::move(texture)) {}

  glm::vec3 emitted(glm::vec2 uv, const glm::vec3 &position) const override {
    return m_texture->value(uv, position);
  }

private:
  std::shared_ptr<Texture> m_texture;
};
