#pragma once

#include "./imagergb.h"
#include "./scene.h"
#include "primitive.h"
#include "sphere.h"
#include "square.h"
#include "trackballcamera.h"
#include <vector>

class RayTracingRenderer
{
    public:
        RayTracingRenderer();

        ImageRGB& renderScene();
        void uploadScene(const Scene &scene);

    private:

        TrackballCamera m_camera;
        std::vector<Primitive*> m_primitives;
};
