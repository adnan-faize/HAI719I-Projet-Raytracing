#include "raytracingrenderer.h"
#include "imagergb.h"
#include "intersection.h"
#include "mesh_primitive.h"
#include "ray.h"
#include "sphere.h"
#include "square.h"
#include <chrono>
#include <glm/ext/quaternion_geometric.hpp>
#include <glm/ext/vector_float2.hpp>
#include <glm/ext/vector_float3.hpp>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>

RayTracingRenderer::RayTracingRenderer() {}

glm::vec3 RayTracingRenderer::rayColor(int depth, const Ray &ray) {
  if (depth <= 0) {
    return glm::vec3(0);
  }

  Intersection closestIntersection;
  if (m_world.intersect(ray, 1e-4f, std::numeric_limits<float>::max(),
                        closestIntersection)) {
    Ray scattered;
    glm::vec3 attenuation;
    glm::vec3 color_from_emission = closestIntersection.material->emitted(
        glm::vec2(0), closestIntersection.position);
    if (!closestIntersection.material->scatter(ray, closestIntersection,
                                               attenuation, scattered)) {
      return color_from_emission;
    }

    glm::vec3 color_from_scatter = attenuation * rayColor(depth - 1, scattered);
    return color_from_emission + color_from_scatter;
  }

  float a = 0.5 * (glm::normalize(ray.direction()).y + 1.0);
  return (1.f - a) * glm::vec3(1.0, 1.0, 1.0) + a * glm::vec3(0.5, 0.7, 1.0);
}

ImageRGB RayTracingRenderer::renderScene() {
  const int width = m_settings.width;
  const int height = m_settings.height;
  const int samples_per_pixel = m_settings.samples_per_pixel;
  const int max_depth = m_settings.max_depth;
  const float defocus_angle = m_settings.defocus_angle;
  float focus_dist = glm::distance(m_camera.position(), m_camera.target());

  Ray centerRay(m_camera.position(),
                glm::normalize(m_camera.cameraPlanPoint(0.5f, 0.5f) -
                               m_camera.position()));
  Intersection centerHit;
  if (m_world.intersect(centerRay, 1e-4f, std::numeric_limits<float>::max(),
                        centerHit)) {
    focus_dist = centerHit.distance;
  }
  ImageRGB image(width, height);

  const float invW = 1.f / (float)width;
  const float invH = 1.f / (float)height;
  const float defocus_radius =
      focus_dist * glm::tan(glm::radians(defocus_angle / 2.f));

  const auto startTime = std::chrono::steady_clock::now();
  const int barWidth = 30;
  int completed = 0;

#pragma omp parallel for schedule(dynamic, 1)
  for (int w = 0; w < width; w++) {
    float x = ((float)w + 0.5f) * invW;
    for (int h = 0; h < height; h++) {
      float y = 1.f - ((float)h + 0.5f) * invH;
      glm::vec3 color(0.f);

      for (int s = 0; s < samples_per_pixel; s++) {
        Ray ray = m_camera.getRay(x, y, invW, invH, defocus_angle, focus_dist,
                                  defocus_radius);

        color += rayColor(max_depth, ray);
      }

      image.pixel(w, h) = color / (float)samples_per_pixel;
    }

    int done;
#pragma omp atomic capture
    done = ++completed;

#pragma omp critical
    {
      float progress = static_cast<float>(done) / static_cast<float>(width);
      int pos = static_cast<int>(barWidth * progress);
      auto now = std::chrono::steady_clock::now();
      double elapsed = std::chrono::duration<double>(now - startTime).count();
      double eta =
          (progress > 0.f) ? elapsed * (1.0 - progress) / progress : 0.0;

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
  m_world.clear();
  m_world.reserve(scene.objectInstances().size());

  for (const auto &instance : scene.objectInstances()) {
    switch (instance.primitiveInfo()) {
    case ObjectInstance::Mesh:
      m_world.add(std::make_unique<MeshPrimitive>(instance.getMaterial(),
                                                  instance.modelMatrix()));
      break;
    case ObjectInstance::Sphere:
      m_world.add(std::make_unique<Sphere>(instance.getMaterial(),
                                           instance.modelMatrix()));
      break;
    case ObjectInstance::Square:
      m_world.add(std::make_unique<Square>(instance.getMaterial(),
                                           instance.modelMatrix()));
      break;
    }
  }
}
