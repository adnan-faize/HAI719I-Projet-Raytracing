#pragma once

#include "hdri.h"
#include "imagergb.h"
#include "primitive.h"
#include "scene.h"
#include "trackballcamera.h"

enum class RenderMode { PathTracing, RayTracing };

struct RenderSettings {
  int width = 1920;
  int height = 1080;
  int samples_per_pixel = 1000;
  int max_depth = 16;
  float defocus_angle = .6f;
  RenderMode mode = RenderMode::PathTracing;
  AccelMode accelMode = AccelMode::BVH;
  float fogDensity = 0.02f;
  glm::vec3 fogColor = glm::vec3(0.75f, 0.82f, 0.90f);
};

class RayTracingRenderer {
public:
  RayTracingRenderer();

  void uploadScene(const Scene &scene);
  bool loadSkybox(const std::string &hdriPath) {
    return m_skybox.load(hdriPath);
  }
  ImageRGB renderScene();

  RenderSettings &settings() { return m_settings; }
  const RenderSettings &settings() const { return m_settings; }

private:
  struct AreaLight {
    AABB bounds;
    glm::vec3 emission;
  };

  glm::vec3 rayColor(int depth, const Ray &ray);
  glm::vec3 sampleSkybox(const Ray &ray) const;

  TrackballCamera m_camera;
  HittableList m_world;
  std::vector<AreaLight> m_lights;
  RenderSettings m_settings;
  HDRI m_skybox;
};
