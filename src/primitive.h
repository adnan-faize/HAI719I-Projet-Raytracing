#pragma once

#include "./ray.h"
#include "./intersection.h"
#include <glm/ext/vector_float3.hpp>

class Primitive {
    protected:
        Primitive() { m_origin = glm::vec3(0,0,0); }
        Primitive(glm::vec3 origin) { m_origin = origin; }

    public:
        glm::vec3 m_origin;
        virtual Intersection intersect(Ray& rayon) = 0;
};
