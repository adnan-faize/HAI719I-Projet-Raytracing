#pragma once

#include "intersection.h"
#include "material.h"
#include "utils.h"
#include <cmath>
#include <glm/ext/vector_float3.hpp>
#include <glm/geometric.hpp>
#include <glm/glm.hpp>

class Dielectric : public Material {
private:
  float m_refraction_index;
  static float schlick(float cos_theta, float ir) {
    float r0 = (1.f - ir) / (1.f + ir);
    r0 = r0 * r0;
    return r0 + (1.f - r0) * std::pow(1.f - cos_theta, 5.f);
  }

public:
  Dielectric(float refraction_index) : m_refraction_index(refraction_index) {}

  bool scatter(const Ray &ray, const Intersection &intersection,
               glm::vec3 &attenuation, Ray &scattered) const override {
    attenuation = glm::vec3(1.f);

    glm::vec3 unit_dir = glm::normalize(ray.direction());
    glm::vec3 n = glm::normalize(intersection.normal);

    // Correct entry/exit test.
    float eta;
    if (glm::dot(unit_dir, n) < -1e-4f) {
      eta = 1.f / m_refraction_index; // entering
    } else {
      n = -n;                   // face the ray for GLM refract
      eta = m_refraction_index; // exiting
    }

    // Fresnel: choose reflection vs refraction probabilistically.
    float cos_theta = std::min(glm::dot(-unit_dir, n), 1.f);
    float sin_theta = std::sqrt(std::max(0.f, 1.f - cos_theta * cos_theta));
    bool tir = eta * sin_theta > 1.f;

    glm::vec3 dir;
    if (tir || schlick(cos_theta, eta) > random_double()) {
      dir = glm::reflect(unit_dir, n);
    } else {
      dir = glm::refract(unit_dir, n, eta);
      if (glm::dot(dir, dir) < 1e-8f) { // belt-and-suspenders TIR
        dir = glm::reflect(unit_dir, n);
      }
    }

    dir = glm::normalize(dir);

    // Offset along the scattered direction so we leave the surface cleanly.
    glm::vec3 origin = intersection.position + 1e-4f * dir;
    scattered = Ray(origin, dir);
    return true;
  }

  bool scatterDeterministic(const Ray &ray, const Intersection &intersection,
                            glm::vec3 &attenuation1, Ray &ray1,
                            glm::vec3 &attenuation2, Ray &ray2,
                            bool &hasSecondRay) const override {
    glm::vec3 unit_dir = glm::normalize(ray.direction());
    glm::vec3 n = glm::normalize(intersection.normal);

    float eta;
    if (glm::dot(unit_dir, n) < -1e-4f) {
      eta = 1.f / m_refraction_index;
    } else {
      n = -n;
      eta = m_refraction_index;
    }

    float cos_theta = std::min(glm::dot(-unit_dir, n), 1.f);
    float sin_theta = std::sqrt(std::max(0.f, 1.f - cos_theta * cos_theta));
    bool tir = eta * sin_theta > 1.f;

    glm::vec3 reflDir = glm::normalize(glm::reflect(unit_dir, n));
    ray1 = Ray(intersection.position + 1e-4f * reflDir, reflDir);

    if (tir) {
      attenuation1 = glm::vec3(1.f);
      hasSecondRay = false;
      return true;
    }

    glm::vec3 refrDir = glm::refract(unit_dir, n, eta);
    if (glm::dot(refrDir, refrDir) < 1e-8f) {
      attenuation1 = glm::vec3(1.f);
      hasSecondRay = false;
      return true;
    }

    refrDir = glm::normalize(refrDir);
    float F = schlick(cos_theta, eta);
    if (F > 0.99f) {
      attenuation1 = glm::vec3(1.f);
      hasSecondRay = false;
      return true;
    }
    if (F < 0.01f) {
      attenuation1 = glm::vec3(1.f);
      ray1 = Ray(intersection.position + 1e-4f * refrDir, refrDir);
      hasSecondRay = false;
      return true;
    }
    attenuation1 = glm::vec3(F);
    attenuation2 = glm::vec3(1.f - F);
    ray2 = Ray(intersection.position + 1e-4f * refrDir, refrDir);
    hasSecondRay = true;
    return true;
  }
};
