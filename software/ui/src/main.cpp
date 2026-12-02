#include "harmonia/audio/synth_session.hpp"
#include "harmonia/ui/harmonia_controller.hpp"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QSurfaceFormat>
#include <QTimer>
#include <QWindow>

#include <cstdio>
#include <filesystem>
#include <string>

namespace {

harmonia::audio::AudioDriverMode parse_driver(const QString& name) {
    if (name == QLatin1String("alsa")) return harmonia::audio::AudioDriverMode::Alsa;
    if (name == QLatin1String("pipewire")) return harmonia::audio::AudioDriverMode::PipeWire;
    if (name == QLatin1String("pulseaudio")) return harmonia::audio::AudioDriverMode::PulseAudio;
    if (name == QLatin1String("headless")) return harmonia::audio::AudioDriverMode::Headless;
    return harmonia::audio::AudioDriverMode::PipeWire;
}

std::string default_soundfont() {
    const char* candidates[] = {
        "/usr/share/soundfonts/FluidR3_GM.sf2",
        "/usr/share/soundfonts/default.sf2",
        "/usr/share/sounds/sf2/default.sf2"
    };
    for (const char* p : candidates) {
        if (std::filesystem::exists(p)) return std::string(p);
    }
    return {};
}

} // namespace

int main(int argc, char* argv[]) {
    QSurfaceFormat fmt;
    fmt.setDepthBufferSize(24);
    fmt.setStencilBufferSize(8);
    fmt.setSwapBehavior(QSurfaceFormat::DoubleBuffer);
    QSurfaceFormat::setDefaultFormat(fmt);

    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("HARMONIA"));
    app.setApplicationVersion(QStringLiteral("0.9.0"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("HARMONIA Embedded Synthesizer UI"));
    parser.addHelpOption();

    QCommandLineOption sf2_opt(QStringLiteral("soundfont"), QStringLiteral("Caminho do SoundFont (.sf2/.sf3)"), QStringLiteral("path"));
    QCommandLineOption dev_opt(QStringLiteral("device"), QStringLiteral("Porta serial/PTY do RP2350"), QStringLiteral("path"));
    QCommandLineOption drv_opt(QStringLiteral("driver"), QStringLiteral("Driver de audio (alsa|pipewire|pulseaudio|headless)"), QStringLiteral("name"), QStringLiteral("pipewire"));
    QCommandLineOption per_opt(QStringLiteral("period"), QStringLiteral("Tamanho do periodo (64 ou 128)"), QStringLiteral("frames"), QStringLiteral("128"));
    QCommandLineOption w_opt(QStringLiteral("width"), QStringLiteral("Largura inicial"), QStringLiteral("px"), QStringLiteral("800"));
    QCommandLineOption h_opt(QStringLiteral("height"), QStringLiteral("Altura inicial"), QStringLiteral("px"), QStringLiteral("480"));
    QCommandLineOption smoke_opt(QStringLiteral("smoke-ms"), QStringLiteral("Encerra apos N ms imprimindo telemetria"), QStringLiteral("ms"), QStringLiteral("0"));

    parser.addOption(sf2_opt);
    parser.addOption(dev_opt);
    parser.addOption(drv_opt);
    parser.addOption(per_opt);
    parser.addOption(w_opt);
    parser.addOption(h_opt);
    parser.addOption(smoke_opt);
    parser.process(app);

    harmonia::audio::AudioEngineConfig cfg{};
    cfg.driver = parse_driver(parser.value(drv_opt));
    cfg.period_size = parser.value(per_opt).toInt();
    if (cfg.period_size <= 0) cfg.period_size = 128;
    cfg.polyphony = 64;
    cfg.sample_rate = 48000.0;
    cfg.soundfont_path = parser.isSet(sf2_opt) ? parser.value(sf2_opt).toStdString() : default_soundfont();

    harmonia::audio::SynthSession session;
    if (!session.start(cfg, parser.value(dev_opt).toStdString())) {
        // Fallback gracioso para Headless se o driver de audio nao estiver disponivel
        cfg.driver = harmonia::audio::AudioDriverMode::Headless;
        if (!session.start(cfg, parser.value(dev_opt).toStdString())) {
            qCritical("Falha ao inicializar SynthSession.");
            return 1;
        }
    }

    harmonia::ui::HarmoniaController controller(session);

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("harmoniaCtrl"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/harmonia/qml/Main.qml")));
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    if (auto* win = qobject_cast<QWindow*>(engine.rootObjects().constFirst())) {
        win->setWidth(parser.value(w_opt).toInt());
        win->setHeight(parser.value(h_opt).toInt());
    }

    const int smoke_ms = parser.value(smoke_opt).toInt();
    if (smoke_ms > 0) {
        QTimer::singleShot(smoke_ms, &app, [&]() {
            controller.refreshTelemetry();
            std::printf("[UI_SMOKE] link_connected=%d link_frames_ok=%u link_crc_err=%u link_seq_gaps=%u hw_drops=%llu ui_drops=%llu\n",
                        controller.linkConnected() ? 1 : 0,
                        static_cast<unsigned>(controller.linkFramesOk()),
                        static_cast<unsigned>(controller.linkCrcErrors()),
                        static_cast<unsigned>(controller.linkSeqGaps()),
                        static_cast<unsigned long long>(controller.hwQueueDrops()),
                        static_cast<unsigned long long>(controller.uiQueueDrops()));
            std::fflush(stdout);
            app.quit();
        });
    }

    const int rc = app.exec();
    session.stop();
    return rc;
}