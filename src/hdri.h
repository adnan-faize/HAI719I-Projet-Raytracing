#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <sstream>
#include <string>
#include <vector>

class HDRI {
public:
  bool load(const std::string &path) {
    std::ifstream file(path, std::ios::binary);
    if (!file)
      return false;

    std::string line;
    bool validHeader = false;
    while (std::getline(file, line)) {
      if (!line.empty() && line.back() == '\r')
        line.pop_back();
      if (line.rfind("#?RADIANCE", 0) == 0 || line.rfind("#?RGBE", 0) == 0)
        validHeader = true;
      if (line.empty())
        break;
    }
    if (!validHeader)
      return false;

    if (!std::getline(file, line))
      return false;
    if (!line.empty() && line.back() == '\r')
      line.pop_back();

    std::istringstream iss(line);
    std::string yAxis, xAxis;
    int height = 0, width = 0;
    iss >> yAxis >> height >> xAxis >> width;
    if (width <= 0 || height <= 0)
      return false;

    m_width = width;
    m_height = height;
    m_pixels.resize(static_cast<size_t>(width) * height);

    std::vector<uint8_t> scanline(static_cast<size_t>(width) * 4);
    for (int y = 0; y < height; ++y) {
      if (!readScanline(file, scanline.data(), width)) {
        m_pixels.clear();
        m_width = m_height = 0;
        return false;
      }
      for (int x = 0; x < width; ++x) {
        m_pixels[static_cast<size_t>(y) * width + x] = rgbeToVec3(
            scanline[x], scanline[width + x], scanline[2 * width + x],
            scanline[3 * width + x]);
      }
    }
    return true;
  }

  bool isLoaded() const { return !m_pixels.empty(); }

  glm::vec3 sample(const glm::vec3 &dir) const {
    glm::vec3 d = glm::normalize(dir);
    float u = 0.5f + std::atan2(d.z, d.x) / (2.f * glm::pi<float>());
    float v = 0.5f - std::asin(glm::clamp(d.y, -1.f, 1.f)) / glm::pi<float>();

    float fx = u * m_width - 0.5f;
    float fy = v * m_height - 0.5f;

    int x0 = static_cast<int>(std::floor(fx));
    int y0 = static_cast<int>(std::floor(fy));
    float tx = fx - x0;
    float ty = fy - y0;

    int x1 = (x0 + 1) % m_width;
    x0 = ((x0 % m_width) + m_width) % m_width;
    x1 = ((x1 % m_width) + m_width) % m_width;
    int y1 = std::clamp(y0 + 1, 0, m_height - 1);
    y0 = std::clamp(y0, 0, m_height - 1);

    glm::vec3 c00 = m_pixels[static_cast<size_t>(y0) * m_width + x0];
    glm::vec3 c10 = m_pixels[static_cast<size_t>(y0) * m_width + x1];
    glm::vec3 c01 = m_pixels[static_cast<size_t>(y1) * m_width + x0];
    glm::vec3 c11 = m_pixels[static_cast<size_t>(y1) * m_width + x1];

    return glm::mix(glm::mix(c00, c10, tx), glm::mix(c01, c11, tx), ty);
  }

private:
  static glm::vec3 rgbeToVec3(uint8_t r, uint8_t g, uint8_t b, uint8_t e) {
    if (e == 0)
      return glm::vec3(0.f);
    float f = std::ldexp(1.0f, static_cast<int>(e) - (128 + 8));
    return glm::vec3(r * f, g * f, b * f);
  }

  static bool readScanline(std::ifstream &file, uint8_t *out, int width) {
    uint8_t header[4];
    if (!file.read(reinterpret_cast<char *>(header), 4))
      return false;

    if (header[0] != 2 || header[1] != 2 || (header[2] & 0x80)) {
      // Uncompressed RGBE fallback
      for (int i = 0; i < 4; ++i)
        out[i * width] = header[i];
      for (int x = 1; x < width; ++x) {
        uint8_t px[4];
        if (!file.read(reinterpret_cast<char *>(px), 4))
          return false;
        for (int i = 0; i < 4; ++i)
          out[i * width + x] = px[i];
      }
      return true;
    }

    int scanWidth = (static_cast<int>(header[2]) << 8) | header[3];
    if (scanWidth != width)
      return false;

    for (int ch = 0; ch < 4; ++ch) {
      int x = 0;
      while (x < width) {
        uint8_t count = 0;
        if (!file.read(reinterpret_cast<char *>(&count), 1))
          return false;
        if (count > 128) {
          int run = count - 128;
          uint8_t val = 0;
          if (x + run > width || !file.read(reinterpret_cast<char *>(&val), 1))
            return false;
          for (int i = 0; i < run; ++i)
            out[ch * width + x++] = val;
        } else {
          int run = count;
          if (run == 0 || x + run > width)
            return false;
          if (!file.read(reinterpret_cast<char *>(&out[ch * width + x]), run))
            return false;
          x += run;
        }
      }
    }
    return true;
  }

  int m_width = 0;
  int m_height = 0;
  std::vector<glm::vec3> m_pixels;
};

