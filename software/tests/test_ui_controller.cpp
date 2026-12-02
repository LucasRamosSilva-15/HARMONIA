#include "harmonia/audio/synth_session.hpp"
#include "harmonia/ui/harmonia_controller.hpp"

#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QSignalSpy>
#include <QtTest/QtTest>

#include <array>
#include <filesystem>
#include <string>

static std::string find_soundfont() {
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

class UiControllerTests : public QObject {
    Q_OBJECT

private slots:
    void test_controller_presets_mixer_and_audio_generation() {
        const std::string sf2 = find_soundfont();
        QVERIFY(!sf2.empty());

        harmonia::audio::AudioEngineConfig cfg{};
        cfg.driver = harmonia::audio::AudioDriverMode::Headless;
        cfg.sample_rate = 48000.0;
        cfg.period_size = 128;
        cfg.polyphony = 64;
        cfg.soundfont_path = sf2;

        harmonia::audio::SynthSession session;
        QVERIFY(session.start(cfg));

        harmonia::ui::HarmoniaController ctrl(session);
        QVERIFY(ctrl.presetModel()->totalCount() > 0);

        ctrl.selectPreset(0, 1);
        ctrl.setMasterGain(0.9);
        ctrl.setReverbLevel(0.4);
        ctrl.setChorusLevel(0.2);

        ctrl.noteOnVirtual(60, 110);
        std::array<float, 128> l{}, r{};
        float max_peak = 0.0f;
        for (int i = 0; i < 16; ++i) {
            const auto st = session.step_headless(l.data(), r.data(), 128);
            QVERIFY(!st.has_non_finite);
            if (st.peak > max_peak) max_peak = st.peak;
        }
        QVERIFY(max_peak > 0.001f);

        ctrl.panicAllNotesOff();
        (void)session.step_headless(l.data(), r.data(), 128);
        ctrl.refreshTelemetry();
        QCOMPARE(ctrl.hwQueueDrops(), quint64{0});
        QCOMPARE(ctrl.uiQueueDrops(), quint64{0});

        session.stop();
    }

    void test_qml_main_loads_and_navigates_without_errors() {
        const std::string sf2 = find_soundfont();
        QVERIFY(!sf2.empty());

        harmonia::audio::AudioEngineConfig cfg{};
        cfg.driver = harmonia::audio::AudioDriverMode::Headless;
        cfg.soundfont_path = sf2;

        harmonia::audio::SynthSession session;
        QVERIFY(session.start(cfg));

        harmonia::ui::HarmoniaController ctrl(session);
        QQuickStyle::setStyle(QStringLiteral("Basic"));

        QQmlApplicationEngine engine;
        QList<QQmlError> qml_errors;
        QObject::connect(&engine, &QQmlApplicationEngine::warnings, [&](const QList<QQmlError>& warnings) {
            qml_errors.append(warnings);
        });

        engine.rootContext()->setContextProperty(QStringLiteral("harmoniaCtrl"), &ctrl);
        engine.load(QUrl(QStringLiteral("qrc:/harmonia/qml/Main.qml")));

        QVERIFY2(qml_errors.isEmpty(), qPrintable(QStringLiteral("QML warnings/errors encontrados")));
        QVERIFY(!engine.rootObjects().isEmpty());

        QObject* root = engine.rootObjects().constFirst();
        for (int idx = 0; idx < 4; ++idx) {
            QVERIFY(root->setProperty("navIndex", idx));
            QCOMPARE(root->property("navIndex").toInt(), idx);
        }

        // Dispara nota virtual e verifica fila UI
        ctrl.noteOnVirtual(64, 100);
        ctrl.noteOffVirtual(64);
        std::array<float, 128> l{}, r{};
        const auto st = session.step_headless(l.data(), r.data(), 128);
        QVERIFY(!st.has_non_finite);

        session.stop();
    }
};

QTEST_MAIN(UiControllerTests)
#include "test_ui_controller.moc"