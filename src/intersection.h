#pragma once

#include <glm/glm.hpp>
#include <memory>

class Material;

struct Intersection {
  glm::vec3 position;
  glm::vec3 normal;
  glm::vec2 uv{0.f};
  float distance;
  std::shared_ptr<Material> material;
};
