#pragma once

#include "intersection.h"
#include "ray.h"
#include <glm/ext/matrix_float4x4.hpp>
#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <limits>
#include <memory>
#include <numeric>
#include <vector>

struct AABB {
  glm::vec3 min{std::numeric_limits<float>::max()};
  glm::vec3 max{-std::numeric_limits<float>::max()};

  void expand(const glm::vec3 &p) {
    min = glm::min(min, p);
    max = glm::max(max, p);
  }

  void expand(const AABB &other) {
    min = glm::min(min, other.min);
    max = glm::max(max, other.max);
  }

  glm::vec3 centroid() const { return 0.5f * (min + max); }

  float surfaceArea() const {
    glm::vec3 d = max - min;
    return 2.f * (d.x * d.y + d.y * d.z + d.z * d.x);
  }

  int longestAxis() const {
    glm::vec3 d = max - min;
    if (d.x >= d.y && d.x >= d.z)
      return 0;
    if (d.y >= d.z)
      return 1;
    return 2;
  }

  bool hit(const Ray &ray, float tMin, float tMax) const {
    glm::vec3 invDir = 1.0f / ray.direction();
    float dummy;
    return hitFast(ray.origin(), invDir, tMin, tMax, dummy);
  }

  bool hitFast(const glm::vec3 &origin, const glm::vec3 &invDir, float tMin,
               float tMax, float &outTMin) const {
    for (int a = 0; a < 3; ++a) {
      float t0 = (min[a] - origin[a]) * invDir[a];
      float t1 = (max[a] - origin[a]) * invDir[a];
      if (invDir[a] < 0.0f)
        std::swap(t0, t1);
      tMin = std::max(tMin, t0);
      tMax = std::min(tMax, t1);
      if (tMax < tMin)
        return false;
    }
    outTMin = tMin;
    return true;
  }
};

enum class AccelMode { None, BVH, BVH_SAH, KDTree };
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
      : m_material(std::move(material)),
        m_localToWorld(modelMatrix) {
    updateTransform();
  }
  virtual ~Primitive() = default;

  void updateTransform() {
    m_worldToLocal = glm::inverse(m_localToWorld);
    m_normalMatrix = glm::transpose(glm::mat3(m_worldToLocal));
  }

  virtual bool intersect(const Ray &ray, float t_min, float t_max,
                         Intersection &intersection) const = 0;
  virtual AABB boundingBox() const = 0;

protected:
  static AABB transformAABB(const AABB &localBox, const glm::mat4 &m) {
    AABB worldBox;
    for (int ix = 0; ix < 2; ++ix) {
      for (int iy = 0; iy < 2; ++iy) {
        for (int iz = 0; iz < 2; ++iz) {
          glm::vec3 corner(ix ? localBox.max.x : localBox.min.x,
                           iy ? localBox.max.y : localBox.min.y,
                           iz ? localBox.max.z : localBox.min.z);
          worldBox.expand(glm::vec3(m * glm::vec4(corner, 1.f)));
        }
      }
    }
    return worldBox;
  }
};

class HittableList {
public:
  void clear() {
    m_objects.clear();
    m_indices.clear();
    m_bvhNodes.clear();
    m_kdNodes.clear();
  }
  void reserve(size_t n) { m_objects.reserve(n); }
  void add(std::unique_ptr<Primitive> object) {
    m_objects.push_back(std::move(object));
  }

  void buildAccel(AccelMode mode = AccelMode::BVH) {
    m_mode = mode;
    m_bvhNodes.clear();
    m_kdNodes.clear();
    if (m_objects.empty() || m_mode == AccelMode::None)
      return;

    m_indices.resize(m_objects.size());
    std::iota(m_indices.begin(), m_indices.end(), 0);

    if (m_mode == AccelMode::BVH) {
      buildBVH(0, m_indices.size());
    } else if (m_mode == AccelMode::KDTree) {
      AABB worldBox;
      for (const auto &obj : m_objects)
        worldBox.expand(obj->boundingBox());
      buildKDTree(m_indices, worldBox, 0);
    }
  }

  bool intersect(const Ray &ray, float t_min, float t_max,
                 Intersection &hit) const {
    if (m_mode == AccelMode::BVH && !m_bvhNodes.empty()) {
      float bestT = t_max;
      return intersectBVH(0, ray, t_min, bestT, hit);
    }
    if (m_mode == AccelMode::KDTree && !m_kdNodes.empty()) {
      float bestT = t_max;
      return intersectKDTree(0, ray, t_min, bestT, hit);
    }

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

  bool anyHit(const Ray &ray, float t_min, float t_max) const {
    if (m_mode == AccelMode::BVH && !m_bvhNodes.empty()) {
      glm::vec3 invDir = 1.0f / ray.direction();
      int stack[64];
      int sp = 0;
      stack[sp++] = 0;
      Intersection temp;
      while (sp > 0) {
        const BVHNode &node = m_bvhNodes[stack[--sp]];
        float dummy;
        if (!node.box.hitFast(ray.origin(), invDir, t_min, t_max, dummy))
          continue;
        if (node.count > 0) {
          for (size_t i = 0; i < node.count; ++i) {
            if (m_objects[m_indices[node.start + i]]->intersect(ray, t_min,
                                                                t_max, temp))
              return true;
          }
        } else {
          stack[sp++] = node.left;
          stack[sp++] = node.right;
        }
      }
      return false;
    }

    Intersection tempHit;
    for (const auto &object : m_objects) {
      if (object->intersect(ray, t_min, t_max, tempHit))
        return true;
    }
    return false;
  }

private:
  struct BVHNode {
    AABB box;
    int left = -1;
    int right = -1;
    size_t start = 0;
    size_t count = 0;
  };

  struct KDNode {
    AABB box;
    int axis = 0;
    float split = 0.f;
    int left = -1;
    int right = -1;
    std::vector<int> objIndices;
  };

  static constexpr size_t kLeafSize = 2;
  static constexpr int kMaxKDDepth = 16;

  std::vector<std::unique_ptr<Primitive>> m_objects;
  std::vector<int> m_indices;
  AccelMode m_mode = AccelMode::None;
  std::vector<BVHNode> m_bvhNodes;
  std::vector<KDNode> m_kdNodes;

  int buildBVH(size_t start, size_t end) {
    int nodeIdx = static_cast<int>(m_bvhNodes.size());
    m_bvhNodes.emplace_back();

    AABB box;
    for (size_t i = start; i < end; ++i)
      box.expand(m_objects[m_indices[i]]->boundingBox());
    m_bvhNodes[nodeIdx].box = box;

    size_t count = end - start;
    if (count <= kLeafSize) {
      m_bvhNodes[nodeIdx].start = start;
      m_bvhNodes[nodeIdx].count = count;
      return nodeIdx;
    }

    int axis = box.longestAxis();
    size_t mid = start + count / 2;
    std::nth_element(m_indices.begin() + start, m_indices.begin() + mid,
                     m_indices.begin() + end, [&](int a, int b) {
                       return m_objects[a]->boundingBox().centroid()[axis] <
                              m_objects[b]->boundingBox().centroid()[axis];
                     });

    int left = buildBVH(start, mid);
    int right = buildBVH(mid, end);
    m_bvhNodes[nodeIdx].left = left;
    m_bvhNodes[nodeIdx].right = right;
    return nodeIdx;
  }

  bool intersectBVH(int, const Ray &ray, float tMin, float &bestT,
                    Intersection &hit) const {
    glm::vec3 invDir = 1.0f / ray.direction();
    int stack[64];
    int sp = 0;
    float rootT;
    if (!m_bvhNodes[0].box.hitFast(ray.origin(), invDir, tMin, bestT, rootT))
      return false;
    stack[sp++] = 0;

    bool hitAny = false;
    Intersection temp;
    while (sp > 0) {
      const BVHNode &node = m_bvhNodes[stack[--sp]];
      if (node.count > 0) {
        for (size_t i = 0; i < node.count; ++i) {
          if (m_objects[m_indices[node.start + i]]->intersect(ray, tMin, bestT,
                                                              temp)) {
            bestT = temp.distance;
            hit = temp;
            hitAny = true;
          }
        }
        continue;
      }

      float tLeft = 0.f, tRight = 0.f;
      bool hitLeft = m_bvhNodes[node.left].box.hitFast(
          ray.origin(), invDir, tMin, bestT, tLeft);
      bool hitRight = m_bvhNodes[node.right].box.hitFast(
          ray.origin(), invDir, tMin, bestT, tRight);

      if (hitLeft && hitRight) {
        if (tLeft < tRight) {
          stack[sp++] = node.right;
          stack[sp++] = node.left;
        } else {
          stack[sp++] = node.left;
          stack[sp++] = node.right;
        }
      } else if (hitLeft) {
        stack[sp++] = node.left;
      } else if (hitRight) {
        stack[sp++] = node.right;
      }
    }
    return hitAny;
  }

  int buildKDTree(const std::vector<int> &objs, const AABB &box, int depth) {
    int nodeIdx = static_cast<int>(m_kdNodes.size());
    m_kdNodes.emplace_back();
    m_kdNodes[nodeIdx].box = box;

    if (objs.size() <= kLeafSize || depth >= kMaxKDDepth) {
      m_kdNodes[nodeIdx].objIndices = objs;
      return nodeIdx;
    }

    int axis = box.longestAxis();
    float split = 0.5f * (box.min[axis] + box.max[axis]);

    std::vector<int> leftObjs, rightObjs;
    for (int idx : objs) {
      AABB b = m_objects[idx]->boundingBox();
      if (b.min[axis] <= split)
        leftObjs.push_back(idx);
      if (b.max[axis] >= split)
        rightObjs.push_back(idx);
    }

    if (leftObjs.size() == objs.size() && rightObjs.size() == objs.size()) {
      m_kdNodes[nodeIdx].objIndices = objs;
      return nodeIdx;
    }

    AABB leftBox = box;
    leftBox.max[axis] = split;
    AABB rightBox = box;
    rightBox.min[axis] = split;

    m_kdNodes[nodeIdx].axis = axis;
    m_kdNodes[nodeIdx].split = split;
    int left = buildKDTree(leftObjs, leftBox, depth + 1);
    int right = buildKDTree(rightObjs, rightBox, depth + 1);
    m_kdNodes[nodeIdx].left = left;
    m_kdNodes[nodeIdx].right = right;
    return nodeIdx;
  }

  bool intersectKDTree(int nodeIdx, const Ray &ray, float tMin, float &bestT,
                       Intersection &hit) const {
    const KDNode &node = m_kdNodes[nodeIdx];
    if (!node.box.hit(ray, tMin, bestT))
      return false;

    bool hitAny = false;
    if (node.left < 0 && node.right < 0) {
      Intersection temp;
      for (int idx : node.objIndices) {
        if (m_objects[idx]->intersect(ray, tMin, bestT, temp)) {
          bestT = temp.distance;
          hit = temp;
          hitAny = true;
        }
      }
      return hitAny;
    }

    int axis = node.axis;
    float dirAxis = ray.direction()[axis];
    float orgAxis = ray.origin()[axis];

    int nearChild = (orgAxis < node.split) ? node.left : node.right;
    int farChild = (orgAxis < node.split) ? node.right : node.left;

    if (std::abs(dirAxis) < 1e-8f)
      return intersectKDTree(nearChild, ray, tMin, bestT, hit);

    float tSplit = (node.split - orgAxis) / dirAxis;
    if (intersectKDTree(nearChild, ray, tMin, bestT, hit))
      hitAny = true;
    if (tSplit >= 0.f && tSplit <= bestT) {
      if (intersectKDTree(farChild, ray, tMin, bestT, hit))
        hitAny = true;
    }
    return hitAny;
  }
};
