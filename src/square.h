#pragma once

#include "./primitive.h"
#include <glm/ext/vector_float3.hpp>

class Square : public Primitive {
    private:
        glm::vec3 m_normal;

    public:
        Square(glm::vec3 origin) : Primitive(origin) {  }

        Intersection intersect(Ray& ray) {


            return { .collision = false, .distance = 0.f };
        }
};
