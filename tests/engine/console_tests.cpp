#include "core/result.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>

#include "console/cmd/application.hpp"
#include "console/cmd/help.hpp"
#include "console/core/kernel.hpp"
#include "console/core/parser.hpp"
#include "console/frontend/argv.hpp"
#include "io/json.hpp"

namespace delta::grfx::console {
    namespace {

        TEST_CASE("ConsoleParser handles command options") {
            ConsoleParser const                   parser;
            core::Result<CommandInvocation> const result =
                parser.parseLine("render-shot --width 640 --output a.png");

            CHECK(result.has_value());
            if (!result.has_value()) {
                return;
            }
            CHECK(result->command_name == "render-shot");
            CHECK(result->options.at("width") == "640");
            CHECK(result->options.at("output") == "a.png");
        }

        TEST_CASE("ConsoleParser handles equals options and boolean flags") {
            ConsoleParser const                   parser;
            core::Result<CommandInvocation> const result =
                parser.parseLine("render-shot --width=640 --dry-run");

            CHECK(result.has_value());
            if (!result.has_value()) {
                return;
            }
            CHECK(result->options.at("width") == "640");
            CHECK(result->options.at("dry-run") == "true");
        }

        TEST_CASE("ConsoleKernel rejects unknown options from command spec") {
            ConsoleKernel kernel;
            kernel.registerCommand(
                CommandSpec{
                    .name                = "sample",
                    .aliases             = {},
                    .help                = {},
                    .allowed_options     = {"known"},
                    .min_positional_args = 0,
                    .max_positional_args = 0,
                },
                [](CommandInvocation const &) {
                    return CommandReport{};
                }
            );

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "sample --unknown",
                .command_name    = "sample",
                .positional_args = {},
                .options         = {{"unknown", "true"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("ConsoleKernel treats empty allowed options as no options") {
            ConsoleKernel kernel;
            kernel.registerCommand(
                CommandSpec{
                    .name                = "sample",
                    .aliases             = {},
                    .help                = {},
                    .allowed_options     = {},
                    .min_positional_args = 0,
                    .max_positional_args = 0,
                },
                [](CommandInvocation const &) {
                    return CommandReport{};
                }
            );

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "sample --bad",
                .command_name    = "sample",
                .positional_args = {},
                .options         = {{"bad", "true"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("CommandRegistry rejects duplicate command names and aliases") {
            ConsoleKernel kernel;
            auto const    noop = [](CommandInvocation const &) {
                return CommandReport{};
            };

            bool const first_registered = kernel.registerCommand(
                CommandSpec{
                    .name                = "sample",
                    .aliases             = {"s"},
                    .help                = {},
                    .allowed_options     = {},
                    .min_positional_args = 0,
                    .max_positional_args = 0,
                },
                noop
            );
            bool const duplicate_name_registered = kernel.registerCommand(
                CommandSpec{
                    .name                = "sample",
                    .aliases             = {},
                    .help                = {},
                    .allowed_options     = {},
                    .min_positional_args = 0,
                    .max_positional_args = 0,
                },
                noop
            );
            bool const duplicate_alias_registered = kernel.registerCommand(
                CommandSpec{
                    .name                = "other",
                    .aliases             = {"s"},
                    .help                = {},
                    .allowed_options     = {},
                    .min_positional_args = 0,
                    .max_positional_args = 0,
                },
                noop
            );
            bool const alias_matches_name_registered = kernel.registerCommand(
                CommandSpec{
                    .name                = "third",
                    .aliases             = {"third"},
                    .help                = {},
                    .allowed_options     = {},
                    .min_positional_args = 0,
                    .max_positional_args = 0,
                },
                noop
            );
            bool const duplicate_local_alias_registered = kernel.registerCommand(
                CommandSpec{
                    .name                = "fourth",
                    .aliases             = {"f", "f"},
                    .help                = {},
                    .allowed_options     = {},
                    .min_positional_args = 0,
                    .max_positional_args = 0,
            },
                noop
            );

            CHECK(first_registered);
            CHECK_FALSE(duplicate_name_registered);
            CHECK_FALSE(duplicate_alias_registered);
            CHECK_FALSE(alias_matches_name_registered);
            CHECK_FALSE(duplicate_local_alias_registered);
        }

        TEST_CASE("CommandRegistry resolves aliases through kernel") {
            ConsoleKernel kernel;
            kernel.registerCommand(
                CommandSpec{
                    .name                = "sample",
                    .aliases             = {"s"},
                    .help                = {},
                    .allowed_options     = {},
                    .min_positional_args = 0,
                    .max_positional_args = 0,
                },
                [](CommandInvocation const &) {
                    CommandReport result;
                    result.stdout_lines.push_back("ok");
                    return result;
                }
            );

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "s",
                .command_name    = "s",
                .positional_args = {},
                .options         = {},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.succeeded());
            CHECK(result.stdout_lines.size() == 1U);
        }

        TEST_CASE("help command lists registered commands") {
            ConsoleKernel kernel;
            registerHelpCommand(kernel);
            registerClearCommand(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "help",
                .command_name    = "help",
                .positional_args = {},
                .options         = {},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.succeeded());
            CHECK(result.stdout_lines.size() >= 2U);
        }

        TEST_CASE("help and clear reject options") {
            ConsoleKernel kernel;
            registerHelpCommand(kernel);
            registerClearCommand(kernel);

            CommandReport const help_result  = kernel.execute(CommandInvocation{
                .raw_line        = "help --bad",
                .command_name    = "help",
                .positional_args = {},
                .options         = {{"bad", "true"}},
                .source          = CommandSource::Unknown,
            });
            CommandReport const clear_result = kernel.execute(CommandInvocation{
                .raw_line        = "clear --bad",
                .command_name    = "clear",
                .positional_args = {},
                .options         = {{"bad", "true"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(help_result.exit_code == 2);
            CHECK(clear_result.exit_code == 2);
        }

        TEST_CASE("argv frontend rejects option-first legacy mode shape") {
            ConsoleKernel kernel;
            registerHelpCommand(kernel);
            char  arg0[] = "delta_grfx02_console";
            char  arg1[] = "--mode";
            char  arg2[] = "render-shot";
            char *argv[] = {arg0, arg1, arg2};

            CommandReport const result = runArgv(kernel, 3, argv);

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "parse");
        }

        TEST_CASE("application commands expose scene and capture options") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            bool runtime_has_scene                  = false;
            bool runtime_has_asset                  = false;
            bool runtime_has_overlays               = false;
            bool render_shot_has_scene              = false;
            bool render_shot_has_asset              = false;
            bool render_shot_has_environment        = false;
            bool render_shot_has_capture            = false;
            bool render_shot_has_capture_output     = false;
            bool render_shot_has_overlays           = false;
            bool render_shot_has_debug_shader       = false;
            bool render_shot_has_pbr_debug          = false;
            bool render_shot_has_ibl_debug          = false;
            bool render_shot_has_ibl_backend        = false;
            bool render_shot_has_ibl_update         = false;
            bool render_shot_has_debug_texture      = false;
            bool render_shot_has_debug_texture_mode = false;
            bool render_shot_has_debug_texture_mip  = false;
            bool render_shot_has_debug_texture_face = false;
            bool render_shot_has_metadata           = false;
            for (CommandSpec const &spec: kernel.commands()) {
                if (spec.name != "runtime" && spec.name != "render-shot") {
                    continue;
                }
                bool has_scene_option        = false;
                bool has_asset_option        = false;
                bool has_capture_option      = false;
                bool has_overlay_option      = false;
                bool has_debug_shader_option = false;
                for (std::string const &option: spec.allowed_options) {
                    if (option == "scene") {
                        has_scene_option = true;
                    }
                    if (option == "asset") {
                        has_asset_option = true;
                    }
                    if (option == "environment") {
                        render_shot_has_environment = true;
                    }
                    if (option == "capture") {
                        has_capture_option = true;
                    }
                    if (option == "capture-output") {
                        render_shot_has_capture_output = true;
                    }
                    if (option == "overlays") {
                        has_overlay_option = true;
                    }
                    if (option == "static-mesh-shader") {
                        has_debug_shader_option = true;
                    }
                    if (option == "pbr-debug") {
                        render_shot_has_pbr_debug = true;
                    }
                    if (option == "ibl-debug") {
                        render_shot_has_ibl_debug = true;
                    }
                    if (option == "ibl-backend") {
                        render_shot_has_ibl_backend = true;
                    }
                    if (option == "ibl-update") {
                        render_shot_has_ibl_update = true;
                    }
                    if (option == "debug-texture") {
                        render_shot_has_debug_texture = true;
                    }
                    if (option == "debug-texture-mode") {
                        render_shot_has_debug_texture_mode = true;
                    }
                    if (option == "debug-texture-mip") {
                        render_shot_has_debug_texture_mip = true;
                    }
                    if (option == "debug-texture-face") {
                        render_shot_has_debug_texture_face = true;
                    }
                    if (option == "metadata") {
                        render_shot_has_metadata = true;
                    }
                }
                if (spec.name == "runtime") {
                    runtime_has_scene    = has_scene_option;
                    runtime_has_asset    = has_asset_option;
                    runtime_has_overlays = has_overlay_option;
                }
                if (spec.name == "render-shot") {
                    render_shot_has_scene        = has_scene_option;
                    render_shot_has_asset        = has_asset_option;
                    render_shot_has_capture      = has_capture_option;
                    render_shot_has_overlays     = has_overlay_option;
                    render_shot_has_debug_shader = has_debug_shader_option;
                }
            }

            CHECK(runtime_has_scene);
            CHECK(runtime_has_asset);
            CHECK(runtime_has_overlays);
            CHECK(render_shot_has_scene);
            CHECK(render_shot_has_asset);
            CHECK(render_shot_has_environment);
            CHECK(render_shot_has_capture);
            CHECK(render_shot_has_capture_output);
            CHECK(render_shot_has_overlays);
            CHECK(render_shot_has_debug_shader);
            CHECK(render_shot_has_pbr_debug);
            CHECK(render_shot_has_ibl_debug);
            CHECK(render_shot_has_ibl_backend);
            CHECK(render_shot_has_ibl_update);
            CHECK(render_shot_has_debug_texture);
            CHECK(render_shot_has_debug_texture_mode);
            CHECK(render_shot_has_debug_texture_mip);
            CHECK(render_shot_has_debug_texture_face);
            CHECK_FALSE(render_shot_has_metadata);
        }

        TEST_CASE("render-shot debug texture options require a texture resource name") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --debug-texture-mip 2",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"debug-texture-mip", "2"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("application commands expose asset-inspect options") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            bool found_asset_inspect = false;
            bool has_asset_option    = false;
            bool has_format_option   = false;
            for (CommandSpec const &spec: kernel.commands()) {
                if (spec.name != "asset-inspect") {
                    continue;
                }
                found_asset_inspect = true;
                for (std::string const &option: spec.allowed_options) {
                    has_asset_option  = has_asset_option || option == "asset";
                    has_format_option = has_format_option || option == "format";
                }
            }

            CHECK(found_asset_inspect);
            CHECK(has_asset_option);
            CHECK(has_format_option);
        }

        TEST_CASE("asset-inspect reports GLB material textures in text mode") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "asset-inspect --asset content://models/DamagedHelmet.glb",
                .command_name    = "asset-inspect",
                .positional_args = {},
                .options         = {{"asset", "content://models/DamagedHelmet.glb"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.succeeded());
            if (!result.succeeded()) {
                return;
            }

            bool has_counts    = false;
            bool has_base      = false;
            bool has_mr        = false;
            bool has_normal    = false;
            bool has_occlusion = false;
            bool has_emissive  = false;
            bool has_factors   = false;
            for (std::string const &line: result.stdout_lines) {
                has_counts    = has_counts || line.find("materials=1 textures=5 images=5") != std::string::npos;
                has_base      = has_base || line.find("base_color_texture=") != std::string::npos;
                has_mr        = has_mr || line.find("metallic_roughness_texture=") != std::string::npos;
                has_normal    = has_normal || line.find("normal_texture=") != std::string::npos;
                has_occlusion = has_occlusion || line.find("occlusion_texture=") != std::string::npos;
                has_emissive  = has_emissive || line.find("emissive_texture=") != std::string::npos;
                has_factors   = has_factors || (line.find("base_color_factor=") != std::string::npos &&
                                                line.find("metallic_factor=") != std::string::npos &&
                                                line.find("roughness_factor=") != std::string::npos);
            }
            CHECK(has_counts);
            CHECK(has_base);
            CHECK(has_mr);
            CHECK(has_normal);
            CHECK(has_occlusion);
            CHECK(has_emissive);
            CHECK(has_factors);
        }

        TEST_CASE("asset-inspect reports GLB texture load status in JSON mode") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "asset-inspect --asset content://models/DamagedHelmet.glb --format json",
                .command_name    = "asset-inspect",
                .positional_args = {},
                .options         = {{"asset", "content://models/DamagedHelmet.glb"}, {"format", "json"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.succeeded());
            CHECK(result.stdout_lines.size() == 1U);
            if (!result.succeeded() || result.stdout_lines.empty()) {
                return;
            }

            core::Result<io::json::JsonReader> json = io::json::JsonReader::parseObject(
                result.stdout_lines.front(),
                "asset-inspect"
            );
            CHECK(core::ok(json));
            if (!core::ok(json)) {
                return;
            }

            auto const &root          = json->value();
            auto const &texture_loads = root.at("texture_loads");
            auto const &materials     = root.at("materials");
            CHECK(materials.at(0).at("normal_texture").is_number_unsigned());
            CHECK(materials.at(0).at("base_color_factor").is_array());
            CHECK(materials.at(0).at("metallic_factor").is_number());
            CHECK(materials.at(0).at("roughness_factor").is_number());
            CHECK(materials.at(0).at("emissive_factor").is_array());
            CHECK(materials.at(0).at("alpha_mode").is_string());
            CHECK(texture_loads.is_array());
            CHECK(texture_loads.size() >= 5U);
            for (auto const &load: texture_loads) {
                CHECK(load.at("ok").get<bool>());
            }
        }

        TEST_CASE("asset-inspect reports invalid asset URI as failure") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "asset-inspect --asset content://models/DefinitelyMissing.glb",
                .command_name    = "asset-inspect",
                .positional_args = {},
                .options         = {{"asset", "content://models/DefinitelyMissing.glb"}},
                .source          = CommandSource::Unknown,
            });

            CHECK_FALSE(result.succeeded());
            CHECK(result.error_category == "io");
        }

        TEST_CASE("render-shot capture option rejects conflicting scene inputs before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --capture a.json --scene b.json",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"capture", "a.json"}, {"scene", "b.json"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("render-shot capture option rejects asset input before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --capture a.json --asset content://models/Box.glb",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"capture", "a.json"}, {"asset", "content://models/Box.glb"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("render-shot rejects asset and scene together before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --asset content://models/Box.glb --scene scene.json",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"asset", "content://models/Box.glb"}, {"scene", "scene.json"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("render-shot rejects environment and scene together before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --environment content://textures/field.hdr --scene scene.json",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"environment", "content://textures/field.hdr"}, {"scene", "scene.json"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("render-shot rejects removed metadata option") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --metadata frame.json",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"metadata", "frame.json"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("render-shot capture option rejects capture output before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --capture a.json --capture-output b.json",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"capture", "a.json"}, {"capture-output", "b.json"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("render-shot rejects invalid overlay option before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --overlays bad",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"overlays", "bad"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("render-shot accepts reference03 PBR shader option before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --static-mesh-shader pbr-reference03 --environment content://textures/field.hdr --scene scene.json",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {
                                    {"static-mesh-shader", "pbr-reference03"},
                                    {"environment", "content://textures/field.hdr"},
                                    {"scene", "scene.json"},
                                    },
                .source = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
            CHECK_FALSE(result.stderr_lines.empty());
            if (!result.stderr_lines.empty()) {
                CHECK(result.stderr_lines.front().find("--environment cannot be combined with --scene.") != std::string::npos);
            }
        }

        TEST_CASE("render-shot rejects invalid PBR debug mode before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --pbr-debug bad",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"pbr-debug", "bad"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("render-shot maps IBL debug aliases to PBR debug modes before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const diffuse = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --ibl-debug diffuse --environment content://textures/field.hdr --scene scene.json",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"ibl-debug", "diffuse"}, {"environment", "content://textures/field.hdr"}, {"scene", "scene.json"}},
                .source          = CommandSource::Unknown,
            });
            CHECK(diffuse.exit_code == 2);
            CHECK(diffuse.error_category == "schema");
            CHECK_FALSE(diffuse.stderr_lines.empty());
            if (!diffuse.stderr_lines.empty()) {
                CHECK(diffuse.stderr_lines.front().find("--environment cannot be combined with --scene.") != std::string::npos);
            }

            CommandReport const specular = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --ibl-debug specular-prefilter --environment content://textures/field.hdr --scene scene.json",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {
                                    {"ibl-debug", "specular-prefilter"},
                                    {"environment", "content://textures/field.hdr"},
                                    {"scene", "scene.json"},
                                    },
                .source = CommandSource::Unknown,
            });
            CHECK(specular.exit_code == 2);
            CHECK(specular.error_category == "schema");
            CHECK_FALSE(specular.stderr_lines.empty());
            if (!specular.stderr_lines.empty()) {
                CHECK(specular.stderr_lines.front().find("--environment cannot be combined with --scene.") != std::string::npos);
            }
        }

        TEST_CASE("render-shot rejects invalid IBL debug mode before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --ibl-debug bad",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"ibl-debug", "bad"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("render-shot rejects combined PBR and IBL debug aliases before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --pbr-debug specular-ibl --ibl-debug diffuse",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"pbr-debug", "specular-ibl"}, {"ibl-debug", "diffuse"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("render-shot rejects invalid IBL backend before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --ibl-backend bad",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"ibl-backend", "bad"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("render-shot rejects invalid IBL update mode before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --ibl-update bad",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"ibl-update", "bad"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("render-shot capture option rejects overlay override before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --capture a.json --overlays none",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"capture", "a.json"}, {"overlays", "none"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("render-shot capture option rejects PBR debug override before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --capture a.json --pbr-debug specular-ibl",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"capture", "a.json"}, {"pbr-debug", "specular-ibl"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("render-shot capture option rejects IBL debug override before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --capture a.json --ibl-debug diffuse",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"capture", "a.json"}, {"ibl-debug", "diffuse"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("render-shot capture option rejects IBL backend override before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --capture a.json --ibl-backend gpu",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"capture", "a.json"}, {"ibl-backend", "gpu"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("render-shot capture option rejects IBL update override before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --capture a.json --ibl-update force",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"capture", "a.json"}, {"ibl-update", "force"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("render-shot capture option rejects environment override before launch") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --capture a.json --environment content://textures/field.hdr",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"capture", "a.json"}, {"environment", "content://textures/field.hdr"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("render-shot capture option reports missing capture file as runtime failure") {
            ConsoleKernel kernel;
            registerApplicationCommands(kernel);

            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --capture definitely_missing.capture.json",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"capture", "definitely_missing.capture.json"}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 1);
            CHECK(result.error_category == "io");
        }

        TEST_CASE("render-shot capture option reports v1 capture as load failure") {
            std::filesystem::path const path = std::filesystem::temp_directory_path() / "delta_grfx_console_v1.capture.json";
            std::ofstream               output{path};
            output << R"({
  "format": "delta-grfx.capture",
  "version": 1,
  "scene": {"format": "delta-grfx.scene", "version": 1, "entities": []},
  "render_shot": {"width": 1, "height": 1, "frames": 1}
})";
            output.close();

            ConsoleKernel kernel;
            registerApplicationCommands(kernel);
            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "render-shot --capture v1.capture.json",
                .command_name    = "render-shot",
                .positional_args = {},
                .options         = {{"capture", path.string()}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 1);
            CHECK(result.error_category == "io");
        }

        [[nodiscard]] std::filesystem::path writeHeadlessConsoleScene(std::string const &name) {
            std::filesystem::path const path = std::filesystem::temp_directory_path() / name;
            std::ofstream               output{path};
            output
                << R"json({
  "format": "delta-grfx.scene",
  "version": 1,
  "entities": [
    {
      "guid": "0:1",
      "name": "Parent",
      "stable_path": "/Parent",
      "components": {}
    },
    {
      "guid": "0:2",
      "name": "Child",
      "stable_path": "/Child",
      "components": {
        "scene.hierarchy": {
          "parent": "0:1"
        }
      }
    },
    {
      "guid": "0:3",
      "name": "Other",
      "stable_path": "/Other",
      "components": {}
    }
  ]
})json";
            return path;
        }

        [[nodiscard]] std::filesystem::path writeHeadlessConsoleCameraScene(std::string const &name) {
            std::filesystem::path const path = std::filesystem::temp_directory_path() / name;
            std::ofstream               output{path};
            output
                << R"json({
  "format": "delta-grfx.scene",
  "version": 1,
  "entities": [
    {
      "guid": "0:1",
      "name": "Camera",
      "stable_path": "/Camera",
      "components": {
        "scene.transform": {"translation": [7.0, 8.0, 9.0]},
        "scene.camera": {"main": true}
      }
    },
    {
      "guid": "0:2",
      "name": "Model",
      "stable_path": "/Model",
      "components": {
        "scene.transform": {"translation": [0.0, 0.0, 0.0]},
        "scene.model": {"enabled": true, "model": "content://models/Box.glb", "scene": 0}
      }
    }
  ]
})json";
            return path;
        }

        TEST_CASE("headless scene-tree command prints scene hierarchy") {
            std::filesystem::path const path = writeHeadlessConsoleScene("delta_grfx_headless_tree.scene.json");

            ConsoleKernel kernel;
            registerApplicationCommands(kernel);
            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "scene-tree --scene " + path.string(),
                .command_name    = "scene-tree",
                .positional_args = {},
                .options         = {{"scene", path.string()}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.succeeded());
            CHECK(result.stdout_lines.size() >= 3U);
        }

        TEST_CASE("headless reparent command requires explicit output") {
            std::filesystem::path const path = writeHeadlessConsoleScene("delta_grfx_headless_no_output.scene.json");

            ConsoleKernel kernel;
            registerApplicationCommands(kernel);
            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "reparent 0:2 0:3 --scene scene.json",
                .command_name    = "reparent",
                .positional_args = {"0:2", "0:3"},
                .options         = {{"scene", path.string()}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("headless reparent command rejects legacy child parent options") {
            std::filesystem::path const path = writeHeadlessConsoleScene("delta_grfx_headless_legacy_shape.scene.json");
            std::filesystem::path const output_path =
                std::filesystem::temp_directory_path() / "delta_grfx_headless_legacy_shape_output.scene.json";

            ConsoleKernel kernel;
            registerApplicationCommands(kernel);
            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "reparent --scene in.json --child 0:2 --parent root --output out.json",
                .command_name    = "reparent",
                .positional_args = {},
                .options         = {
                                    {"scene", path.string()},
                                    {"child", "0:2"},
                                    {"parent", "root"},
                                    {"output", output_path.string()},
                                    },
                .source = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("headless reparent command writes output scene") {
            std::filesystem::path const input_path = writeHeadlessConsoleScene("delta_grfx_headless_input.scene.json");
            std::filesystem::path const output_path =
                std::filesystem::temp_directory_path() / "delta_grfx_headless_output.scene.json";
            std::error_code remove_error;
            std::filesystem::remove(output_path, remove_error);

            ConsoleKernel kernel;
            registerApplicationCommands(kernel);
            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "reparent 0:2 0:3 --scene in.json --mode keep-local --output out.json",
                .command_name    = "reparent",
                .positional_args = {"0:2","0:3"                               },
                .options         = {
                                    {"scene", input_path.string()},
                                    {"mode", "keep-local"},{"output", output_path.string()},
                                    },
                .source = CommandSource::Unknown,
            });

            CHECK(result.succeeded());
            CHECK(std::filesystem::exists(output_path));
        }

        TEST_CASE("headless camera-reset command requires explicit output") {
            std::filesystem::path const path =
                writeHeadlessConsoleCameraScene("delta_grfx_headless_camera_reset_no_output.scene.json");

            ConsoleKernel kernel;
            registerApplicationCommands(kernel);
            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "camera-reset 0:1 --scene scene.json",
                .command_name    = "camera-reset",
                .positional_args = {"0:1"},
                .options         = {{"scene", path.string()}},
                .source          = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("headless camera-reset command requires explicit camera ref") {
            std::filesystem::path const input_path =
                writeHeadlessConsoleCameraScene("delta_grfx_headless_camera_reset_no_ref.scene.json");
            std::filesystem::path const output_path =
                std::filesystem::temp_directory_path() / "delta_grfx_headless_camera_reset_no_ref_output.scene.json";

            ConsoleKernel kernel;
            registerApplicationCommands(kernel);
            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "camera-reset --scene in.json --output out.json",
                .command_name    = "camera-reset",
                .positional_args = {                             },
                .options         = {
                                    {"scene", input_path.string()},{"output", output_path.string()},
                                    },
                .source = CommandSource::Unknown,
            });

            CHECK(result.exit_code == 2);
            CHECK(result.error_category == "schema");
        }

        TEST_CASE("headless camera-reset command writes output scene") {
            std::filesystem::path const input_path =
                writeHeadlessConsoleCameraScene("delta_grfx_headless_camera_reset_input.scene.json");
            std::filesystem::path const output_path =
                std::filesystem::temp_directory_path() / "delta_grfx_headless_camera_reset_output.scene.json";
            std::error_code remove_error;
            std::filesystem::remove(output_path, remove_error);

            ConsoleKernel kernel;
            registerApplicationCommands(kernel);
            CommandReport const result = kernel.execute(CommandInvocation{
                .raw_line        = "camera-reset 0:1 --scene in.json --output out.json",
                .command_name    = "camera-reset",
                .positional_args = {"0:1"                                    },
                .options         = {
                                    {"scene", input_path.string()},{"output", output_path.string()},
                                    },
                .source = CommandSource::Unknown,
            });

            CHECK(result.succeeded());
            CHECK(std::filesystem::exists(output_path));

            CommandReport const tree_result = kernel.execute(CommandInvocation{
                .raw_line        = "scene-tree --scene out.json",
                .command_name    = "scene-tree",
                .positional_args = {},
                .options         = {{"scene", output_path.string()}},
                .source          = CommandSource::Unknown,
            });
            CHECK(tree_result.succeeded());
            bool found_model = false;
            for (std::string const &line: tree_result.stdout_lines) {
                found_model = found_model || line.find("Model") != std::string::npos;
            }
            CHECK(found_model);
        }

    } // namespace
} // namespace delta::grfx::console
