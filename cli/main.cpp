#if defined(_WIN32) && defined(_DEBUG)
#include <crtdbg.h>
#endif

#include "samples.h"
#include "scene_loader.h"
#include "util.h"

static void PrintHelp()
{
    std::cout << "\nUsage:\n";
    std::cout << "  bbcli [options] <scene.xml | sample_name> [<scene.xml | sample_name>...]\n";
    std::cout << "\n";
    std::cout << "Options:\n";
    std::cout << "  -t <num_threads>          Number of threads to use  (default: hardware concurrency)\n";
    std::cout << "  -o <output_file>          Output file name  (default: from scene or auto-generated)\n";
    std::cout << "  -s <samples_per_pixel>    Samples per pixel  (default: from scene)\n";
    std::cout << "  -b <max_bounces>          Maximum path bounces  (default: from scene)\n";
    std::cout << "  -i <integrator>           Select integrator by index  (default: from scene)\n";
    std::cout << "  -r <image_scale>          Scale the output image resolution  (default: 1)\n";
    std::cout << "  --list-integrators        List all available integrators\n";
    std::cout << "  --list-samples            List all built-in sample scenes\n";
    std::cout << "  --options                 Show advanced options\n";
    std::cout << "  --help                    Show this help message\n";
    std::cout << "\n";
    std::cout << "Arguments:\n";
    std::cout << "  <scene.xml>               Path to scene file to render\n";
    std::cout << "  <sample_name>             Name of built-in sample scene (e.g., cornell-box)\n";
    std::cout << "\n";
    std::cout << "Examples:\n";
    std::cout << "  bbcli scene.xml\n";
    std::cout << "  bbcli cornell-box\n";
    std::cout << "  bbcli -r 2 -o render.hdr cornell-box cornell-box-caustics\n";
}

static void PrintOptions()
{
    std::cout << "\nAdvanced Options:\n";
    std::cout << "Photon mapping options\n";
    std::cout << "  --photons <num_photons>              Number of photons  (default: from scene)\n";
    std::cout << "  --sample-direct-light <0|1>          Enable direct light sampling (0 = off, 1 = on)\n";
    std::cout << "  --initial-radius <radius>            Initial surface photon merging radius\n";
    std::cout << "  --initial-radius-volume <radius>     Initial volume photon merging radius\n\n";
    std::cout << "ReSTIR options\n";
    std::cout << "  --spatial-radius <radius>            Spatial reuse radius (ReSTIR DI/PT)\n";
    std::cout << "  --spatial-samples <count>            Number of spatial neighbors (ReSTIR DI/PT)\n";
    std::cout << "  --m-light <count>                    Number of light candidates (ReSTIR DI)\n";
    std::cout << "  --m-bsdf <count>                     Number of BSDF candidates (ReSTIR DI)\n";
    std::cout << "  --include-visibility <0|1>           Include visibility in RIS step (ReSTIR DI)\n";
}

int main(int argc, const char* argv[])
{
#if defined(_WIN32) && defined(_DEBUG)
    // Enable memory-leak reports
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif

    if (argc <= 1 || std::string(argv[1]) == "--help")
    {
        PrintHelp();
        return 0;
    }

    if (std::string(argv[1]) == "--options")
    {
        PrintOptions();
        return 0;
    }

    int32 num_threads = std::thread::hardware_concurrency();
    std::string output_file = "";
    int32 spp = 0;
    int32 integrator = -1;
    int32 max_bounces = -1;
    float scale = 1;

    int32 num_photons = -1;
    int32 sample_direct_light = -1;
    Float initial_radius_surface = -1;
    Float initial_radius_volume = -1;

    Float spatial_radius = -1;
    int32 spatial_samples = -1;
    int32 M_light = -1;
    int32 M_bsdf = -1;
    int32 include_visibility = -1;

    std::vector<std::string> inputs;

    for (int32 i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];

        if (arg == "-t" && i + 1 < argc)
        {
            num_threads = std::stoi(argv[++i]);
        }
        else if (arg == "-o" && i + 1 < argc)
        {
            output_file = argv[++i];
        }
        else if (arg == "-s" && i + 1 < argc)
        {
            spp = std::stoi(argv[++i]);
        }
        else if (arg == "-b" && i + 1 < argc)
        {
            max_bounces = std::stoi(argv[++i]);
        }
        else if (arg == "--photons" && i + 1 < argc)
        {
            num_photons = std::stoi(argv[++i]);
        }
        else if (arg == "--sample-direct-light" && i + 1 < argc)
        {
            sample_direct_light = std::stoi(argv[++i]);
        }
        else if (arg == "--initial-radius" && i + 1 < argc)
        {
            initial_radius_surface = std::stof(argv[++i]);
        }
        else if (arg == "--initial-radius-volume" && i + 1 < argc)
        {
            initial_radius_volume = std::stof(argv[++i]);
        }
        else if (arg == "-i" && i + 1 < argc)
        {
            integrator = std::stoi(argv[++i]);
        }
        else if (arg == "-r" && i + 1 < argc)
        {
            scale = std::stof(argv[++i]);
        }
        else if (arg == "--spatial-radius" && i + 1 < argc)
        {
            spatial_radius = std::stof(argv[++i]);
        }
        else if (arg == "--spatial-samples" && i + 1 < argc)
        {
            spatial_samples = std::stoi(argv[++i]);
        }
        else if (arg == "--m-light" && i + 1 < argc)
        {
            M_light = std::stoi(argv[++i]);
        }
        else if (arg == "--m-bsdf" && i + 1 < argc)
        {
            M_bsdf = std::stoi(argv[++i]);
        }
        else if (arg == "--include-visibility" && i + 1 < argc)
        {
            include_visibility = std::stoi(argv[++i]);
        }
        else if (arg == "--list-samples")
        {
            std::cout << "Available built-in samples:\n";
            for (const auto& sample : Sample::samples)
            {
                std::cout << "  - " << sample.first << '\n';
            }
            return 0;
        }
        else if (arg == "--list-integrators")
        {
            for (size_t i = 0; i < integrator_list.size(); ++i)
            {
                std::cout << std::format("  - {:>2}: {}", i, integrator_list[i]) << '\n';
            }

            return 0;
        }
        else if (arg == "--options")
        {
            PrintOptions();
            return 0;
        }
        else
        {
            inputs.push_back(arg);
        }
    }

    if (inputs.size() == 0)
    {
        std::cerr << "Error: No scene file or sample name provided.\n";
        return 1;
    }

    ThreadPool::global_thread_pool.reset(new ThreadPool(num_threads));

    for (const std::string& input : inputs)
    {
        std::cout << "\n--- " << input << " ---\n";
        std::cout << "\rLoading scene.. " << std::flush;

        Timer timer;
        RendererInfo ri;

        bool result = Sample::Get(&ri, input);
        if (!result)
        {
            result = LoadScene(&ri, input.c_str());
        }

        if (!result)
        {
            std::cerr << "Failed to load scene or sample: " << input << '\n';
            continue;
        }

        if (spp > 0) ri.camera_info.sampler_info.spp = spp;
        if (max_bounces >= 0) ri.integrator_info.max_bounces = max_bounces;
        if (num_photons >= 0) ri.integrator_info.n_photons = num_photons;
        if (sample_direct_light >= 0) ri.integrator_info.sample_direct_light = bool(sample_direct_light);
        if (initial_radius_surface >= 0) ri.integrator_info.initial_radius_surface = initial_radius_surface;
        if (initial_radius_volume >= 0) ri.integrator_info.initial_radius_volume = initial_radius_volume;
        if (integrator >= 0 && integrator < integrator_list.size()) ri.integrator_info.type = IntegratorType(integrator);
        if (spatial_radius >= 0) ri.integrator_info.spatial_radius = spatial_radius;
        if (spatial_samples >= 0) ri.integrator_info.spatial_samples = spatial_samples;
        if (M_light >= 0) ri.integrator_info.M_light = M_light;
        if (M_bsdf >= 0) ri.integrator_info.M_bsdf = M_bsdf;
        if (include_visibility >= 0) ri.integrator_info.include_visibility = bool(include_visibility);
        ri.camera_info.film_info.resolution *= scale;

        std::cout << "\rLoading scene.. " << timer.Mark() << "s" << std::endl;
        std::cout << "Primitives: " << ri.scene.GetPrimitives().size() << ", Lights: " << ri.scene.GetLights().size()
                  << std::endl;

        std::cout << "\rBuilding acceleration structure.. " << std::flush;
        BVH accel(ri.scene.GetPrimitives());
        std::cout << "\rBuilding acceleration structure.. " << timer.Mark() << "s" << std::endl;

        Allocator alloc;

        Filter* filter = Filter::Create(alloc, ri.camera_info.film_info.filter_info);
        if (!filter)
        {
            std::cerr << "Failed to create pixel filter" << std::endl;
            return 0;
        }

        Camera* camera = Camera::Create(alloc, ri.camera_info, filter);
        if (!camera)
        {
            std::cerr << "Failed to create camera" << std::endl;
            return 0;
        }

        Sampler* sampler = Sampler::Create(alloc, ri.camera_info.sampler_info);
        if (!sampler)
        {
            std::cerr << "Failed to sampler" << std::endl;
            return 0;
        }

        std::cout << "\rInitializing integrator.. " << std::flush;
        Integrator* integrator = Integrator::Create(alloc, ri.integrator_info, &accel, ri.scene.GetLights(), sampler);
        if (!integrator)
        {
            std::cerr << "Failed to create integrator" << std::endl;
            return 0;
        }

        std::cout << "\rInitializing integrator.. " << timer.Mark() << "s" << std::endl;
        Rendering* rendering = integrator->Render(alloc, camera);
        rendering->WaitAndLogProgress();

        double render_time = timer.Mark();
        std::cout << "\nComplete " << render_time << 's' << std::endl;

        Image3 image = rendering->GetFilm().GetRenderedImage();

        std::string filename = output_file.size() == 0 ? ri.camera_info.film_info.filename : output_file;
        if (filename.size() == 0)
        {
            filename = std::format(
                "bulbit_render_{}x{}_s{}_d{}_t{}s.hdr", image.width, image.height, ri.camera_info.sampler_info.spp,
                ri.integrator_info.max_bounces, render_time
            );
        }

        if (!(filename.ends_with(".jpg") || filename.ends_with(".png") || filename.ends_with(".hdr")))
        {
            std::cout << "\nWarning: Unsupported file format for '" << input << "'\n";
            std::cout << "Supported formats are: .jpg, .png, .hdr\n";
            std::cout << "Saving as PNG instead.\n";

            std::filesystem::path original(filename);
            filename = original.replace_extension(".png").string();
        }

        filename = NextFileName(filename).string();
        WriteImage(image, filename.c_str());

        alloc.delete_object(rendering);
        alloc.delete_object(integrator);
        alloc.delete_object(sampler);
        alloc.delete_object(camera);
        alloc.delete_object(filter);

        // system(filename.c_str());
    }

    return 0;
}
