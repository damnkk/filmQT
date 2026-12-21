#include "Controls.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QListWidget>
#include <QTabWidget>
#include <QTabBar>
#include <type_traits>

namespace {
class SectionButton final : public QPushButton {
public:
    SectionButton(const QString &title, QChar glyph) : QPushButton(title), glyph(glyph) {
        setProperty("section", true);
        setCheckable(true);
    }

protected:
    void paintEvent(QPaintEvent *event) override {
        QPushButton::paintEvent(event);
        // Paint in logical coordinates directly on the current screen's backing store.
        QPainter p(this);
        p.translate(4, (height() - 18) / 2.0);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor("#ff965e"), 1.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPolyline(isChecked() ? QPolygonF{{2,7},{6,11},{10,7}}
                                   : QPolygonF{{4,5},{8,9},{4,13}});
        QFont font("Segoe MDL2 Assets");
        font.setPixelSize(14);
        p.setFont(font);
        p.drawText(QRect(16,0,20,18), Qt::AlignCenter, QString(glyph));
    }

private:
    const QChar glyph;
};

QVBoxLayout *page(QTabWidget *tabs, QString name) {
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    auto *content = new QWidget;
    auto *layout = new QVBoxLayout(content);
    layout->setSizeConstraint(QLayout::SetMinAndMaxSize);
    layout->setContentsMargins(0, 10, 6, 6);
    layout->setSpacing(2);
    layout->setAlignment(Qt::AlignTop);
    scroll->setWidget(content);
    tabs->addTab(scroll, name);
    return layout;
}

class Section {
    QFormLayout *form;
    Controls &owner;
public:
    Section(Controls &owner, QVBoxLayout *page, QString title, char16_t glyph, bool expanded = false)
        : owner(owner) {
        auto *header = new SectionButton(title, glyph);
        auto *line = new QFrame;
        line->setFixedHeight(1);
        line->setStyleSheet("background:#161616");
        auto *row = new QHBoxLayout;
        row->addWidget(header);
        row->addWidget(line, 1);
        page->addLayout(row);

        auto *body = new QWidget;
        form = new QFormLayout(body);
        form->setContentsMargins(23, 7, 6, 9);
        form->setHorizontalSpacing(10);
        form->setVerticalSpacing(5);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        page->addWidget(body);
        QObject::connect(header, &QPushButton::toggled, body, &QWidget::setVisible);
        header->setChecked(expanded);
        body->setVisible(expanded);
    }

    void check(QString key, QString label, bool &value) {
        auto *box = new QCheckBox;
        box->setObjectName(key);
        box->setChecked(value);
        QObject::connect(box, &QCheckBox::toggled, &owner, [&value, panel = &owner](bool checked) {
            value = checked;
            emit panel->edited();
        });
        box->setFixedHeight(22);
        form->addRow(label, box);
    }

    void choice(QString key, QString label, std::string &value, const QStringList &options) {
        auto *box = new QComboBox;
        box->setObjectName(key);
        box->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        box->setMinimumWidth(105);
        for (const auto &option : options)
            box->addItem(option, option.section(" / ", -1));
        box->setCurrentIndex(box->findData(QString::fromStdString(value)));
        QObject::connect(box, &QComboBox::currentIndexChanged, &owner, [box, &value, panel = &owner](int) {
            value = box->currentData().toString().toStdString();
            emit panel->edited();
        });
        form->addRow(label, box);
    }

    template<class T>
    void numbers(QString key, QString label, T &values,
                 double low = 0, double high = 1e6, int decimals = 2) {
        numericRow<QDoubleSpinBox>(key, label, values, low, high, decimals);
    }

    template<class T>
    void integers(QString key, QString label, T &values,
                  int low, int high, QString action = {}) {
        numericRow<QSpinBox>(key, label, values, low, high, 0, action);
    }

    QLineEdit *file(bool rgb) {
        auto *row = new QHBoxLayout;
        auto *path = new QLineEdit;
        path->setReadOnly(true);
        path->setPlaceholderText(rgb ? "no image selected" : "no raw selected");
        auto *button = new QPushButton("select file");
        row->addWidget(path, 1);
        row->addWidget(button);
        form->addRow(row);
        if (rgb) {
            QObject::connect(button, &QPushButton::clicked, &owner, &Controls::browse);
        } else {
            button->setEnabled(false);
        }
        return path;
    }

    void actions(const QStringList &labels) {
        auto *row = new QHBoxLayout;
        for (const auto &label : labels) row->addWidget(inactiveButton(label), 1);
        form->addRow(row);
    }

    void layers() {
        auto *list = new QListWidget;
        list->setObjectName("layers");
        list->setFixedHeight(120);
        form->addRow(list);
    }

private:
    static QPushButton *inactiveButton(const QString &text) {
        auto *button = new QPushButton(text);
        button->setEnabled(false);
        return button;
    }

    template<class Box, class T, class Value>
    void numericRow(QString key, QString label, T &values,
                    Value low, Value high, int decimals, QString action = {}) {
        auto *row = new QHBoxLayout;
        row->setSpacing(6);
        auto add = [&](Value &value, const QString &name) {
            auto *box = new Box;
            box->setObjectName(name);
            box->setButtonSymbols(QAbstractSpinBox::NoButtons);
            box->setKeyboardTracking(false);
            if constexpr (std::is_same_v<Box, QDoubleSpinBox>) box->setDecimals(decimals);
            box->setRange(low, high);
            box->setValue(value);
            box->setMinimumWidth(56);
            box->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
            QObject::connect(box, &Box::valueChanged, &owner, [&value, panel = &owner](Value next) {
                value = next;
                emit panel->edited();
            });
            row->addWidget(box, 1);
        };
        if constexpr (std::is_same_v<T, Value>) {
            add(values, key);
        } else {
            int index = 0;
            for (auto &value : values) add(value, key + "." + QString::number(index++));
        }
        if (!action.isEmpty()) row->addWidget(inactiveButton(action));
        form->addRow(label, row);
    }
};

void addDiffusion(Controls &owner, film::Diffusion &params, QVBoxLayout *page, const QString &prefix, char16_t icon) {
    Section diffusion(owner, page, "diffusion", icon);
    diffusion.check(prefix + ".active", "active", params.active);
    diffusion.choice(prefix + ".filter_family", "filter family", params.filter_family,
        {"glimmerglass", "black_pro_mist", "pro_mist", "cinebloom"});
    diffusion.numbers(prefix + ".strength", "strength", params.strength, 0, 2);
    diffusion.numbers(prefix + ".spatial_scale", "spatial scale", params.spatial_scale);
    diffusion.numbers(prefix + ".halo_warmth", "halo warmth", params.halo_warmth, -1.5, 1.5);
    diffusion.numbers(prefix + ".core_intensity", "core intensity", params.core_intensity, 0, 4);
    diffusion.numbers(prefix + ".core_size", "core size", params.core_size, 0.1, 4);
    diffusion.numbers(prefix + ".halo_intensity", "halo intensity", params.halo_intensity, 0, 4);
    diffusion.numbers(prefix + ".halo_size", "halo size", params.halo_size, 0.1, 4);
    diffusion.numbers(prefix + ".bloom_intensity", "bloom intensity", params.bloom_intensity, 0, 4);
    diffusion.numbers(prefix + ".bloom_size", "bloom size", params.bloom_size, 0.1, 4);
}

QLineEdit *addMain(Controls &owner, film::Parameters &params, QVBoxLayout *page) {
    const QStringList colorSpaces = {"sRGB", "DCI-P3", "Display P3", "Adobe RGB (1998)",
                                     "ITU-R BT.2020", "ProPhoto RGB", "ACES2065-1"};

    Section filepicker(owner, page, "import rgb", 0xe91b);
    auto *path = filepicker.file(true);

    Section loadRaw(owner, page, "import raw", 0xe8b9);
    loadRaw.file(false);
    loadRaw.choice("load_raw.white_balance", "white balance", params.load_raw.white_balance,
        {"as_shot", "daylight", "tungsten", "custom"});
    loadRaw.numbers("load_raw.temperature", "temperature", params.load_raw.temperature, 1000);
    loadRaw.numbers("load_raw.tint", "tint", params.load_raw.tint);
    loadRaw.check("load_raw.lens_correction", "lens correction", params.load_raw.lens_correction);
    loadRaw.actions({"reprocess raw"});

    Section previewCrop(owner, page, "crop and upscale", 0xe7a8);
    previewCrop.numbers("input_image.upscale_factor", "upscale factor", params.input_image.upscale_factor);
    previewCrop.check("input_image.crop", "crop", params.input_image.crop);
    previewCrop.numbers("input_image.crop_center", "crop center", params.input_image.crop_center, 0, 1);
    previewCrop.numbers("input_image.crop_size", "crop size", params.input_image.crop_size, 0, 1);

    Section inputImage(owner, page, "input", 0xe896);
    inputImage.choice("input_image.input_color_space", "input color space", params.input_image.input_color_space,
        colorSpaces);
    inputImage.check("input_image.input_cctf_decoding", "apply cctf decoding", params.input_image.input_cctf_decoding);

    Section camera(owner, page, "camera", 0xe722);
    camera.numbers("camera.film_format_mm", "film format mm", params.camera.film_format_mm, 8, 120, 0);
    camera.numbers("camera.lens_blur_um", "lens blur um", params.camera.lens_blur_um);
    camera.choice("camera.auto_exposure_method", "auto exposure method", params.camera.auto_exposure_method,
        {"center_weighted", "matrix", "multi_zone", "partial", "highlight_weighted", "median", "average"});

    Section simulation(owner, page, "profiles", 0xe8a1, true);
    simulation.choice("simulation.film_stock", "film profile", params.simulation.film_stock,
        {"still / kodak_ektar_100",
            "still / kodak_portra_160",
            "still / kodak_portra_400",
            "still / kodak_portra_800",
            "still / kodak_portra_800_push1",
            "still / kodak_portra_800_push2",
            "still / kodak_gold_200",
            "still / kodak_ultramax_400",
            "cine / kodak_vision3_50d",
            "cine / kodak_vision3_250d",
            "cine / kodak_verita_200d",
            "cine / kodak_vision3_200t",
            "cine / kodak_vision3_500t",
            "still / fujifilm_pro_400h",
            "still / fujifilm_c200",
            "still / fujifilm_xtra_400",
            "still / kodak_ektachrome_100",
            "still / kodak_kodachrome_64",
            "still / fujifilm_velvia_100",
            "still / fujifilm_provia_100f"});
    simulation.choice("simulation.print_paper", "print profile", params.simulation.print_paper,
        {"still / kodak_ultra_endura",
            "still / kodak_endura_premier",
            "still / kodak_ektacolor_edge",
            "still / kodak_supra_endura",
            "still / kodak_portra_endura",
            "still / fujifilm_crystal_archive_typeii",
            "cine / kodak_2383",
            "cine / kodak_2393"});

    Section exposureControl(owner, page, "exposure control", 0xe706, true);
    exposureControl.check("camera.auto_exposure", "auto exposure", params.camera.auto_exposure);
    exposureControl.numbers("camera.exposure_compensation_ev", "exposure compensation ev", params.camera.exposure_compensation_ev, -100, 100);
    exposureControl.check("simulation.print_exposure_compensation", "print auto compensation", params.simulation.print_exposure_compensation);
    exposureControl.numbers("simulation.print_exposure", "print exposure", params.simulation.print_exposure);

    Section enlarger(owner, page, "enlarger", 0xe8d4, true);
    enlarger.numbers("simulation.print_y_filter_shift", "print y filter shift", params.simulation.print_y_filter_shift, -200);
    enlarger.numbers("simulation.print_m_filter_shift", "print m filter shift", params.simulation.print_m_filter_shift, -200);

    Section scanner(owner, page, "scanner", 0xe8fe);
    scanner.numbers("scanner.lens_blur", "lens blur", params.scanner.lens_blur);
    scanner.check("scanner.white_correction", "white correction", params.scanner.white_correction);
    scanner.numbers("scanner.white_level", "white level", params.scanner.white_level, 0, 1, 3);
    scanner.check("scanner.black_correction", "black correction", params.scanner.black_correction);
    scanner.numbers("scanner.black_level", "black level", params.scanner.black_level, 0, 1, 3);
    scanner.numbers("scanner.unsharp_mask", "unsharp mask", params.scanner.unsharp_mask);

    Section output(owner, page, "output", 0xe898);
    output.choice("simulation.output_color_space", "output color space", params.simulation.output_color_space,
        colorSpaces);
    output.choice("simulation.saving_color_space", "saving color space", params.simulation.saving_color_space,
        colorSpaces);
    output.check("simulation.saving_cctf_encoding", "saving cctf encoding", params.simulation.saving_cctf_encoding);
    return path;
}

void addFilm(Controls &owner, film::Parameters &params, QVBoxLayout *page) {

    Section halation(owner, page, "halation", 0xe706, true);
    halation.check("halation.active", "active", params.halation.active);
    halation.numbers("halation.scatter_amount", "scatter amount", params.halation.scatter_amount);
    halation.numbers("halation.scatter_spatial_scale", "scatter spatial scale", params.halation.scatter_spatial_scale);
    halation.numbers("halation.halation_amount", "halation amount", params.halation.halation_amount);
    halation.numbers("halation.halation_spatial_scale", "halation spatial scale", params.halation.halation_spatial_scale);
    halation.numbers("halation.boost_ev", "boost ev", params.halation.boost_ev);
    halation.numbers("halation.protect_ev", "protect ev", params.halation.protect_ev);
    halation.numbers("halation.boost_range", "boost range", params.halation.boost_range, 0, 1);
    halation.numbers("halation.scatter_core_um", "scatter core um", params.halation.scatter_core_um);
    halation.numbers("halation.scatter_tail_um", "scatter tail um", params.halation.scatter_tail_um);
    halation.numbers("halation.scatter_tail_weight", "scatter tail weight", params.halation.scatter_tail_weight, 0, 1);
    halation.numbers("halation.halation_strength", "halation strength", params.halation.halation_strength, 0, 1e6, 3);
    halation.numbers("halation.halation_first_sigma_um", "halation first sigma um", params.halation.halation_first_sigma_um);
    halation.integers("halation.halation_n_bounces", "halation n bounces", params.halation.halation_n_bounces, 1, 5);
    halation.numbers("halation.halation_bounce_decay", "halation bounce decay", params.halation.halation_bounce_decay, 0, 1);
    halation.check("halation.halation_renormalize", "halation renormalize", params.halation.halation_renormalize);

    Section couplers(owner, page, "couplers", 0xe8ab);
    couplers.check("couplers.active", "active", params.couplers.active);
    couplers.numbers("couplers.amount", "amount", params.couplers.amount);
    couplers.numbers("couplers.inhibition_samelayer", "inhibition samelayer", params.couplers.inhibition_samelayer);
    couplers.numbers("couplers.inhibition_interlayer", "inhibition interlayer", params.couplers.inhibition_interlayer);
    couplers.numbers("couplers.gamma_samelayer_rgb", "gamma samelayer rgb", params.couplers.gamma_samelayer_rgb);
    couplers.numbers("couplers.gamma_interlayer_r_to_gb", "gamma interlayer r to gb", params.couplers.gamma_interlayer_r_to_gb);
    couplers.numbers("couplers.gamma_interlayer_g_to_rb", "gamma interlayer g to rb", params.couplers.gamma_interlayer_g_to_rb);
    couplers.numbers("couplers.gamma_interlayer_b_to_rg", "gamma interlayer b to rg", params.couplers.gamma_interlayer_b_to_rg);
    couplers.numbers("couplers.diffusion_size_um", "diffusion size um", params.couplers.diffusion_size_um);

    Section grain(owner, page, "grain", 0xe80a);
    grain.check("grain.active", "active", params.grain.active);
    grain.check("grain.sublayers_active", "sublayers active", params.grain.sublayers_active);
    grain.numbers("grain.particle_area_um2", "particle area um2", params.grain.particle_area_um2);
    grain.numbers("grain.particle_scale", "particle scale", params.grain.particle_scale, -1e6);
    grain.numbers("grain.particle_scale_layers", "particle scale layers", params.grain.particle_scale_layers);
    grain.numbers("grain.density_min", "density min", params.grain.density_min, -1e6);
    grain.numbers("grain.uniformity", "uniformity", params.grain.uniformity, -1e6);
    grain.numbers("grain.blur", "blur", params.grain.blur);
    grain.numbers("grain.blur_dye_clouds_um", "blur dye clouds um", params.grain.blur_dye_clouds_um);
    grain.numbers("grain.micro_structure", "micro structure", params.grain.micro_structure);

    addDiffusion(owner, params.camera_diffusion, page, "camera_diffusion", 0xe722);
}

void addPrint(Controls &owner, film::Parameters &params, QVBoxLayout *page) {

    Section chemistry(owner, page, "chemistry", 0xe9d9);
    chemistry.check("chemistry.active", "active", params.chemistry.active);
    chemistry.numbers("chemistry.gamma_factor", "gamma factor", params.chemistry.gamma_factor, 0.5, 2);
    chemistry.numbers("chemistry.gamma_factor_fast", "gamma factor fast", params.chemistry.gamma_factor_fast, 0.5, 2);
    chemistry.numbers("chemistry.gamma_factor_slow", "gamma factor slow", params.chemistry.gamma_factor_slow, 0.5, 2);
    chemistry.numbers("chemistry.gamma_factor_red", "gamma factor red", params.chemistry.gamma_factor_red, 0.5, 2);
    chemistry.numbers("chemistry.gamma_factor_green", "gamma factor green", params.chemistry.gamma_factor_green, 0.5, 2);
    chemistry.numbers("chemistry.gamma_factor_blue", "gamma factor blue", params.chemistry.gamma_factor_blue, 0.5, 2);
    chemistry.numbers("chemistry.developer_exhaustion", "developer exhaustion", params.chemistry.developer_exhaustion, 0, 1);

    Section glare(owner, page, "glare", 0xe706);
    glare.check("glare.active", "active", params.glare.active);
    glare.numbers("glare.percent", "percent", params.glare.percent, 0, 1);
    glare.numbers("glare.roughness", "roughness", params.glare.roughness, 0, 1);
    glare.numbers("glare.blur", "blur", params.glare.blur);

    Section preflashing(owner, page, "preflash", 0xe945);
    preflashing.numbers("preflashing.preflash_exposure", "exposure", params.preflashing.preflash_exposure);
    preflashing.numbers("preflashing.preflash_y_filter_shift", "y filter shift", params.preflashing.preflash_y_filter_shift, -1e6);
    preflashing.numbers("preflashing.preflash_m_filter_shift", "m filter shift", params.preflashing.preflash_m_filter_shift, -1e6);

    addDiffusion(owner, params.enlarger_diffusion, page, "enlarger_diffusion", 0xe8d4);
}

void addAdvanced(Controls &owner, film::Parameters &params, QVBoxLayout *page) {

    Section spectralUpsampling(owner, page, "spectral upsampling", 0xe9d9);
    spectralUpsampling.choice("input_image.rgb_to_raw_method", "spectral upsampling", params.input_image.rgb_to_raw_method,
        {"hanatos2025", "mallett2019"});
    spectralUpsampling.check("input_image.apply_hanatos2025_adaptation_window", "hanatos2025 adaptation window", params.input_image.apply_hanatos2025_adaptation_window);
    spectralUpsampling.check("input_image.apply_hanatos2025_adaptation_surface", "hanatos2025 adaptation surface", params.input_image.apply_hanatos2025_adaptation_surface);
    spectralUpsampling.numbers("input_image.spectral_gaussian_blur", "spectral gaussian blur", params.input_image.spectral_gaussian_blur);

    Section inputGamutCompress(owner, page, "input gamut compress", 0xe896);
    inputGamutCompress.check("input_gamut_compress.active", "active", params.input_gamut_compress.active);
    inputGamutCompress.choice("input_gamut_compress.algorithm", "algorithm", params.input_gamut_compress.algorithm,
        {"xy", "oklch"});
    inputGamutCompress.numbers("input_gamut_compress.knee", "knee", params.input_gamut_compress.knee, 0, 1e6, 3);

    Section outputGamutCompress(owner, page, "output gamut compress", 0xe898);
    outputGamutCompress.choice("output_gamut_compress.algorithm", "algorithm", params.output_gamut_compress.algorithm,
        {"off", "oklch", "aces_rgc", "oklrab", "jzazbz", "cam16ucs"});
    outputGamutCompress.numbers("output_gamut_compress.knee", "knee", params.output_gamut_compress.knee, 0, 1e6, 3);

    Section tune(owner, page, "tune", 0xe9e9, true);
    tune.numbers("special.film_gamma_factor", "film gamma factor", params.special.film_gamma_factor);

    Section special(owner, page, "experimental", 0xe7be);
    special.choice("simulation.print_illuminant", "print illuminant", params.simulation.print_illuminant,
        {"TH-KG3"});
    special.integers("special.film_channel_swap", "film channel swap", params.special.film_channel_swap, 0, 2);
    special.integers("special.print_channel_swap", "print channel swap", params.special.print_channel_swap, 0, 2);
}

void addConfig(Controls &owner, film::Parameters &params, QVBoxLayout *page) {

    Section guiConfig(owner, page, "gui parameters", 0xe713, true);
    guiConfig.actions({"save current as default", "save current to file"});
    guiConfig.actions({"load from file", "restore factory default"});

    Section display(owner, page, "display", 0xe7f4, true);
    display.check("display.use_display_transform", "use display transform", params.display.use_display_transform);
    display.check("display.gray_18_canvas", "gray 18% canvas", params.display.gray_18_canvas);
    display.numbers("display.white_padding", "white padding", params.display.white_padding, 0, 1);
    display.integers("display.preview_max_size", "preview max size", params.display.preview_max_size, 128, 1000000, "update");
    display.choice("display.output_interpolation", "output interpolation", params.display.output_interpolation,
        {"nearest", "linear", "cubic", "spline16", "spline36", "lanczos", "blackman"});

    Section(owner, page, "napari layers", 0xe81e).layers();
}
}

void Controls::setPath(const QString &path) { filePath->setText(path); }

Controls::Controls(const film::Parameters &initial) : draft(initial) {
    setMinimumWidth(350);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 6, 12, 6);
    auto *tabs = new QTabWidget;
    tabs->setDocumentMode(true);
    tabs->tabBar()->setDrawBase(false);
    layout->addWidget(tabs, 1);

    filePath = addMain(*this, draft, page(tabs, "MAIN"));
    addFilm(*this, draft, page(tabs, "FILM"));
    addPrint(*this, draft, page(tabs, "PRINT"));
    addAdvanced(*this, draft, page(tabs, "ADVANCED"));
    addConfig(*this, draft, page(tabs, "CONFIG"));

    auto *flags = new QHBoxLayout;
    flags->setSpacing(5);
    auto flag = [&](QString label, bool &value) {
        auto *box = new QCheckBox;
        box->setObjectName("simulation." + QString(label).replace(' ', '_'));
        box->setChecked(value);
        connect(box, &QCheckBox::toggled, this, [this, &value](bool checked) {
            value = checked;
            emit edited();
        });
        flags->addWidget(new QLabel(label));
        flags->addWidget(box);
        flags->addSpacing(5);
    };
    flag("auto preview", draft.simulation.auto_preview);
    flag("scan film", draft.simulation.scan_film);
    flag("scan for print", draft.simulation.scan_for_print);
    flags->addStretch();
    layout->addLayout(flags);
    auto *actions = new QHBoxLayout;
    actions->setSpacing(4);
    for (auto label : {"PREVIEW", "SCAN", "SAVE"}) {
        auto *button = new QPushButton(label);
        button->setProperty("action", true);
        if (button->text() == "PREVIEW") connect(button, &QPushButton::clicked, this, &Controls::preview);
        else button->setEnabled(false);
        actions->addWidget(button, 1);
    }
    layout->addLayout(actions);
}
