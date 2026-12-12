#include "raytracingrenderer.h"
#include "imagergb.h"
#include "intersection.h"
#include "ray.h"
#include "sphere.h"
#include "square.h"
#include <limits>

RayTracingRenderer::RayTracingRenderer() {}

glm::vec3 RayTracingRenderer::rayColor(bool hit, const Ray &ray,
                                       const Intersection &intersection) {
  if (hit) {
    return 0.5f * (intersection.normal + glm::vec3(1.f));
  }
  float a = 0.5 * (glm::normalize(ray.direction()).y + 1.0);
  return (1.f - a) * glm::vec3(1.0, 1.0, 1.0) + a * glm::vec3(0.5, 0.7, 1.0);
}

Ray RayTracingRenderer::getRay(float x, float y, float pixelWidth,
                               float pixelHeight) {
  glm::vec2 offset((std::rand() / (RAND_MAX + 1.0f) - 0.5f) * pixelWidth,
                   (std::rand() / (RAND_MAX + 1.0f) - 0.5f) * pixelHeight);

  glm::vec3 origin = m_camera.position();
  glm::vec3 direction = m_camera.cameraPlanPoint(x + offset.x, y + offset.y) -
                        m_camera.position();

  return Ray(origin, direction);
}

ImageRGB RayTracingRenderer::renderScene() {
  const int width = 1600;
  const int height = 900;
  const int samples_per_pixel = 10;
  ImageRGB image(width, height);

  const float invW = 1.f / (float)width;
  const float invH = 1.f / (float)height;

  for (size_t w = 0; w < width; w++) {
    float x = ((float)w + 0.5f) * invW;
    for (size_t h = 0; h < height; h++) {
      float y = 1.f - ((float)h + 0.5f) * invH;
      glm::vec3 color(0.f);

      for (size_t s = 0; s < samples_per_pixel; s++) {
        Ray ray = getRay(x, y, invW, invH);

        Intersection intersection;
        Intersection closestIntersection;
        float closest = std::numeric_limits<float>::max();
        bool hit = false;

        for (auto &primitive : m_primitives) {
          if (primitive->intersect(ray, intersection) &&
              intersection.distance < closest) {
            closest = intersection.distance;
            closestIntersection = intersection;
            hit = true;
          }
        }

        color += rayColor(hit, ray, closestIntersection);
      }

      image.pixel(w, h) = color / (float)samples_per_pixel;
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
      m_primitives.push_back(new Sphere(
          instance.translation(), instance.rotation(), instance.scaling()));
      break;
    case ObjectInstance::Square:
      m_primitives.push_back(new Square(
          instance.translation(), instance.rotation(), instance.scaling()));
      break;
    }
  }
}
