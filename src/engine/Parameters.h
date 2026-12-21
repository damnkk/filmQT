#pragma once
#include <array>
#include <string>

namespace film {
// CPU-side values in editor units. Never upload this structure as a GPU buffer.
struct LoadRaw {
    std::string white_balance = "as_shot";
    double temperature = 5500.0;
    double tint = 1.0;
    bool lens_correction = false;
};

struct InputImage {
    double upscale_factor = 1.0;
    bool crop = false;
    std::array<double, 2> crop_center = {0.5, 0.5};
    std::array<double, 2> crop_size = {0.1, 0.1};
    std::string input_color_space = "ProPhoto RGB";
    bool input_cctf_decoding = false;
    std::string rgb_to_raw_method = "hanatos2025";
    bool apply_hanatos2025_adaptation_window = true;
    bool apply_hanatos2025_adaptation_surface = false;
    double spectral_gaussian_blur = 0.0;
};

struct Camera {
    double film_format_mm = 35.0;
    double lens_blur_um = 0.0;
    std::string auto_exposure_method = "center_weighted";
    bool auto_exposure = true;
    double exposure_compensation_ev = 0.0;
};

struct Simulation {
    std::string film_stock = "kodak_gold_200";
    std::string print_paper = "kodak_supra_endura";
    bool print_exposure_compensation = true;
    double print_exposure = 1.0;
    double print_y_filter_shift = 0.0;
    double print_m_filter_shift = 0.0;
    std::string output_color_space = "sRGB";
    std::string saving_color_space = "sRGB";
    bool saving_cctf_encoding = true;
    std::string print_illuminant = "TH-KG3";
    bool auto_preview = true;
    bool scan_film = false;
    bool scan_for_print = false;
};

struct Scanner {
    double lens_blur = 0.0;
    bool white_correction = false;
    double white_level = 0.98;
    bool black_correction = false;
    double black_level = 0.01;
    std::array<double, 2> unsharp_mask = {0.7, 0.7};
};

struct Halation {
    bool active = true;
    double scatter_amount = 1.0;
    double scatter_spatial_scale = 1.0;
    double halation_amount = 1.0;
    double halation_spatial_scale = 1.0;
    double boost_ev = 0.0;
    double protect_ev = 4.0;
    double boost_range = 0.3;
    std::array<double, 3> scatter_core_um = {2.2, 2.0, 1.6};
    std::array<double, 3> scatter_tail_um = {9.3, 9.7, 9.1};
    std::array<double, 3> scatter_tail_weight = {0.78, 0.65, 0.67};
    std::array<double, 3> halation_strength = {0.08, 0.02, 0.0};
    std::array<double, 3> halation_first_sigma_um = {65.0, 65.0, 65.0};
    int halation_n_bounces = 3;
    double halation_bounce_decay = 0.5;
    bool halation_renormalize = true;
};

struct Couplers {
    bool active = true;
    double amount = 1.0;
    double inhibition_samelayer = 1.0;
    double inhibition_interlayer = 1.0;
    std::array<double, 3> gamma_samelayer_rgb = {0.34, 0.32, 0.27};
    std::array<double, 2> gamma_interlayer_r_to_gb = {0.35, 0.3};
    std::array<double, 2> gamma_interlayer_g_to_rb = {0.15, 0.35};
    std::array<double, 2> gamma_interlayer_b_to_rg = {0.17, 0.23};
    double diffusion_size_um = 20.0;
};

struct Grain {
    bool active = true;
    bool sublayers_active = true;
    double particle_area_um2 = 0.2;
    std::array<double, 3> particle_scale = {1.6, 1.6, 3.2};
    std::array<double, 3> particle_scale_layers = {2.0, 1.0, 0.5};
    std::array<double, 3> density_min = {0.03, 0.03, 0.03};
    std::array<double, 3> uniformity = {0.97, 0.99, 0.97};
    double blur = 0.65;
    double blur_dye_clouds_um = 1.0;
    std::array<double, 2> micro_structure = {0.2, 30.0};
};

struct Diffusion {
    bool active = false;
    std::string filter_family = "black_pro_mist";
    double strength = 0.5;
    double spatial_scale = 1.0;
    double halo_warmth = 0.0;
    double core_intensity = 1.0;
    double core_size = 1.0;
    double halo_intensity = 1.0;
    double halo_size = 1.0;
    double bloom_intensity = 1.0;
    double bloom_size = 1.0;
};

struct Chemistry {
    bool active = false;
    double gamma_factor = 1.0;
    double gamma_factor_fast = 1.0;
    double gamma_factor_slow = 1.0;
    double gamma_factor_red = 1.0;
    double gamma_factor_green = 1.0;
    double gamma_factor_blue = 1.0;
    double developer_exhaustion = 0.0;
};

struct Glare {
    bool active = true;
    double percent = 0.03;
    double roughness = 0.7;
    double blur = 0.5;
};

struct Preflashing {
    double preflash_exposure = 0.0;
    double preflash_y_filter_shift = 0.0;
    double preflash_m_filter_shift = 0.0;
};

struct InputGamutCompress {
    bool active = true;
    std::string algorithm = "xy";
    std::array<double, 3> knee = {0.0, 1.0, 6.0};
};

struct OutputGamutCompress {
    std::string algorithm = "cam16ucs";
    std::array<double, 3> knee = {0.0, 1.0, 6.0};
};

struct Special {
    double film_gamma_factor = 1.0;
    std::array<int, 3> film_channel_swap = {0, 1, 2};
    std::array<int, 3> print_channel_swap = {0, 1, 2};
};

struct Display {
    bool use_display_transform = true;
    bool gray_18_canvas = true;
    double white_padding = 0.03;
    int preview_max_size = 640;
    std::string output_interpolation = "spline36";
};

struct Parameters {
    LoadRaw load_raw;
    InputImage input_image;
    Camera camera;
    Simulation simulation;
    Scanner scanner;
    Halation halation;
    Couplers couplers;
    Grain grain;
    Diffusion camera_diffusion;
    Chemistry chemistry;
    Glare glare;
    Preflashing preflashing;
    Diffusion enlarger_diffusion;
    InputGamutCompress input_gamut_compress;
    OutputGamutCompress output_gamut_compress;
    Special special;
    Display display;
};
}
