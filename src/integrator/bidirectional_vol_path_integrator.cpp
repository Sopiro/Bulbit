#include "bulbit/bxdfs.h"
#include "bulbit/camera.h"
#include "bulbit/film.h"
#include "bulbit/integrators.h"
#include "bulbit/light_samplers.h"
#include "bulbit/lights.h"
#include "bulbit/material.h"
#include "bulbit/path.h"
#include "bulbit/sampler.h"
#include "bulbit/transport.h"

namespace bulbit
{

BiDirectionalVolPathIntegrator::BiDirectionalVolPathIntegrator(
    const Intersectable* accel, std::vector<Light*> lights, const Sampler* sampler, int32 max_bounces, int32 rr_min_bounces
)
    : BiDirectionalRayIntegrator(accel, std::move(lights), sampler, std::make_unique<PowerLightSampler>())
    , max_bounces{ max_bounces }
    , rr_min_bounces{ rr_min_bounces }
{
}

int32 BiDirectionalVolPathIntegrator::SampleCameraPath(
    Vertex* path,
    const Ray& ray,
    const Medium* medium,
    const Camera* camera,
    WavelengthSample& lambda,
    Sampler& sampler,
    Allocator& alloc
) const
{
    SpectrumSample beta(1);
    Float pdf_p, pdf_w;
    camera->PDF_We(&pdf_p, &pdf_w, ray);

    // Sample camera vertex
    {
        Vertex& v = path[0];
        v.type = VertexType::camera;
        v.cv.camera = camera;
        v.medium = medium;

        v.point = ray.o;
        v.normal = Vec3::zero;
        v.shading_normal = Vec3::zero;
        v.wo = Vec3::zero;

        v.beta = beta;
        v.delta = false;

        v.pdf_fwd = 1;
        v.pdf_rev = 0;
    }

    return 1 + RandomWalkVol(
                   this, path + 1, ray, medium, lambda, beta, pdf_w, max_bounces + 1, rr_min_bounces, TransportDirection::ToLight,
                   sampler, alloc
               );
}

int32 BiDirectionalVolPathIntegrator::SampleLightPath(
    Vertex* path, WavelengthSample& lambda, Sampler& sampler, Allocator& alloc
) const
{
    Intersection isect;
    SampledLight sl;
    if (!light_sampler->Sample(&sl, isect, sampler.Next1D()))
    {
        return 0;
    }

    LightSampleLe light_sample;
    if (!sl.light->Sample_Le(&light_sample, sampler.Next2D(), sampler.Next2D(), lambda))
    {
        return 0;
    }

    // Sample light vertex
    {
        Vertex& v = path[0];
        v.type = VertexType::light;
        v.lv.light = sl.light;
        v.lv.infinite_light = sl.light->IsInfiniteLight();
        v.medium = light_sample.medium;

        v.point = light_sample.ray.o;
        v.normal = light_sample.normal;
        v.shading_normal = light_sample.normal;
        v.wo = Vec3::zero;

        v.beta = light_sample.Le;
        v.delta = false;

        v.pdf_fwd = sl.pmf * light_sample.pdf_p;
        v.pdf_rev = 0;
    }

    SpectrumSample beta = light_sample.Le / (sl.pmf * light_sample.pdf_p * light_sample.pdf_w);
    if (light_sample.normal != Vec3::zero)
    {
        beta *= AbsDot(light_sample.normal, light_sample.ray.d);
    }

    // Note light paths sample one fewer vertex than the target path length
    int32 num_light_vertices = RandomWalkVol(
        this, path + 1, light_sample.ray, light_sample.medium, lambda, beta, light_sample.pdf_w, max_bounces, rr_min_bounces,
        TransportDirection::ToCamera, sampler, alloc
    );

    // Correct sampling densities for initial infinite light vertex
    Vertex& v0 = path[0];
    Vertex& v1 = path[1];
    if (v0.IsInfiniteLight())
    {
        // Set spatial density of primary hit vertex for infinite light
        // by removing inv_dist2 factor
        if (num_light_vertices > 0)
        {
            v1.pdf_fwd = light_sample.pdf_p;

            if (v1.IsOnSurface())
            {
                v1.pdf_fwd *= AbsDot(light_sample.ray.d, v1.normal);
            }
        }

        // Set spatial density of aggregate infinite lights
        // as solid angle density for the aggregate infinite lights
        Ray ray(light_sample.ray.o, -light_sample.ray.d);

        Float pdf = 0;
        for (const Light* light : infinite_lights)
        {
            pdf += light_sampler->EvaluatePMF(light) * light->EvaluatePDF_Li(ray);
        }
        v0.pdf_fwd = pdf;
    }

    return 1 + num_light_vertices;
}

SpectrumSample BiDirectionalVolPathIntegrator::L(
    const Ray& primary_ray,
    const Medium* primary_medium,
    WavelengthSample& lambda,
    const Camera* camera,
    Film& film,
    Sampler& sampler
) const
{
    BufferResource path_buffer(2 * sizeof(Vertex) * (max_bounces + 2));
    BufferResource vertex_buffer(2 * max_bxdf_size * (max_bounces + 2));
    Allocator path_alloc(&path_buffer);
    Allocator vertex_alloc(&vertex_buffer);

    Vertex* camera_path = (Vertex*)path_alloc.allocate(sizeof(Vertex) * (max_bounces + 2));
    Vertex* light_path = (Vertex*)path_alloc.allocate(sizeof(Vertex) * (max_bounces + 2));

    int32 num_camera_vertices = SampleCameraPath(camera_path, primary_ray, primary_medium, camera, lambda, sampler, vertex_alloc);
    int32 num_light_vertices = SampleLightPath(light_path, lambda, sampler, vertex_alloc);

    SpectrumSample Li(0);

    for (int32 t = 1; t <= num_camera_vertices; ++t)
    {
        for (int32 s = 0; s <= num_light_vertices; ++s)
        {
            int32 bounces = t + s - 2;
            if ((s == 1 && t == 1) || bounces < 0 || bounces > max_bounces)
            {
                continue;
            }

            Point2 p_raster;
            SpectrumSample L_path = ConnectPathsVol(this, light_path, camera_path, s, t, camera, lambda, sampler, &p_raster);

            if (t == 1)
            {
                film.AddSplat(p_raster, L_path, lambda);
            }
            else
            {
                Li += L_path;
            }
        }
    }

    return Li;
}

} // namespace bulbit
