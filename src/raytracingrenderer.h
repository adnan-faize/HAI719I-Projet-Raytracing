#pragma once

#include "imagergb.h"
#include "primitive.h"
#include "scene.h"
#include "trackballcamera.h"

class RayTracingRenderer {
public:
  RayTracingRenderer();

  void uploadScene(const Scene &scene);
  ImageRGB renderScene();

private:
  glm::vec3 rayColor(bool hit, const Ray &ray,
                     const Intersection &intersection);
  Ray getRay(float x, float y, float pixelWidth, float pixelHeight,
             float defocus_angle, float focus_dist, float defocus_radius);

  TrackballCamera m_camera;
  std::vector<Primitive *> m_primitives;
};
