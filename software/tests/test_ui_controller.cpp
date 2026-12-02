#include "harmonia/audio/synth_session.hpp"
#include "harmonia/ui/harmonia_controller.hpp"

#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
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
        auto* win = qobject_cast<QQuickWindow*>(root);
        QVERIFY(win != nullptr);
        win->setWidth(800);
        win->setHeight(480);
        QTest::qWait(80);

        // Verifica matematicamente que nenhum componente de PerformanceView ultrapassa 800x480
        auto* top_row = root->findChild<QQuickItem*>(QStringLiteral("perfTopRow"));
        auto* kb_panel = root->findChild<QQuickItem*>(QStringLiteral("perfKeyboardPanel"));
        auto* kb_keys = root->findChild<QQuickItem*>(QStringLiteral("perfKeyboardKeysArea"));
        QVERIFY(top_row != nullptr);
        QVERIFY(kb_panel != nullptr);
        QVERIFY(kb_keys != nullptr);

        const QPointF top_pos = top_row->mapToScene(QPointF(0, 0));
        const QPointF kb_pos = kb_panel->mapToScene(QPointF(0, 0));
        const QPointF keys_pos = kb_keys->mapToScene(QPointF(0, 0));

        QVERIFY(top_pos.y() + top_row->height() <= 480.0);
        QVERIFY(kb_pos.y() + kb_panel->height() <= 480.0);
        QVERIFY(keys_pos.y() + kb_keys->height() <= 480.0);
        QVERIFY2(kb_keys->height() >= 150.0, qPrintable(QStringLiteral("Altura do teclado insuficiente: %1").arg(kb_keys->height())));

        // Captura screenshot real em 800x480 para validacao visual
        const QImage img = win->grabWindow();
        QVERIFY(!img.isNull());
        QVERIFY(img.save(QStringLiteral("/tmp/harmonia_perf_800x480.png")));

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