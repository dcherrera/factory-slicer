/**
 * Factory Slicer - CLI tool for converting 3D models to G-code
 *
 * Based on libslic3r from OrcaSlicer
 * License: AGPL v3
 */

#include <iostream>
#include <fstream>
#include <string>
#include <exception>
#include <memory>

// libslic3r headers
#include "libslic3r/libslic3r.h"
#include "libslic3r/Model.hpp"
#include "libslic3r/Print.hpp"
#include "libslic3r/PrintConfig.hpp"
#include "libslic3r/GCode.hpp"
#include "libslic3r/Format/STL.hpp"
#include "libslic3r/Format/3mf.hpp"
#include "libslic3r/Format/AMF.hpp"
#include "libslic3r/Format/OBJ.hpp"

#ifdef HAVE_OCCT
#include "libslic3r/Format/STEP.hpp"
#endif

#include "libslic3r_version.h"

using namespace Slic3r;

// Print usage information
void print_usage(const char* program_name) {
    std::cout << "\n";
    std::cout << SLIC3R_APP_NAME << " v" << SLIC3R_VERSION << "\n";
    std::cout << "CLI tool for converting 3D models to G-code\n";
    std::cout << "\n";
    std::cout << "Usage:\n";
    std::cout << "  " << program_name << " <input_file> [options]\n";
    std::cout << "\n";
    std::cout << "Arguments:\n";
    std::cout << "  input_file              3D model file (.stl, .3mf, .amf, .obj)\n";
    std::cout << "\n";
    std::cout << "Options:\n";
    std::cout << "  -o, --output FILE       Output G-code file (default: input_file.gcode)\n";
    std::cout << "  -c, --config FILE       Configuration file (JSON, INI, or 3MF config)\n";
    std::cout << "  -v, --verbose           Verbose output\n";
    std::cout << "  -h, --help              Show this help message\n";
    std::cout << "  --version               Show version information\n";
    std::cout << "\n";
    std::cout << "Examples:\n";
    std::cout << "  " << program_name << " model.stl\n";
    std::cout << "  " << program_name << " model.stl -o output.gcode\n";
    std::cout << "  " << program_name << " model.3mf -c profile.ini -v\n";
    std::cout << "\n";
    std::cout << "Supported formats:\n";
    std::cout << "  Input:  .stl, .3mf, .amf, .obj";
#ifdef HAVE_OCCT
    std::cout << ", .step, .stp";
#endif
    std::cout << "\n";
    std::cout << "  Output: .gcode\n";
    std::cout << "\n";
}

// Print version information
void print_version() {
    std::cout << SLIC3R_APP_NAME << " version " << SLIC3R_VERSION << "\n";
    std::cout << "Build: " << SLIC3R_BUILD_ID << "\n";
    std::cout << "Git commit: " << GIT_COMMIT_HASH << "\n";
    std::cout << "\n";
    std::cout << "Based on OrcaSlicer's libslic3r\n";
    std::cout << "License: AGPL v3\n";
    std::cout << "\n";
}

// Load 3D model from file
bool load_model(const std::string& filename, Model& model) {
    try {
        std::cout << "Loading model: " << filename << "\n";

        // Detect file format by extension
        std::string ext = filename.substr(filename.find_last_of('.'));
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

        if (ext == ".stl") {
            TriangleMesh mesh;
            if (!load_stl(filename.c_str(), &mesh)) {
                std::cerr << "Error: Failed to load STL file\n";
                return false;
            }
            ModelObject* obj = model.add_object();
            obj->name = filename;
            obj->add_volume(mesh);
        }
        else if (ext == ".3mf") {
            DynamicPrintConfig config;
            ConfigSubstitutionContext substitutions;
            if (!load_3mf(filename.c_str(), &config, &substitutions, &model, false)) {
                std::cerr << "Error: Failed to load 3MF file\n";
                return false;
            }
        }
        else if (ext == ".amf") {
            DynamicPrintConfig config;
            ConfigSubstitutionContext substitutions;
            if (!load_amf(filename.c_str(), &config, &substitutions, &model, false)) {
                std::cerr << "Error: Failed to load AMF file\n";
                return false;
            }
        }
        else if (ext == ".obj") {
            DynamicPrintConfig config;
            if (!load_obj(filename.c_str(), &model)) {
                std::cerr << "Error: Failed to load OBJ file\n";
                return false;
            }
        }
#ifdef HAVE_OCCT
        else if (ext == ".step" || ext == ".stp") {
            if (!load_step(filename.c_str(), &model)) {
                std::cerr << "Error: Failed to load STEP file\n";
                return false;
            }
        }
#endif
        else {
            std::cerr << "Error: Unsupported file format: " << ext << "\n";
            return false;
        }

        if (model.objects.empty()) {
            std::cerr << "Error: No objects found in model file\n";
            return false;
        }

        std::cout << "Model loaded: " << model.objects.size() << " object(s)\n";
        return true;

    } catch (const std::exception& ex) {
        std::cerr << "Error loading model: " << ex.what() << "\n";
        return false;
    }
}

// Create default print configuration
DynamicPrintConfig create_default_config() {
    DynamicPrintConfig config;

    // Basic settings for PLA printing
    config.set_key_value("layer_height", new ConfigOptionFloat(0.2));
    config.set_key_value("first_layer_height", new ConfigOptionFloat(0.2));
    config.set_key_value("nozzle_diameter", new ConfigOptionFloats({0.4}));

    // Perimeters
    config.set_key_value("perimeters", new ConfigOptionInt(2));
    config.set_key_value("top_solid_layers", new ConfigOptionInt(4));
    config.set_key_value("bottom_solid_layers", new ConfigOptionInt(3));

    // Infill
    config.set_key_value("fill_density", new ConfigOptionPercent(15));
    config.set_key_value("fill_pattern", new ConfigOptionEnum<InfillPattern>(ipGrid));

    // Speeds (mm/s)
    config.set_key_value("print_speed", new ConfigOptionFloat(60));
    config.set_key_value("travel_speed", new ConfigOptionFloat(150));
    config.set_key_value("first_layer_speed", new ConfigOptionFloat(30));

    // Temperatures
    config.set_key_value("nozzle_temperature", new ConfigOptionInts({210}));
    config.set_key_value("nozzle_temperature_initial_layer", new ConfigOptionInts({215}));
    config.set_key_value("bed_temperature", new ConfigOptionInts({60}));
    config.set_key_value("bed_temperature_initial_layer_single", new ConfigOptionInts({60}));

    // Retraction
    config.set_key_value("retraction_length", new ConfigOptionFloats({0.8}));
    config.set_key_value("retraction_speed", new ConfigOptionFloats({40}));

    // Build volume (default 220x220x250)
    config.set_key_value("printable_width", new ConfigOptionFloat(220));
    config.set_key_value("printable_height", new ConfigOptionFloat(220));
    config.set_key_value("printable_depth", new ConfigOptionFloat(250));

    // Other settings
    config.set_key_value("support_material", new ConfigOptionBool(false));
    config.set_key_value("brim_width", new ConfigOptionFloat(0));
    config.set_key_value("skirts", new ConfigOptionInt(1));
    config.set_key_value("skirt_distance", new ConfigOptionFloat(6));

    return config;
}

int main(int argc, char** argv) {
    try {
        // Parse command line arguments
        if (argc < 2) {
            print_usage(argv[0]);
            return 1;
        }

        std::string input_file;
        std::string output_file;
        std::string config_file;
        bool verbose = false;

        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];

            if (arg == "-h" || arg == "--help") {
                print_usage(argv[0]);
                return 0;
            }
            else if (arg == "--version") {
                print_version();
                return 0;
            }
            else if (arg == "-v" || arg == "--verbose") {
                verbose = true;
            }
            else if (arg == "-o" || arg == "--output") {
                if (i + 1 < argc) {
                    output_file = argv[++i];
                } else {
                    std::cerr << "Error: --output requires an argument\n";
                    return 1;
                }
            }
            else if (arg == "-c" || arg == "--config") {
                if (i + 1 < argc) {
                    config_file = argv[++i];
                } else {
                    std::cerr << "Error: --config requires an argument\n";
                    return 1;
                }
            }
            else if (arg[0] == '-') {
                std::cerr << "Error: Unknown option: " << arg << "\n";
                print_usage(argv[0]);
                return 1;
            }
            else {
                if (input_file.empty()) {
                    input_file = arg;
                } else {
                    std::cerr << "Error: Multiple input files specified\n";
                    return 1;
                }
            }
        }

        if (input_file.empty()) {
            std::cerr << "Error: No input file specified\n";
            print_usage(argv[0]);
            return 1;
        }

        // Default output file
        if (output_file.empty()) {
            output_file = input_file.substr(0, input_file.find_last_of('.')) + ".gcode";
        }

        // Print banner
        if (verbose) {
            print_version();
        }

        // Load the model
        Model model;
        if (!load_model(input_file, model)) {
            return 1;
        }

        // Create print configuration
        DynamicPrintConfig config = create_default_config();

        if (!config_file.empty()) {
            std::cout << "Loading config from: " << config_file << "\n";
            // TODO: Implement config file loading (INI, JSON)
            std::cerr << "Warning: Config file loading not yet implemented, using defaults\n";
        }

        // Create Print object
        std::cout << "Preparing print...\n";
        Print print;

        // Apply model and config
        print.apply(model, config);

        // Validate
        std::string validation_error = print.validate();
        if (!validation_error.empty()) {
            std::cerr << "Validation error: " << validation_error << "\n";
            return 1;
        }

        // Process (slice)
        std::cout << "Slicing...\n";
        print.process();

        // Export G-code
        std::cout << "Generating G-code...\n";
        GCodeProcessorResult* result = nullptr;
        ThumbnailsParams thumbnail_params;

        print.export_gcode(output_file, result, &thumbnail_params);

        std::cout << "\n✓ Success!\n";
        std::cout << "G-code saved to: " << output_file << "\n";

        // Print statistics
        const PrintStatistics& stats = print.print_statistics();
        std::cout << "\nPrint Statistics:\n";
        std::cout << "  Estimated print time: " << (int)(stats.estimated_normal_print_time / 60) << " minutes\n";
        std::cout << "  Filament used: " << (int)(stats.total_used_filament / 1000) << " m\n";
        std::cout << "  Material volume: " << (int)stats.total_extruded_volume << " mm³\n";

        if (stats.total_weight > 0) {
            std::cout << "  Weight: " << (int)stats.total_weight << " g\n";
        }
        if (stats.total_cost > 0) {
            std::cout << "  Cost: $" << stats.total_cost << "\n";
        }

        std::cout << "\n";
        return 0;

    } catch (const std::exception& ex) {
        std::cerr << "\nFatal error: " << ex.what() << "\n\n";
        return 1;
    } catch (...) {
        std::cerr << "\nFatal error: Unknown exception\n\n";
        return 1;
    }
}
