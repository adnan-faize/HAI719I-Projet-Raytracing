#pragma once

#include "intersection.h"
#include "ray.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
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
  Primitive(std::shared_ptr<Material> material, const glm::vec3 &origin,
            const glm::vec3 &rotation = glm::vec3(0.f),
            const glm::vec3 &size = glm::vec3(1.f))
      : m_origin(origin), m_rotation(rotation), m_size(size),
        m_material(material) {
    updateTransform();
  }
  virtual ~Primitive() = default;

  glm::vec3 m_origin{0.f};
  glm::vec3 m_rotation{0.f};
  glm::vec3 m_size{1.f};

  void updateTransform() {
    glm::mat4 transform = glm::translate(glm::mat4(1.f), m_origin);
    transform *= glm::mat4_cast(glm::quat(m_rotation));
    transform = glm::scale(transform, m_size);

    m_localToWorld = transform;
    m_worldToLocal = glm::inverse(transform);
    m_normalMatrix = glm::transpose(glm::mat3(m_worldToLocal));
  }

  virtual bool intersect(const Ray &ray, Intersection &intersection) const = 0;
};
