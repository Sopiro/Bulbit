#include "bulbit/frame.h"
#include "bulbit/material.h"
#include "bulbit/sampling.h"
#include "bulbit/shapes.h"

namespace bulbit
{

static Point2 ComputeTexCoord(const Vec3& v)
{
    Float theta = std::acos(Clamp(v.y, -1, 1));
    Float r = std::atan2(v.z, v.x);
    Float phi = r < 0 ? r + two_pi : r;

    return Point2(phi * inv_two_pi, 1 - theta * inv_pi);
}

Sphere::Sphere(const Point3& center, Float radius)
    : transform{ center, identity }
    , radius{ radius }
{
}

Sphere::Sphere(const Transform& transform, Float radius)
    : transform{ transform }
    , radius{ radius }
{
}

AABB Sphere::GetAABB() const
{
    return AABB(transform.p - Vec3(radius), transform.p + Vec3(radius));
}

bool Sphere::Intersect(Intersection* isect, const Ray& ray, Float t_min, Float t_max) const
{
    Ray r = MulT(transform, ray);

    Point3 oc = r.o;
    Float a = Length2(r.d);
    Float half_b = Dot(oc, r.d);
    Float c = Length2(oc) - Sqr(radius);

    Float discriminant = half_b * half_b - a * c;
    if (discriminant < 0)
    {
        return false;
    }
    Float sqrt_d = std::sqrt(discriminant);

    // Find the nearest root that lies in the acceptable range.
    Float root = (-half_b - sqrt_d) / a;
    if (root < t_min || t_max < root)
    {
        root = (-half_b + sqrt_d) / a;
        if (root < t_min || t_max < root)
        {
            return false;
        }
    }

    // Found intersection

    Point3 point = r.At(root);
    Vec3 normal = Normalize(point / radius);

    isect->t = root;
    isect->point = Mul(transform, point);
    isect->uv = ComputeTexCoord(normal);

    Vec3 n = transform.q.Rotate(normal);
    Vec3 t;
    if (std::fabs(n.y) < 1 - 1e-4f)
    {
        t = Normalize(Cross(y_axis, n));
    }
    else
    {
        t = Normalize(Cross(n, x_axis));
    }

    SetFaceNormal(isect, ray.d, n, n, t);

    return true;
}

bool Sphere::IntersectAny(const Ray& ray, Float t_min, Float t_max) const
{
    Ray r = MulT(transform, ray);

    Point3 oc = r.o;
    Float a = Length2(r.d);
    Float half_b = Dot(oc, r.d);
    Float c = Length2(oc) - Sqr(radius);

    Float discriminant = half_b * half_b - a * c;
    if (discriminant < 0)
    {
        return false;
    }
    Float sqrt_d = std::sqrt(discriminant);

    // Find the nearest root that lies in the acceptable range.
    Float root = (-half_b - sqrt_d) / a;
    if (root < t_min || t_max < root)
    {
        root = (-half_b + sqrt_d) / a;
        if (root < t_min || t_max < root)
        {
            return false;
        }
    }

    return true;
}

ShapeSample Sphere::Sample(Point2 u) const
{
    ShapeSample sample;
    sample.normal = SampleUniformSphere(u);
    sample.point = transform.p + sample.normal * radius;

    Float area = four_pi * Sqr(radius);
    sample.pdf = 1 / area;
    sample.uv = ComputeTexCoord(sample.normal);

    return sample;
}

Float Sphere::PDF(const Intersection& isect) const
{
    BulbitNotUsed(isect);

    return 1 / (four_pi * Sqr(radius));
}

ShapeSample Sphere::Sample(const Point3& ref, Point2 u) const
{
    Vec3 direction = transform.p - ref;
    Float distance = direction.Normalize();
    Float distance_squared = Sqr(distance);

    if (distance_squared <= Sqr(radius))
    {
        // The reference point is inside the sphere, so there is no visible cone to sample.
        // Sample the whole surface uniformly and convert the density to solid angle measure.
        ShapeSample sample = Sample(u);

        Vec3 d = sample.point - ref;
        Float d2 = Length2(d);
        Float cosine = (d2 > 0) ? AbsDot(d, sample.normal) / std::sqrt(d2) : 0;

        sample.pdf = (cosine > 0) ? sample.pdf * d2 / cosine : 0;
        return sample;
    }

    Float cos_theta_max = std::sqrt(1 - Sqr(radius) / distance_squared);
    Float z = 1 + u[1] * (cos_theta_max - 1);

    Float phi = two_pi * u[0];

    Float sin_theta = std::sqrt(1 - z * z);
    Float x = std::cos(phi) * sin_theta;
    Float y = std::sin(phi) * sin_theta;

    Vec3 d(x, y, z);

    Float s = distance * z - std::sqrt(Sqr(radius) - distance_squared * sin_theta * sin_theta);

    Frame frame(direction);

    Vec3 ref2p = frame.FromLocal(d) * s;

    Float solid_angle = two_pi * (1 - cos_theta_max);

    ShapeSample sample;
    sample.point = ref + ref2p;
    sample.normal = Normalize(sample.point - transform.p);
    sample.pdf = 1 / solid_angle;
    sample.uv = ComputeTexCoord(sample.normal);

    return sample;
}

Float Sphere::EvaluatePDF(const Ray& ray) const
{
    Intersection isect;
    if (Intersect(&isect, ray, Ray::epsilon, infinity) == false)
    {
        return 0.0f;
    }

    return PDF(isect, ray);
}

Float Sphere::PDF(const Intersection& isect, const Ray& isect_ray) const
{
    Float distance_squared = Length2(transform.p - isect_ray.o);
    if (distance_squared <= Sqr(radius))
    {
        // The ray starts inside the sphere, where the surface is sampled uniformly by area
        Float d2 = Sqr(isect.t) * Length2(isect_ray.d);
        Float cosine = std::fabs(Dot(isect_ray.d, isect.normal) / Length(isect_ray.d));

        return (cosine > 0) ? d2 / (cosine * Area()) : 0.0f;
    }

    Float cos_theta_max = std::sqrt(1 - Sqr(radius) / distance_squared);
    Float solid_angle = two_pi * (1 - cos_theta_max);

    return 1 / solid_angle;
}

Float Sphere::Area() const
{
    return four_pi * Sqr(radius);
}

} // namespace bulbit