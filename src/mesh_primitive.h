#pragma once

#include "intersection.h"
#include "material.h"
#include "mesh.h"
#include "primitive.h"
#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>
#include <limits>
#include <memory>
#include <numeric>
#include <vector>

class MeshPrimitive : public Primitive {
public:
  MeshPrimitive(std::shared_ptr<Material> material, const glm::mat4 &modelMatrix,
                const Mesh &mesh, AccelMode mode = AccelMode::BVH)
      : Primitive(material, modelMatrix), m_positions(mesh.positions()),
        m_normals(mesh.normals()), m_triangles(mesh.triangles()), m_mode(mode) {
    m_triIndices.resize(m_triangles.size());
    std::iota(m_triIndices.begin(), m_triIndices.end(), 0);

    for (const auto &p : m_positions) {
      m_bounds.expand(p);
    }

    if ((m_mode == AccelMode::BVH || m_mode == AccelMode::BVH_SAH) &&
        !m_triangles.empty()) {
      buildBVH(0, m_triIndices.size());
    } else if (m_mode == AccelMode::KDTree && !m_triangles.empty()) {
      buildKDTree(m_triIndices, m_bounds, 0);
    }
  }

  bool intersect(const Ray &ray, float t_min, float t_max,
                 Intersection &intersection) const override {
    if (m_triangles.empty())
      return false;

    Ray localRay = toLocalRay(ray);
    if (!m_bounds.hit(localRay, t_min, t_max))
      return false;

    float bestT = t_max;
    float bestU = 0.f, bestV = 0.f;
    int bestTri = -1;

    if ((m_mode == AccelMode::BVH || m_mode == AccelMode::BVH_SAH) &&
        !m_bvhNodes.empty()) {
      intersectBVH(0, localRay, t_min, bestT, bestU, bestV, bestTri);
    } else if (m_mode == AccelMode::KDTree && !m_kdNodes.empty()) {
      intersectKDTree(0, localRay, t_min, bestT, bestU, bestV, bestTri);
    } else {
      for (size_t i = 0; i < m_triangles.size(); ++i) {
        float t, u, v;
        if (intersectTriangle(localRay, static_cast<int>(i), t_min, bestT, t, u,
                              v)) {
          bestT = t;
          bestU = u;
          bestV = v;
          bestTri = static_cast<int>(i);
        }
      }
    }

    if (bestTri < 0)
      return false;

    const Triangle &tri = m_triangles[bestTri];
    glm::vec3 localNormal;
    if (m_normals.size() == m_positions.size()) {
      float w = 1.f - bestU - bestV;
      localNormal = glm::normalize(w * m_normals[tri[0]] +
                                   bestU * m_normals[tri[1]] +
                                   bestV * m_normals[tri[2]]);
    } else {
      const glm::vec3 &p0 = m_positions[tri[0]];
      const glm::vec3 &p1 = m_positions[tri[1]];
      const glm::vec3 &p2 = m_positions[tri[2]];
      localNormal = glm::normalize(glm::cross(p1 - p0, p2 - p0));
    }

    toWorldIntersection(ray, bestT, localNormal, intersection);
    glm::vec3 localHit = localRay.at(bestT);
    intersection.uv = glm::vec2(localHit.x * 0.5f, localHit.z * 0.5f);
    return true;
  }

  AABB boundingBox() const override {
    return transformAABB(m_bounds, m_localToWorld);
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
    std::vector<int> triIndices;
  };

  static constexpr size_t kLeafSize = 4;
  static constexpr int kMaxKDDepth = 20;

  std::vector<glm::vec3> m_positions;
  std::vector<glm::vec3> m_normals;
  std::vector<Triangle> m_triangles;
  std::vector<int> m_triIndices;
  AABB m_bounds;
  AccelMode m_mode;
  std::vector<BVHNode> m_bvhNodes;
  std::vector<KDNode> m_kdNodes;

  AABB triangleBounds(int triIdx) const {
    const Triangle &tri = m_triangles[triIdx];
    AABB box;
    box.expand(m_positions[tri[0]]);
    box.expand(m_positions[tri[1]]);
    box.expand(m_positions[tri[2]]);
    return box;
  }

  glm::vec3 triangleCentroid(int triIdx) const {
    const Triangle &tri = m_triangles[triIdx];
    return (m_positions[tri[0]] + m_positions[tri[1]] + m_positions[tri[2]]) /
           3.f;
  }

  bool intersectTriangle(const Ray &ray, int triIdx, float tMin, float tMax,
                         float &outT, float &outU, float &outV) const {
    const Triangle &tri = m_triangles[triIdx];
    const glm::vec3 &v0 = m_positions[tri[0]];
    const glm::vec3 &v1 = m_positions[tri[1]];
    const glm::vec3 &v2 = m_positions[tri[2]];

    glm::vec3 e1 = v1 - v0;
    glm::vec3 e2 = v2 - v0;
    glm::vec3 pvec = glm::cross(ray.direction(), e2);
    float det = glm::dot(e1, pvec);
    if (std::abs(det) < 1e-8f)
      return false;

    float invDet = 1.f / det;
    glm::vec3 tvec = ray.origin() - v0;
    float u = glm::dot(tvec, pvec) * invDet;
    if (u < 0.f || u > 1.f)
      return false;

    glm::vec3 qvec = glm::cross(tvec, e1);
    float v = glm::dot(ray.direction(), qvec) * invDet;
    if (v < 0.f || u + v > 1.f)
      return false;

    float t = glm::dot(e2, qvec) * invDet;
    if (t < tMin || t > tMax)
      return false;

    outT = t;
    outU = u;
    outV = v;
    return true;
  }

  int buildBVH(size_t start, size_t end) {
    int nodeIdx = static_cast<int>(m_bvhNodes.size());
    m_bvhNodes.emplace_back();

    AABB box;
    for (size_t i = start; i < end; ++i) {
      box.expand(triangleBounds(m_triIndices[i]));
    }
    m_bvhNodes[nodeIdx].box = box;

    size_t count = end - start;
    if (count <= kLeafSize) {
      m_bvhNodes[nodeIdx].start = start;
      m_bvhNodes[nodeIdx].count = count;
      return nodeIdx;
    }

    size_t mid = start + count / 2;
    if (m_mode == AccelMode::BVH_SAH) {
      constexpr int kBins = 12;
      float bestCost = std::numeric_limits<float>::max();
      int bestAxis = box.longestAxis();
      float bestSplit = box.centroid()[bestAxis];

      AABB centroidBox;
      for (size_t i = start; i < end; ++i) {
        centroidBox.expand(triangleCentroid(m_triIndices[i]));
      }

      for (int axis = 0; axis < 3; ++axis) {
        float cMin = centroidBox.min[axis];
        float cMax = centroidBox.max[axis];
        if (cMax - cMin < 1e-6f)
          continue;

        AABB binBoxes[kBins];
        size_t binCounts[kBins] = {};
        float scale = static_cast<float>(kBins) / (cMax - cMin);

        for (size_t i = start; i < end; ++i) {
          int triIdx = m_triIndices[i];
          int b = std::clamp(
              static_cast<int>((triangleCentroid(triIdx)[axis] - cMin) * scale),
              0, kBins - 1);
          binCounts[b]++;
          binBoxes[b].expand(triangleBounds(triIdx));
        }

        AABB leftBoxes[kBins - 1], rightBoxes[kBins - 1];
        size_t leftCounts[kBins - 1], rightCounts[kBins - 1];
        AABB curLeft, curRight;
        size_t curLeftCount = 0, curRightCount = 0;

        for (int i = 0; i < kBins - 1; ++i) {
          curLeft.expand(binBoxes[i]);
          curLeftCount += binCounts[i];
          leftBoxes[i] = curLeft;
          leftCounts[i] = curLeftCount;

          int ri = kBins - 1 - i;
          curRight.expand(binBoxes[ri]);
          curRightCount += binCounts[ri];
          rightBoxes[ri - 1] = curRight;
          rightCounts[ri - 1] = curRightCount;
        }

        for (int i = 0; i < kBins - 1; ++i) {
          if (leftCounts[i] == 0 || rightCounts[i] == 0)
            continue;
          float cost = leftCounts[i] * leftBoxes[i].surfaceArea() +
                       rightCounts[i] * rightBoxes[i].surfaceArea();
          if (cost < bestCost) {
            bestCost = cost;
            bestAxis = axis;
            bestSplit = cMin + (i + 1) * (cMax - cMin) / kBins;
          }
        }
      }

      auto midIt = std::partition(
          m_triIndices.begin() + start, m_triIndices.begin() + end,
          [&](int idx) { return triangleCentroid(idx)[bestAxis] < bestSplit; });
      mid = static_cast<size_t>(midIt - m_triIndices.begin());
      if (mid == start || mid == end) {
        mid = start + count / 2;
        std::nth_element(m_triIndices.begin() + start, m_triIndices.begin() + mid,
                         m_triIndices.begin() + end, [&](int a, int b) {
                           return triangleCentroid(a)[bestAxis] <
                                  triangleCentroid(b)[bestAxis];
                         });
      }
    } else {
      int axis = box.longestAxis();
      std::nth_element(m_triIndices.begin() + start, m_triIndices.begin() + mid,
                       m_triIndices.begin() + end, [&](int a, int b) {
                         return triangleCentroid(a)[axis] <
                                triangleCentroid(b)[axis];
                       });
    }

    int left = buildBVH(start, mid);
    int right = buildBVH(mid, end);
    m_bvhNodes[nodeIdx].left = left;
    m_bvhNodes[nodeIdx].right = right;
    return nodeIdx;
  }

  void intersectBVH(int, const Ray &ray, float tMin, float &bestT,
                    float &bestU, float &bestV, int &bestTri) const {
    glm::vec3 invDir = 1.0f / ray.direction();
    int stack[64];
    int sp = 0;
    float rootT;
    if (!m_bvhNodes[0].box.hitFast(ray.origin(), invDir, tMin, bestT, rootT))
      return;
    stack[sp++] = 0;

    while (sp > 0) {
      const BVHNode &node = m_bvhNodes[stack[--sp]];
      if (node.count > 0) {
        for (size_t i = 0; i < node.count; ++i) {
          int triIdx = m_triIndices[node.start + i];
          float t, u, v;
          if (intersectTriangle(ray, triIdx, tMin, bestT, t, u, v)) {
            bestT = t;
            bestU = u;
            bestV = v;
            bestTri = triIdx;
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
  }

  int buildKDTree(const std::vector<int> &tris, const AABB &box, int depth) {
    int nodeIdx = static_cast<int>(m_kdNodes.size());
    m_kdNodes.emplace_back();
    m_kdNodes[nodeIdx].box = box;

    if (tris.size() <= kLeafSize || depth >= kMaxKDDepth) {
      m_kdNodes[nodeIdx].triIndices = tris;
      return nodeIdx;
    }

    int axis = box.longestAxis();
    float split = 0.5f * (box.min[axis] + box.max[axis]);

    std::vector<int> leftTris, rightTris;
    leftTris.reserve(tris.size());
    rightTris.reserve(tris.size());

    for (int triIdx : tris) {
      AABB tb = triangleBounds(triIdx);
      if (tb.min[axis] <= split)
        leftTris.push_back(triIdx);
      if (tb.max[axis] >= split)
        rightTris.push_back(triIdx);
    }

    if (leftTris.size() == tris.size() && rightTris.size() == tris.size()) {
      m_kdNodes[nodeIdx].triIndices = tris;
      return nodeIdx;
    }

    AABB leftBox = box;
    leftBox.max[axis] = split;
    AABB rightBox = box;
    rightBox.min[axis] = split;

    m_kdNodes[nodeIdx].axis = axis;
    m_kdNodes[nodeIdx].split = split;
    int left = buildKDTree(leftTris, leftBox, depth + 1);
    int right = buildKDTree(rightTris, rightBox, depth + 1);
    m_kdNodes[nodeIdx].left = left;
    m_kdNodes[nodeIdx].right = right;
    return nodeIdx;
  }

  void intersectKDTree(int nodeIdx, const Ray &ray, float tMin, float &bestT,
                       float &bestU, float &bestV, int &bestTri) const {
    const KDNode &node = m_kdNodes[nodeIdx];
    if (!node.box.hit(ray, tMin, bestT))
      return;

    if (node.left < 0 && node.right < 0) {
      for (int triIdx : node.triIndices) {
        float t, u, v;
        if (intersectTriangle(ray, triIdx, tMin, bestT, t, u, v)) {
          bestT = t;
          bestU = u;
          bestV = v;
          bestTri = triIdx;
        }
      }
      return;
    }

    int axis = node.axis;
    float dirAxis = ray.direction()[axis];
    float orgAxis = ray.origin()[axis];

    int nearChild = (orgAxis < node.split) ? node.left : node.right;
    int farChild = (orgAxis < node.split) ? node.right : node.left;

    if (std::abs(dirAxis) < 1e-8f) {
      intersectKDTree(nearChild, ray, tMin, bestT, bestU, bestV, bestTri);
      return;
    }

    float tSplit = (node.split - orgAxis) / dirAxis;
    if (tSplit < 0.f) {
      intersectKDTree(nearChild, ray, tMin, bestT, bestU, bestV, bestTri);
    } else {
      intersectKDTree(nearChild, ray, tMin, bestT, bestU, bestV, bestTri);
      if (tSplit <= bestT) {
        intersectKDTree(farChild, ray, tMin, bestT, bestU, bestV, bestTri);
      }
    }
  }
};
