#include "raytracingrenderer.h"
#include "imagergb.h"
#include "intersection.h"
#include "ray.h"
#include "sphere.h"
#include "square.h"
#include "utils.h"
#include <chrono>
#include <glm/ext/quaternion_geometric.hpp>
#include <glm/ext/vector_float2.hpp>
#include <glm/ext/vector_float3.hpp>
#include <iomanip>
#include <iostream>
#include <limits>

RayTracingRenderer::RayTracingRenderer() {}

glm::vec3 RayTracingRenderer::rayColor(int depth, const Ray &ray) {
  if (depth <= 0) {
    return glm::vec3(0);
  }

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

  if (hit) {
    Ray scattered;
    glm::vec3 attenuation;
    if (closestIntersection.material->scatter(ray, closestIntersection,
                                              attenuation, scattered)) {
      return attenuation * rayColor(depth - 1, scattered);
    }
    return glm::vec3(0.f);

    //     glm::vec3 n = closestIntersection.normal;
    //     if (glm::dot(n, ray.direction()) > 0.f) {
    //       n = -n;
    //     }
    //     glm::vec3 direction = n + random_unit_vector();
    //     float dlen = glm::dot(direction, direction);
    //     if (dlen < 1e-8f) {
    //       direction = n;
    //     }
    //     return 0.5f *
    //            rayColor(
    //                depth - 1,
    //                Ray(closestIntersection.position + 1e-4f * n,
    //                    glm::normalize(
    //                        direction))); // (intersection.normal +
    //                        glm::vec3(1.f));
  }

  float a = 0.5 * (glm::normalize(ray.direction()).y + 1.0);
  return (1.f - a) * glm::vec3(1.0, 1.0, 1.0) + a * glm::vec3(0.5, 0.7, 1.0);
}

Ray RayTracingRenderer::getRay(float x, float y, float pixelWidth,
                               float pixelHeight, float defocus_angle,
                               float focus_dist, float defocus_radius) {
  glm::vec2 offset((random_double() - 0.5f) * pixelWidth,
                   (random_double() - 0.5f) * pixelHeight);

  glm::vec3 pos = m_camera.position();
  glm::vec3 front = glm::normalize(m_camera.target() - pos);
  glm::vec3 right = glm::normalize(glm::cross(front, glm::vec3(0, 1, 0)));
  glm::vec3 up = glm::normalize(glm::cross(right, front));

  glm::vec3 viewport_pt = m_camera.cameraPlanPoint(x + offset.x, y + offset.y);
  glm::vec3 focal_pt = pos + focus_dist * glm::normalize(viewport_pt - pos);

  glm::vec3 origin = pos;
  if (defocus_angle > 0.f) {
    float r = std::sqrt(random_double());
    float theta = 2.0 * glm::pi<float>() * random_double();
    float dx = r * std::cos(theta);
    float dy = r * std::sin(theta);
    origin = pos + defocus_radius * (dx * right + dy * up);
  }

  return Ray(origin, glm::normalize(focal_pt - origin));
}

ImageRGB RayTracingRenderer::renderScene() {
  const int width = 1600;
  const int height = 900;
  const int samples_per_pixel = 50;
  const int max_depth = 50;
  const float defocus_angle = 1.f;
  const float focus_dist =
      glm::distance(m_camera.position(), m_camera.target());
  ImageRGB image(width, height);

  const float invW = 1.f / (float)width;
  const float invH = 1.f / (float)height;
  const float defocus_radius =
      focus_dist * glm::tan(glm::radians(defocus_angle / 2.f));

  const auto startTime = std::chrono::steady_clock::now();
  const int barWidth = 30;

  for (size_t w = 0; w < width; w++) {
    float x = ((float)w + 0.5f) * invW;
    for (size_t h = 0; h < height; h++) {
      float y = 1.f - ((float)h + 0.5f) * invH;
      glm::vec3 color(0.f);

      for (size_t s = 0; s < samples_per_pixel; s++) {
        Ray ray =
            getRay(x, y, invW, invH, defocus_angle, focus_dist, defocus_radius);

        color += rayColor(max_depth, ray);
      }

      image.pixel(w, h) = color / (float)samples_per_pixel;
    }

    float progress = static_cast<float>(w + 1) / static_cast<float>(width);
    int pos = static_cast<int>(barWidth * progress);
    auto now = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(now - startTime).count();
    double eta = (progress > 0.f) ? elapsed * (1.0 - progress) / progress : 0.0;

    std::cout << "\rRendering [";
    for (int i = 0; i < barWidth; ++i) {
      if (i < pos)
        std::cout << "=";
      else if (i == pos)
        std::cout << ">";
      else
        std::cout << " ";
    }
    std::cout << "] " << std::fixed << std::setprecision(1)
              << (progress * 100.f) << "% | Elapsed: " << elapsed
              << "s | ETA: " << eta << "s   " << std::flush;
  }

  auto endTime = std::chrono::steady_clock::now();
  double totalSeconds =
      std::chrono::duration<double>(endTime - startTime).count();
  std::cout << "\nRender complete in " << std::fixed << std::setprecision(2)
            << totalSeconds << "s." << std::endl;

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
      m_primitives.push_back(
          new Sphere(instance.getMaterial(), instance.modelMatrix()));
      break;
    case ObjectInstance::Square:
      m_primitives.push_back(
          new Square(instance.getMaterial(), instance.modelMatrix()));
      break;
    }
  }
}
