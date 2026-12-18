#pragma once

#include "imagergb.h"
#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>
#include <memory>
#include <string>

class Texture {
public:
  virtual ~Texture() = default;
  virtual glm::vec3 value(const glm::vec2 &uv,
                          const glm::vec3 &position) const = 0;
};

class SolidColor : public Texture {
public:
  explicit SolidColor(const glm::vec3 &color) : m_color(color) {}

  glm::vec3 value(const glm::vec2 &, const glm::vec3 &) const override {
    return m_color;
  }

private:
  glm::vec3 m_color;
};

class CheckerTexture : public Texture {
public:
  CheckerTexture(float scale, std::shared_ptr<Texture> even,
                 std::shared_ptr<Texture> odd)
      : m_invScale(1.f / scale), m_even(std::move(even)), m_odd(std::move(odd)) {}

  CheckerTexture(float scale, const glm::vec3 &c1, const glm::vec3 &c2)
      : CheckerTexture(scale, std::make_shared<SolidColor>(c1),
                       std::make_shared<SolidColor>(c2)) {}

  glm::vec3 value(const glm::vec2 &uv,
                  const glm::vec3 &position) const override {
    int x = static_cast<int>(std::floor(m_invScale * position.x));
    int y = static_cast<int>(std::floor(m_invScale * position.y));
    int z = static_cast<int>(std::floor(m_invScale * position.z));
    bool isEven = (x + y + z) % 2 == 0;
    return isEven ? m_even->value(uv, position) : m_odd->value(uv, position);
  }

private:
  float m_invScale;
  std::shared_ptr<Texture> m_even;
  std::shared_ptr<Texture> m_odd;
};

class ImageTexture : public Texture {
public:
  explicit ImageTexture(const std::string &filename) {
    m_image.load(filename);
  }

  glm::vec3 value(const glm::vec2 &uv, const glm::vec3 &) const override {
    if (m_image.width() == 0 || m_image.height() == 0)
      return glm::vec3(1.f, 0.f, 1.f);

    float u = std::clamp(uv.x, 0.f, 1.f);
    float v = 1.f - std::clamp(uv.y, 0.f, 1.f);

    unsigned int x = std::min(
        static_cast<unsigned int>(u * m_image.width()), m_image.width() - 1);
    unsigned int y = std::min(
        static_cast<unsigned int>(v * m_image.height()), m_image.height() - 1);

    return m_image.pixel(x, y);
  }

private:
  ImageRGB m_image;
};

