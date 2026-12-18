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
    auto applyFog = [&](const glm::vec3 &c) {
      if (m_settings.fogDensity <= 0.f)
        return c;
      float fogFactor =
          1.f - std::exp(-m_settings.fogDensity * closestIntersection.distance);
      return glm::mix(c, m_settings.fogColor, fogFactor);
    };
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
          return applyFog(result);
        }
        return glm::vec3(0.f);
      }

      glm::vec3 n = closestIntersection.normal;
      if (glm::dot(n, ray.direction()) > 0.f) {
        n = -n;
      }

      const glm::vec3 baseColor =
          closestIntersection.material
              ? closestIntersection.material->albedo(
                    closestIntersection.uv, closestIntersection.position)
              : glm::vec3(0.75f, 0.75f, 0.8f);

      glm::vec3 color = 0.15f * baseColor;
      if (!m_lights.empty()) {
        const int shadowSamples = 4;
        for (const auto &light : m_lights) {
          glm::vec3 lightAccum(0.f);
          for (int s = 0; s < shadowSamples; ++s) {
            glm::vec3 lightPt(
                random_double(light.bounds.min.x, light.bounds.max.x),
                random_double(light.bounds.min.y, light.bounds.max.y),
                random_double(light.bounds.min.z, light.bounds.max.z));
            glm::vec3 toLight = lightPt - closestIntersection.position;
            float lightDist = glm::length(toLight);
            if (lightDist < 1e-4f)
              continue;
            glm::vec3 L = toLight / lightDist;
            Intersection shadowHit;
            Ray shadowRay(closestIntersection.position + 1e-4f * n, L);
            bool occluded = m_world.intersect(shadowRay, 1e-4f,
                                              lightDist - 1e-3f, shadowHit);
            if (occluded && shadowHit.material &&
                glm::dot(shadowHit.material->emitted(shadowHit.uv,
                                                     shadowHit.position),
                         glm::vec3(1.f)) > 0.f) {
              occluded = false;
            }
            if (!occluded) {
              float diff = std::max(0.f, glm::dot(n, L));
              glm::vec3 V = glm::normalize(-ray.direction());
              glm::vec3 H = glm::normalize(L + V);
              float spec = std::pow(std::max(0.f, glm::dot(n, H)), 32.f);
              lightAccum += (baseColor * diff + 0.3f * spec) * light.emission;
            }
          }
          color += lightAccum / static_cast<float>(shadowSamples);
        }
      } else {
        const glm::vec3 lightPos(4.f, 6.f, 4.f);
        const glm::vec3 lightColor(1.f, 0.98f, 0.95f);
        glm::vec3 toLight = lightPos - closestIntersection.position;
        float lightDist = glm::length(toLight);
        glm::vec3 L = toLight / lightDist;
        Ray shadowRay(closestIntersection.position + 1e-4f * n, L);
        if (!m_world.anyHit(shadowRay, 1e-4f, lightDist)) {
          float diff = std::max(0.f, glm::dot(n, L));
          glm::vec3 V = glm::normalize(-ray.direction());
          glm::vec3 H = glm::normalize(L + V);
          float spec = std::pow(std::max(0.f, glm::dot(n, H)), 32.f);
          color += (baseColor * diff + 0.3f * spec) * lightColor;
        }
      }
      return applyFog(color);
    }

    glm::vec3 directLight(0.f);
    if (closestIntersection.material->isDiffuse() && !m_lights.empty()) {
      glm::vec3 n = closestIntersection.normal;
      if (glm::dot(n, ray.direction()) > 0.f) {
        n = -n;
      }
      glm::vec3 baseColor = closestIntersection.material->albedo(
          closestIntersection.uv, closestIntersection.position);

      for (const auto &light : m_lights) {
        glm::vec3 lightPt(
            random_double(light.bounds.min.x, light.bounds.max.x),
            random_double(light.bounds.min.y, light.bounds.max.y),
            random_double(light.bounds.min.z, light.bounds.max.z));
        glm::vec3 toLight = lightPt - closestIntersection.position;
        float lightDist = glm::length(toLight);
        if (lightDist < 1e-4f)
          continue;
        glm::vec3 L = toLight / lightDist;
        float nDotL = std::max(0.f, glm::dot(n, L));
        if (nDotL > 0.f) {
          Intersection shadowHit;
          Ray shadowRay(closestIntersection.position + 1e-4f * n, L);
          bool occluded = m_world.intersect(shadowRay, 1e-4f, lightDist - 1e-3f,
                                            shadowHit);
          if (occluded && shadowHit.material &&
              glm::dot(shadowHit.material->emitted(shadowHit.uv,
                                                   shadowHit.position),
                       glm::vec3(1.f)) > 0.f) {
            occluded = false;
          }
          if (!occluded) {
            float atten = 1.f / (1.f + 0.1f * lightDist * lightDist);
            directLight += baseColor * nDotL * light.emission * atten * 0.25f;
          }
        }
      }
    }

    Ray scattered;
    glm::vec3 attenuation;
    glm::vec3 color_from_emission = closestIntersection.material->emitted(
        closestIntersection.uv, closestIntersection.position);
    if (!closestIntersection.material->scatter(ray, closestIntersection,
                                               attenuation, scattered)) {
      return color_from_emission;
    }

    glm::vec3 color_from_scatter(0.f);
    if (depth <= m_settings.max_depth - 3) {
      float p = std::clamp(
          std::max({attenuation.r, attenuation.g, attenuation.b}), 0.05f,
          0.95f);
      if (random_double() > p) {
        return color_from_emission + directLight;
      }
      color_from_scatter = (attenuation / p) * rayColor(depth - 1, scattered);
    } else {
      color_from_scatter = attenuation * rayColor(depth - 1, scattered);
    }
    return applyFog(color_from_emission + directLight + color_from_scatter);
  }

  return sampleSkybox(ray);
}

glm::vec3 RayTracingRenderer::sampleSkybox(const Ray &ray) const {
  if (m_skybox.isLoaded()) {
    return m_skybox.sample(ray.direction());
  }

  float a = 0.5f * (glm::normalize(ray.direction()).y + 1.0f);
  return 0.35f * ((1.f - a) * glm::vec3(1.0f, 1.0f, 1.0f) +
                  a * glm::vec3(0.5f, 0.7f, 1.0f));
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
  m_lights.clear();
  m_world.reserve(scene.objectInstances().size());

  for (const auto &instance : scene.objectInstances()) {
    std::unique_ptr<Primitive> prim;
    switch (instance.primitiveInfo()) {
    case ObjectInstance::Mesh:
      prim = std::make_unique<MeshPrimitive>(
          instance.getMaterial(), instance.modelMatrix(),
          scene.mesh(instance.meshID()), m_settings.accelMode);
      break;
    case ObjectInstance::Sphere:
      prim = std::make_unique<Sphere>(instance.getMaterial(),
                                      instance.modelMatrix());
      break;
    case ObjectInstance::Square:
      prim = std::make_unique<Square>(instance.getMaterial(),
                                      instance.modelMatrix());
      break;
    }
    if (prim) {
      glm::vec3 emit = instance.getMaterial()
                           ? instance.getMaterial()->emitted(
                                 glm::vec2(0.f), instance.translation())
                           : glm::vec3(0.f);
      if (glm::dot(emit, emit) > 0.f) {
        m_lights.push_back({prim->boundingBox(), emit});
      }
      m_world.add(std::move(prim));
    }
  }
  m_world.buildAccel(m_settings.accelMode);
}
