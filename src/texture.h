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

class ImageTexture : public Texture {
public:
  explicit ImageTexture(const std::string &filename) { m_image.load(filename); }

  glm::vec3 value(const glm::vec2 &uv, const glm::vec3 &) const override {
    if (m_image.width() == 0 || m_image.height() == 0)
      return glm::vec3(1.f, 0.f, 1.f);

    float u = uv.x - std::floor(uv.x);
    float v = 1.f - (uv.y - std::floor(uv.y));

    unsigned int x = std::min(static_cast<unsigned int>(u * m_image.width()),
                              m_image.width() - 1);
    unsigned int y = std::min(static_cast<unsigned int>(v * m_image.height()),
                              m_image.height() - 1);

    return m_image.pixel(x, y);
  }

private:
  ImageRGB m_image;
};
