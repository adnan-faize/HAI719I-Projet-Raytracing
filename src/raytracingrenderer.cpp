#include "raytracingrenderer.h"
#include "imagergb.h"
#include "intersection.h"
#include "objectinstance.h"
#include "primitive.h"
#include "sphere.h"
#include "square.h"
#include "trackballcamera.h"
#include <cstdio>
#include <glm/ext/quaternion_geometric.hpp>
#include <glm/ext/vector_float3.hpp>


RayTracingRenderer::RayTracingRenderer()
{

}

ImageRGB& RayTracingRenderer::renderScene() {
    const int width = 1600;
    const int height = 900;
    ImageRGB* image = new ImageRGB(width, height);

    for (size_t i = 0; i < width; i++) {
        float x = (float)i / (float)width;
        for (size_t j = 0; j < height; j++) {
            float y = (float)j / (float)(height);

            Ray ray = {
                .origin = m_camera.cameraPlanPoint(x, y),
                .dir = glm::normalize(ray.origin - m_camera.position())
            };

            Intersection intersection = { .collision = false, .distance = -1.f };

            for (Primitive* primitive : m_primitives) {
                Intersection inter = primitive->intersect(ray);
                printf("%d, %f\n", inter.collision, inter.distance);
                if (inter.collision && inter.distance < intersection.distance) { intersection = inter; }
            }

            glm::vec3 color = glm::vec3(0,0,0);
            if (intersection.collision) { color = glm::vec3(1.f, 1.f, 1.f); }
            image->pixel(i, j) = color;
        }
    }

    return *image;
}

void RayTracingRenderer::uploadScene(const Scene& scene) {
    m_camera = scene.camera();

    for (ObjectInstance instance : scene.objectInstances()) {
        switch (instance.primitiveInfo()) {
            case ObjectInstance::Sphere:
                m_primitives.push_back(new Sphere(instance.translation()));
                printf("const char *__restrict format, ...\n");
                break;
            case ObjectInstance::Square:
                m_primitives.push_back(new Square(instance.translation()));
                printf("const char *__restrict format, ...2\n");
                break;
            default:
                printf("const char *__restrict format, ...3\n");
                break;
        }
    }
}
