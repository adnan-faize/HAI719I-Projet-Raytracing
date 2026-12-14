#pragma once

#include "ray.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class TrackballCamera {
public:
  TrackballCamera();

  void resize(unsigned int width, unsigned int height);
  void beginRotate(int x, int y);
  void rotate(int x, int y);
  void move(float dx, float dy);
  void zoom(float delta);

  glm::mat4 view() const;
  glm::mat4 perspective() const;
  glm::vec3 position() const;

  glm::vec3 cameraPlanPoint(float i, float j) const;
  Ray getRay(float x, float y, float pixelWidth, float pixelHeight,
             float defocus_angle, float focus_dist,
             float defocus_radius) const;
  glm::vec3 target() const { return m_target; }

private:
  float m_theta;
  float m_phi;
  float m_radius;

  float m_fov;
  float m_aspectRatio;
  float m_nearPlane;
  float m_farPlane;

  glm::vec3 m_target;

  int m_lastMouseX;
  int m_lastMouseY;
};
