#pragma once

#include "imagergb.h"
#include "primitive.h"
#include "scene.h"
#include "trackballcamera.h"

struct RenderSettings {
  int width = 1600;
  int height = 900;
  int samples_per_pixel = 10;
  int max_depth = 10;
  float defocus_angle = 1.f;
};

class RayTracingRenderer {
public:
  RayTracingRenderer();

  void uploadScene(const Scene &scene);
  ImageRGB renderScene();

  RenderSettings &settings() { return m_settings; }
  const RenderSettings &settings() const { return m_settings; }

private:
  glm::vec3 rayColor(int depth, const Ray &ray);

  TrackballCamera m_camera;
  HittableList m_world;
  RenderSettings m_settings;
};
