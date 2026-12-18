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
    if (m_settings.mode == RenderMode::RayTracing) {
      glm::vec3 emission = closestIntersection.material
                               ? closestIntersection.material->emitted(
                                     closestIntersection.uv,
                                     closestIntersection.position)
                               : glm::vec3(0.f);
      if (glm::dot(emission, emission) > 0.f) {
        return emission;
      }

      if (closestIntersection.material &&
          !closestIntersection.material->isDiffuse()) {
        Ray ray1, ray2;
        glm::vec3 att1, att2;
        bool hasSecondRay = false;
        if (closestIntersection.material->scatterDeterministic(
                ray, closestIntersection, att1, ray1, att2, ray2, hasSecondRay)) {
          glm::vec3 result = att1 * rayColor(depth - 1, ray1);
          if (hasSecondRay) {
            result += att2 * rayColor(depth - 1, ray2);
          }
          return result;
        }
        return glm::vec3(0.f);
      }

      glm::vec3 n = closestIntersection.normal;
      if (glm::dot(n, ray.direction()) > 0.f) {
        n = -n;
      }

      const glm::vec3 lightPos(4.f, 6.f, 4.f);
      const glm::vec3 lightColor(1.f, 0.98f, 0.95f);
      const glm::vec3 baseColor =
          closestIntersection.material
              ? closestIntersection.material->albedo(
                    closestIntersection.uv, closestIntersection.position)
              : glm::vec3(0.75f, 0.75f, 0.8f);

      glm::vec3 toLight = lightPos - closestIntersection.position;
      float lightDist = glm::length(toLight);
      glm::vec3 L = toLight / lightDist;

      glm::vec3 color = 0.15f * baseColor;
      Intersection shadowHit;
      Ray shadowRay(closestIntersection.position + 1e-4f * n, L);
      if (!m_world.intersect(shadowRay, 1e-4f, lightDist, shadowHit)) {
        float diff = std::max(0.f, glm::dot(n, L));
        glm::vec3 V = glm::normalize(-ray.direction());
        glm::vec3 H = glm::normalize(L + V);
        float spec = std::pow(std::max(0.f, glm::dot(n, H)), 32.f);
        color += (baseColor * diff + 0.3f * spec) * lightColor;
      }
      return glm::clamp(color, 0.f, 1.f);
    }

    Ray scattered;
    glm::vec3 attenuation;
    glm::vec3 color_from_emission = closestIntersection.material->emitted(
        closestIntersection.uv, closestIntersection.position);
    if (!closestIntersection.material->scatter(ray, closestIntersection,
                                               attenuation, scattered)) {
      return color_from_emission;
    }

    glm::vec3 color_from_scatter = attenuation * rayColor(depth - 1, scattered);
    return color_from_emission + color_from_scatter;
  }

  return sampleSkybox(ray);
}

glm::vec3 RayTracingRenderer::sampleSkybox(const Ray &ray) const {
  if (m_skybox.isLoaded()) {
    return m_skybox.sample(ray.direction());
  }

  float a = 0.5f * (glm::normalize(ray.direction()).y + 1.0f);
  return (1.f - a) * glm::vec3(1.0f, 1.0f, 1.0f) +
         a * glm::vec3(0.5f, 0.7f, 1.0f);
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

        color += glm::min(rayColor(max_depth, ray), glm::vec3(10.f));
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

  if (m_settings.mode == RenderMode::PathTracing) {
    ImageRGB denoised(width, height);
    const int radius = 2;
    const float sigmaSpatial = 1.5f;
    const float sigmaColor = 0.15f;
    const float inv2SigmaS2 = 1.f / (2.f * sigmaSpatial * sigmaSpatial);
    const float inv2SigmaC2 = 1.f / (2.f * sigmaColor * sigmaColor);

#pragma omp parallel for schedule(dynamic, 1)
    for (int w = 0; w < width; w++) {
      for (int h = 0; h < height; h++) {
        glm::vec3 center = image.pixel(w, h);
        glm::vec3 sum(0.f);
        float weightSum = 0.f;

        for (int dx = -radius; dx <= radius; dx++) {
          int nx = w + dx;
          if (nx < 0 || nx >= width)
            continue;
          for (int dy = -radius; dy <= radius; dy++) {
            int ny = h + dy;
            if (ny < 0 || ny >= height)
              continue;

            glm::vec3 sample = image.pixel(nx, ny);
            float dist2 = static_cast<float>(dx * dx + dy * dy);
            glm::vec3 diff = sample - center;
            float colorDist2 = glm::dot(diff, diff);

            float weight =
                std::exp(-dist2 * inv2SigmaS2 - colorDist2 * inv2SigmaC2);
            sum += sample * weight;
            weightSum += weight;
          }
        }
        denoised.pixel(w, h) = (weightSum > 0.f) ? (sum / weightSum) : center;
      }
    }
    image = std::move(denoised);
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
      m_world.add(std::make_unique<MeshPrimitive>(
          instance.getMaterial(), instance.modelMatrix(),
          scene.mesh(instance.meshID()), m_settings.accelMode));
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
  m_world.buildAccel(m_settings.accelMode);
}
