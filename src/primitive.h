#pragma once

#include "intersection.h"
#include "ray.h"
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <memory>
#include <vector>
#include <memory>

class Primitive {
private:
  std::shared_ptr<Material> m_material;

protected:
  glm::mat4 m_localToWorld{1.f};
  glm::mat4 m_worldToLocal{1.f};
  glm::mat3 m_normalMatrix{1.f};

  Ray toLocalRay(const Ray &worldRay) const {
    glm::vec3 localOrigin =
        glm::vec3(m_worldToLocal * glm::vec4(worldRay.origin(), 1.f));
    glm::vec3 localDir =
        glm::vec3(m_worldToLocal * glm::vec4(worldRay.direction(), 0.f));
    return Ray(localOrigin, localDir);
  }

  void toWorldIntersection(const Ray &worldRay, float localT,
                           const glm::vec3 &localNormal,
                           Intersection &intersection) const {
    intersection.distance = localT;
    intersection.position = worldRay.at(localT);
    intersection.normal = glm::normalize(m_normalMatrix * localNormal);
    intersection.material = m_material;
  }

public:
  Primitive() { updateTransform(); }
  Primitive(std::shared_ptr<Material> material, const glm::mat4 modelMatrix)
      : m_localToWorld(modelMatrix),
        m_material(material) {
    updateTransform();
  }
  virtual ~Primitive() = default;

  void updateTransform() {
    m_worldToLocal = glm::inverse(m_localToWorld);
    m_normalMatrix = glm::transpose(glm::mat3(m_worldToLocal));
  }

  virtual bool intersect(const Ray &ray, float t_min, float t_max,
                         Intersection &intersection) const = 0;
};

class HittableList {
public:
  void clear() { m_objects.clear(); }
  void reserve(size_t n) { m_objects.reserve(n); }
  void add(std::unique_ptr<Primitive> object) {
    m_objects.push_back(std::move(object));
  }

  bool intersect(const Ray &ray, float t_min, float t_max,
                 Intersection &hit) const {
    Intersection tempHit;
    bool hitAnything = false;
    float closestSoFar = t_max;

    for (const auto &object : m_objects) {
      if (object->intersect(ray, t_min, closestSoFar, tempHit)) {
        hitAnything = true;
        closestSoFar = tempHit.distance;
        hit = tempHit;
      }
    }
    return hitAnything;
  }

private:
  std::vector<std::unique_ptr<Primitive>> m_objects;
};
