#include "raytracingrenderer.h"
#include "imagergb.h"
#include "intersection.h"
#include "sphere.h"
#include "square.h"

RayTracingRenderer::RayTracingRenderer() {}

ImageRGB RayTracingRenderer::renderScene() {
  const int width = 1600;
  const int height = 900;
  ImageRGB image(width, height);

  for (size_t w = 0; w < width; w++) {
    float x = (float)w / (float)width;
    for (size_t h = 0; h < height; h++) {
      float y = (float)h / (float)height;

      Ray ray(m_camera.cameraPlanPoint(x, y),
              m_camera.cameraPlanPoint(x, y) - m_camera.position());
      Intersection intersection;

      glm::vec3 unit_direction = glm::normalize(ray.direction());
      float a = 0.5 * (unit_direction.y + 1.0);
      image.pixel(w, h) = (1.f - a) * glm::vec3(1.0, 1.0, 1.0) +
                          a * glm::vec3(0.5, 0.7, 1.0);

      for (auto &primitive : m_primitives) {
        if (primitive->intersect(ray, intersection)) {
          image.pixel(w, h) =
              0.5f * intersection.normal + glm::vec3(1.f, 1.f, 1.f);
        }
      }
    }
  }

  return image;
}

void RayTracingRenderer::uploadScene(const Scene &scene) {
  m_camera = scene.camera();
  m_primitives.clear();
  m_primitives.reserve(scene.objectInstances().size());

  for (const auto &instance : scene.objectInstances()) {
    switch (instance.primitiveInfo()) {
    case ObjectInstance::Mesh:
      break;
    case ObjectInstance::Sphere:
      m_primitives.push_back(new Sphere(instance.translation()));
      break;
    case ObjectInstance::Square:
      m_primitives.push_back(new Square(instance.translation()));
      break;
    }
  }
}
