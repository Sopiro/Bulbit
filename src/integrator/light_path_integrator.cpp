#include "bulbit/bsdf.h"
#include "bulbit/bxdfs.h"
#include "bulbit/camera.h"
#include "bulbit/film.h"
#include "bulbit/integrators.h"
#include "bulbit/light_samplers.h"
#include "bulbit/lights.h"
#include "bulbit/material.h"
#include "bulbit/primitive.h"
#include "bulbit/sampler.h"
#include "bulbit/visibility.h"

namespace bulbit
{

LightPathIntegrator::LightPathIntegrator(
    const Intersectable* accel, std::vector<Light*> lights, const Sampler* sampler, int32 max_bounces, int32 rr_min_bounces
)
    : BiDirectionalRayIntegrator(accel, std::move(lights), sampler, std::make_unique<PowerLightSampler>())
    , max_bounces{ max_bounces }
    , rr_min_bounces{ rr_min_bounces }
{
}

SpectrumSample LightPathIntegrator::L(
    const Ray& primary_ray,
    const Medium* primary_medium,
    WavelengthSample& lambda,
    const Camera* camera,
    Film& film,
    Sampler& sampler
) const
{
    BulbitNotUsed(primary_ray);
    BulbitNotUsed(primary_medium);

    Float eta_scale = 1;

    Intersection isect;

    // Sample light to start light tracing
    SampledLight sampled_light;
    if (!light_sampler->Sample(&sampled_light, isect, sampler.Next1D()))
    {
        return SpectrumSample(0);
    }

    // Sample point and direction from sampled light
    LightSampleLe light_sample;
    if (!sampled_light.light->Sample_Le(&light_sample, sampler.Next2D(), sampler.Next2D(), lambda))
    {
        return SpectrumSample(0);
    }

    isect.point = light_sample.ray.o;

    SampledCameraSampleWi camera_sample;
    if (camera->SampleWi(&camera_sample, isect, sampler.Next2D(), lambda))
    {
        // Add bounce 0 light to film
        LightSampleLi li_sample;
        if (sampled_light.light->Sample_Li(&li_sample, isect, sampler.Next2D(), lambda))
        {
            if (V(this, light_sample.ray.o, camera_sample.p_aperture))
            {
                SpectrumSample L = li_sample.Li * AbsDot(light_sample.normal, camera_sample.wi) *
                                   AbsDot(camera_sample.normal, camera_sample.wi) * camera_sample.Wi /
                                   (sampled_light.pmf * camera_sample.pdf * light_sample.pdf_p);

                film.AddSplat(camera_sample.p_raster, L, lambda);
            }
        }
    }

    int32 bounce = 0;
    Ray ray = light_sample.ray;

    SpectrumSample beta = light_sample.Le / (sampled_light.pmf * light_sample.pdf_p * light_sample.pdf_w);
    if (light_sample.normal != Vec3::zero)
    {
        beta *= AbsDot(light_sample.normal, ray.d);
    }

    // Trace light path
    while (true)
    {
        if (!Intersect(&isect, ray, Ray::epsilon, infinity))
        {
            break;
        }

        Vec3 wo = Normalize(-ray.d);

        int8 mem[max_bxdf_size];
        BufferResource res(mem, sizeof(mem));
        Allocator alloc(&res);
        BSDF bsdf;
        if (!isect.GetBSDF(&bsdf, wo, lambda, alloc))
        {
            ray = Ray(isect.point, -wo);
            --bounce;
            continue;
        }

        if (bounce++ >= max_bounces)
        {
            break;
        }

        if (camera->SampleWi(&camera_sample, isect, sampler.Next2D(), lambda))
        {
            Vec3 wi = camera_sample.wi;

            if (V(this, isect.point, camera_sample.p_aperture))
            {
                SpectrumSample L = beta * camera_sample.Wi * bsdf.f(wo, wi, TransportDirection::ToCamera) *
                                   AbsDot(isect.shading.normal, wi) / camera_sample.pdf;

                film.AddSplat(camera_sample.p_raster, L, lambda);
            }
        }

        // Sample bsdf to find next vertex
        BSDFSample bsdf_sample;
        if (!bsdf.Sample_f(&bsdf_sample, wo, sampler.Next1D(), sampler.Next2D(), TransportDirection::ToCamera))
        {
            break;
        }

        if (bsdf_sample.IsTransmission())
        {
            eta_scale *= Sqr(bsdf_sample.eta);
        }

        // Update path state
        beta *= bsdf_sample.f * AbsDot(bsdf_sample.wi, isect.shading.normal) / bsdf_sample.pdf;
        ray = Ray(isect.point, bsdf_sample.wi);

        // Terminate path with russian roulette
        if (bounce > rr_min_bounces)
        {
            if (Float p = beta.MaxComponent() * eta_scale; p < 1)
            {
                if (sampler.Next1D() > p)
                {
                    break;
                }
                else
                {
                    beta /= p;
                }
            }
        }
    }

    return SpectrumSample(0);
}

} // namespace bulbit
