#pragma once

#include <glm/glm.hpp>
#include <random>

inline double random_double() {
  static std::uniform_real_distribution<double> distribution(0.0, 1.0);
  thread_local std::mt19937 generator(std::random_device{}());
  return distribution(generator);
}

inline double random_double(double min, double max) {
  return min + (max - min) * random_double();
}

inline glm::vec3 random_unit_vector() {
  while (true) {
    glm::vec3 p(random_double(-1, 1), random_double(-1, 1),
                random_double(-1, 1));
    float lensq = glm::dot(p, p);
    if (lensq > 1e-6f && lensq <= 1) {
      return p / glm::sqrt(lensq);
    }
  }
}
