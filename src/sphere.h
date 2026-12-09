#pragma once

#include <glm/exponential.hpp>
#include <glm/ext/quaternion_geometric.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/glm.hpp>
#include <utility>

#include "./primitive.h"

class Sphere : public Primitive {
    public:
        Sphere(glm::vec3 origin) : Primitive(origin) {  }

        Intersection intersect(Ray& ray) override {
            // t^2 d·d + 2t d·(o-c) + ||o-c||^2 - r^2 = 0
            float a = glm::dot(ray.dir, ray.dir);
            float b = 2 * glm::dot(ray.dir, ray.origin - m_origin);
            float c = glm::pow(glm::length(ray.origin - m_origin), 2) - 1;
            float delta = glm::pow(b, 2) - 4 * a * c;

            if (delta < 0) { return { .collision = false }; }

            float t_0 = (-b - glm::sqrt(delta)) / 2 * a;
            float t_1 = (-b + glm::sqrt(delta)) / 2 * a;

            if (t_0 > t_1) std::swap(t_0, t_1);
            if (t_0 < 0) { return { .collision = false }; }

            return { .collision = true, .distance = t_0 };
        }
};
