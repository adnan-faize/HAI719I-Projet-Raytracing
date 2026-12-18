// -------------------------------------------
// based on gMini : a minimal OpenGL/GLUT
// application for 3D graphics.
// Copyright (C) 2006-2026 Tamy Boubekeur,
// Noura Faraj, Nicolas Lutz
// All rights reserved.
// -------------------------------------------

// -------------------------------------------
// This code is not entirely clean
// (too many global variables for instance,
// structures in main.cpp), it is
// for learning purposes only.
// -------------------------------------------

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include <float.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "application.h"
#include "dielectric.h"
#include "lambertian.h"
#include "metal.h"
#include "objectinstance.h"

// ------------------------------------
// GLUT function implementations
// GLUT is an OpenGL helper which allows to create window systems for OpenGL
// applications, implementing both display and input management. GLUT requires
// several functions to be given as function pointers to determine its
// behaviour, such as how to draw, what to do when nothing happens, how to
// handle keys or mouse movement.
// ------------------------------------

Scene g_mainScene;

// ------------------------------------

int main(int argc, char **argv) {
  if (argc > 2) {
    exit(EXIT_FAILURE);
  }

  // Creating the dictionary of the scene
  Mesh sphereMesh;
  sphereMesh.load("data/unit_sphere_n.off");
  Scene::MeshID sphereID = g_mainScene.addMesh(sphereMesh);

  Mesh squareMesh;
  squareMesh.load("data/unit_square_n.off");
  Scene::MeshID squareID = g_mainScene.addMesh(squareMesh);

  Mesh ground1Mesh;
  ground1Mesh.load("data/Untitled3.off");
  Scene::MeshID ground1ID = g_mainScene.addMesh(ground1Mesh);
  Mesh ground2Mesh;
  ground2Mesh.load("data/Untitled2.off");
  Scene::MeshID ground2ID = g_mainScene.addMesh(ground2Mesh);

  Mesh donutSaucisseMesh;
  donutSaucisseMesh.load("data/Untitled1.off");
  Scene::MeshID donutSaucisseID = g_mainScene.addMesh(donutSaucisseMesh);

  // Creating the scene
  g_mainScene.camera().zoom(0.5);

  auto material_glass = std::make_shared<Dielectric>(1.5f);
  auto material_bubble = std::make_shared<Dielectric>(1.f / 1.5f);

  ObjectInstance sphereGlass(sphereID, material_glass, ObjectInstance::Sphere);
  sphereGlass.setScaling(glm::vec3(1.05f));
  sphereGlass.setTranslation(glm::vec3(0.f, 0.25f, 0.f));
  ObjectInstance sphereBubble(sphereID, material_bubble,
                              ObjectInstance::Sphere);
  sphereBubble.setTranslation(glm::vec3(0.f, 0.25f, 0.f));

  auto snow = std::make_shared<ImageTexture>("data/snow_02_diff_1k.ppm");
  auto material_snow = std::make_shared<Lambertian>(snow);
    auto dirt = std::make_shared<ImageTexture>("data/brown_mud_leaves_01_diff_1k.ppm");
  auto material_dirt = std::make_shared<Lambertian>(dirt);

  ObjectInstance ground1(ground1ID, material_snow, ObjectInstance::Mesh);
  ground1.setTranslation(glm::vec3(0.f, 0.25f, 0.f));
    ObjectInstance ground2(ground2ID, material_dirt, ObjectInstance::Mesh);
  ground2.setTranslation(glm::vec3(0.f, 0.25f, 0.f));

  auto material = std::make_shared<Lambertian>(glm::vec3(0.8, 0.1, 0.1));

  ObjectInstance donutSaucisse(donutSaucisseID, material, ObjectInstance::Mesh);
  donutSaucisse.setTranslation(glm::vec3(0.f, 0.25f, 0.f));

  auto material_metalbase =
      std::make_shared<Metal>(glm::vec3(0.8f, 0.6f, 0.2f));

  //   ObjectInstance squareBase1(squareID, material_metalbase,
  //                              ObjectInstance::Square);
  //   squareBase1.setScaling(glm::vec3(5.0f, 5.0f, 1.0f));
  //   squareBase1.setRotation(glm::vec3(-M_PI / 2.0f, 0.0f, 0.f));
  //   squareBase1.setTranslation(glm::vec3(0.f, -1.0f, 0.f));
  //   ObjectInstance squareBase2(squareID, material_metalbase,
  //                              ObjectInstance::Square);
  //   squareBase2.setScaling(glm::vec3(5.0f, 5.0f, 1.0f));
  //   squareBase2.setRotation(glm::vec3(-M_PI / 2.0f, 0.0f, 0.f));
  //   squareBase2.setTranslation(glm::vec3(0.f, -1.0f, 0.f));

  Scene::ObjectInstanceID sphereGlassInstanceID =
      g_mainScene.uploadObjectInstance(sphereGlass);
  Scene::ObjectInstanceID sphereBubbleInstanceID =
      g_mainScene.uploadObjectInstance(sphereBubble);
  Scene::ObjectInstanceID groundInstance1ID =
      g_mainScene.uploadObjectInstance(ground1);
        Scene::ObjectInstanceID groundInstance2ID =
      g_mainScene.uploadObjectInstance(ground2);
  Scene::ObjectInstanceID donutSaucisseInstanceID =
      g_mainScene.uploadObjectInstance(donutSaucisse);

  // ---

  auto material_b = std::make_shared<DiffuseLight>(glm::vec3(0.6, 0.7, 0));
  auto material_c = std::make_shared<Metal>(glm::vec3(0.8, 0.6, 0.2));

  ObjectInstance sphereInstance1(sphereID, material_c, ObjectInstance::Sphere);
  ObjectInstance sphereInstance2(sphereID, material_b, ObjectInstance::Sphere);

  sphereInstance1.setScaling(glm::vec3(0.5f, 0.5f, 0.5f));
  sphereInstance1.setTranslation(glm::vec3(-2.0f, 0.f, 0.f));
  sphereInstance2.setScaling(glm::vec3(0.5f, 0.5f, 0.5f));
  sphereInstance2.setTranslation(glm::vec3(2.0f, 0.f, 0.f));

  Scene::ObjectInstanceID sphereInstanceID1 =
      g_mainScene.uploadObjectInstance(sphereInstance1);
  Scene::ObjectInstanceID sphereInstanceID2 =
      g_mainScene.uploadObjectInstance(sphereInstance2);

  auto checker =
      std::make_shared<ImageTexture>("data/gingham_check_diff_1k.ppm");
  auto material_checker = std::make_shared<Lambertian>(checker);

  ObjectInstance squareInstance(squareID, material_checker,
                                ObjectInstance::Square);

  squareInstance.setScaling(glm::vec3(10.0f, 5.0f, 1.0f));
  squareInstance.setRotation(glm::vec3(-M_PI / 2.0f, 0.0f, 0.f));
  squareInstance.setTranslation(glm::vec3(0.f, -1.0f, 0.f));

  Scene::ObjectInstanceID squareInstanceID =
      g_mainScene.uploadObjectInstance(squareInstance);

  auto lightMat = std::make_shared<DiffuseLight>(glm::vec3(8.f, 7.5f, 6.5f));
  ObjectInstance lightSphere(0, lightMat, ObjectInstance::Sphere);
  lightSphere.setTranslation(glm::vec3(2.f, 4.f, 2.f));
  lightSphere.setScaling(glm::vec3(0.5f));
  g_mainScene.uploadObjectInstance(lightSphere);

  // ObjectInstance &square = g_mainScene.objectInstance(squareInstanceID); //If
  // you want to retrive a reference to the object after it has been uploaded

  Application app(argc, argv);
  app.setScene(&g_mainScene);

  glutMainLoop();

  return EXIT_SUCCESS;
}
