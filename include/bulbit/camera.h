#pragma once

#include "filters.h"
#include "intersectable.h"
#include "ray.h"
#include "spectrum.h"

namespace bulbit
{

class Medium;

// Camera importance equivalant to LightSampleLi
struct CameraSampleWi
{
    CameraSampleWi() = default;
    CameraSampleWi(Spectrum Wi, Vec3 wi, Float pdf, Point2 p_raster, Point3 p_aperture, Vec3 normal, const Medium* medium)
        : Wi{ Wi }
        , wi{ wi }
        , pdf{ pdf }
        , p_raster{ p_raster }
        , p_aperture{ p_aperture }
        , normal{ normal }
        , medium{ medium }
    {
    }

    Spectrum Wi;
    Vec3 wi;
    Float pdf;
    Point2 p_raster;
    Point3 p_aperture;
    Vec3 normal;
    const Medium* medium;
};

struct SampledCameraSampleWi
{
    SampledCameraSampleWi() = default;
    SampledCameraSampleWi(
        SpectrumSample Wi, Vec3 wi, Float pdf, Point2 p_raster, Point3 p_aperture, Vec3 normal, const Medium* medium
    )
        : Wi{ Wi }
        , wi{ wi }
        , pdf{ pdf }
        , p_raster{ p_raster }
        , p_aperture{ p_aperture }
        , normal{ normal }
        , medium{ medium }
    {
    }

    SpectrumSample Wi;
    Vec3 wi;
    Float pdf;
    Point2 p_raster;
    Point3 p_aperture;
    Vec3 normal;
    const Medium* medium;
};

struct PrimaryRay
{
    Ray ray;
    Float weight;
};

struct CameraInfo;

class Camera
{
public:
    static Camera* Create(Allocator& alloc, const CameraInfo& camera_info, const Filter* filter);
    static inline std::unique_ptr<Filter> default_filter = std::make_unique<GaussianFilter>();

    Camera(const Point2i& resolution, const Medium* medium, const Filter* filter)
        : resolution{ resolution }
        , medium{ medium }
        , filter{ filter }
    {
    }
    virtual ~Camera() = default;

    // Sample a primary ray by importance sampling a reconstruction filter
    virtual void SampleRay(PrimaryRay* out_ray, const Point2i& pixel, Point2 u0, Point2 u1) const = 0;

    // Image measurement importance functions
    virtual Spectrum We(const Ray& ray, Point2* p_raster = nullptr) const;
    virtual SpectrumSample We(const Ray& ray, const WavelengthSample& lambda, Point2* p_raster = nullptr) const;
    virtual void PDF_We(Float* pdf_p, Float* pdf_w, const Ray& ray) const;
    virtual bool SampleWi(CameraSampleWi* sample, const Intersection& ref, Point2 u) const;
    virtual bool SampleWi(SampledCameraSampleWi* sample, const Intersection& ref, Point2 u, const WavelengthSample& lambda) const;

    const Point2i& GetScreenResolution() const;
    const Medium* GetMedium() const;
    const Filter* GetFilter() const;

protected:
    Point2i resolution;
    const Medium* medium;
    const Filter* filter;
};

inline const Point2i& Camera::GetScreenResolution() const
{
    return resolution;
}

inline const Medium* Camera::GetMedium() const
{
    return medium;
}

inline const Filter* Camera::GetFilter() const
{
    return filter;
}

inline Spectrum Camera::We(const Ray& ray, Point2* p_raster) const
{
    BulbitAssert(false && "Not implemented");
    BulbitNotUsed(ray);
    BulbitNotUsed(p_raster);
    return Spectrum::black;
}

inline void Camera::PDF_We(Float* pdf_p, Float* pdf_w, const Ray& ray) const
{
    BulbitAssert(false && "Not implemented");
    BulbitNotUsed(pdf_p);
    BulbitNotUsed(pdf_w);
    BulbitNotUsed(ray);
}

inline SpectrumSample Camera::We(const Ray& ray, const WavelengthSample& lambda, Point2* p_raster) const
{
    BulbitNotUsed(ray);
    BulbitNotUsed(lambda);
    BulbitNotUsed(p_raster);
    BulbitAssert(false && "Not implemented");
    return SpectrumSample(0);
}

inline bool Camera::SampleWi(CameraSampleWi* sample, const Intersection& ref, Point2 u) const
{
    BulbitAssert(false && "Not implemented");
    BulbitNotUsed(sample);
    BulbitNotUsed(ref);
    BulbitNotUsed(u);
    return false;
}

inline bool Camera::SampleWi(
    SampledCameraSampleWi* sample, const Intersection& ref, Point2 u, const WavelengthSample& lambda
) const
{
    BulbitNotUsed(sample);
    BulbitNotUsed(ref);
    BulbitNotUsed(u);
    BulbitNotUsed(lambda);
    BulbitAssert(false && "Not implemented");
    return false;
}

} // namespace bulbit
