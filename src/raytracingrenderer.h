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
  TrackballCamera m_camera;
  std::vector<Primitive *> m_primitives;
};
