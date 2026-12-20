/*
 * GENESIS STUDIO -- Cellular automata first-light.
 *
 * ARMISTICE Protocol // PHOENIX // GENESIS
 */

#include "genesis_studio.h"
#include "armistice/armistice_export_notice.h"

#include "armistice/armistice_anim.h"
#include "armistice/armistice_bootstrap.h"
#include "armistice/armistice_theme.h"
#include "armistice/armistice_toast.h"

#include <QApplication>
#include <QCloseEvent>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include "armistice/armistice_paths.h"
#include <QSaveFile>
#include <QRegularExpression>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QVBoxLayout>

using Armistice::Palette;
using Armistice::toHex;
using Armistice::ArmisticeDropdown;
using Armistice::ArmisticeIdentityHeader;
using Armistice::ArmisticeSectionLabel;
using Armistice::ArmisticeSigil;

/* =========================================================================
 * Constructor
 * ========================================================================= */

GenesisStudio::GenesisStudio(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("GENESIS // Grid Evolution");
    applyWindowPreset(this, WindowPreset::Canvas);
    armisticeFramelessSetup(this);
    setStatusBar(nullptr);
    setAttribute(Qt::WA_TranslucentBackground, false);

    auto *container = new QWidget;
    setCentralWidget(container);
    auto *rootLayout = new QVBoxLayout(container);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    m_titleBar = new ArmisticeTitleBar(this, "GENESIS", IDENTITY_LAT);
    rootLayout->addWidget(m_titleBar);
    connect(m_titleBar, &ArmisticeTitleBar::minimizeClicked, this, [this]() {
        ArmisticeAnim::minimize(this);
    });
    connect(m_titleBar, &ArmisticeTitleBar::maximizeClicked, this, [this]() {
        if (isMaximized()) ArmisticeAnim::unmaximize(this);
        else               ArmisticeAnim::maximize(this);
    });
    connect(m_titleBar, &ArmisticeTitleBar::closeClicked, this, [this]() {
        ArmisticeAnim::closeFade(this);   // fade-to-void, mirror of minimize
    });

    auto *content = new QWidget;
    auto *contentLayout = new QHBoxLayout(content);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);
    rootLayout->addWidget(content, 1);

    const QColor c1 = Armistice::identityColors(IDENTITY_LAT).first;
    const QColor c2 = Armistice::identityColors(IDENTITY_LAT).second;

    m_sidebar = new ArmisticeSidebar(IDENTITY_LAT, 288);
    if (!Armistice::prefersHighContrast()) {
        const QColor rail(0x07, 0x06, 0x0a);
        m_sidebar->setStyleSheet(QStringLiteral(
            "ArmisticeSidebar {background:qradialgradient(cx:0.50,cy:0.08,radius:0.53,"
            "fx:0.50,fy:0.08,stop:0 %1,stop:0.45 %2,stop:0.90 %3,stop:1 %3);"
            "border:none; border-right:1px solid %4;}")
            .arg(toHex(Armistice::blend(rail, c1, 0.12)), toHex(Armistice::blend(rail, c2, 0.04)),
                 toHex(rail), toHex(Armistice::blend(rail, c1, 0.35))));
    }
    auto *sideLayout = m_sidebar->contentLayout();
    contentLayout->addWidget(m_sidebar);

    m_canvas = new GenesisCanvas;
    m_canvas->setAccent(c1, c2);
    m_canvas->setSimulation(&m_sim);
    contentLayout->addWidget(m_canvas, 1);

    container->setStyleSheet(QString("background-color: %1;").arg(toHex(Palette::STYGIAN)));

    /* Simulation defaults: Life on 200x200. */
    m_sim.setGridSize(200, 200);
    m_sim.setRule(genesis::Rule::LIFE);
    m_sim.setSeed(genesis::Seed::RANDOM_SPARSE);

    buildSidebar(sideLayout, c1, c2);

    m_tickTimer.setSingleShot(false);
    m_tickTimer.setInterval(1000 / m_stepsPerSec);
    connect(&m_tickTimer, &QTimer::timeout, this, &GenesisStudio::tick);

    ArmisticeGeometry::restore(this);
    m_canvas->refresh();
    updateMeta();
}

/* =========================================================================
 * Sidebar
 * ========================================================================= */

void GenesisStudio::buildSidebar(QVBoxLayout *lay, const QColor &c1, const QColor &c2) {
    lay->addWidget(new Armistice::ArmisticeIdentityHeader("GENESIS", IDENTITY_LAT));

    /* Rule selector */
    lay->addWidget(new ArmisticeSectionLabel("RULE"));
    m_ruleCombo = new ArmisticeDropdown;
    m_ruleCombo->updateAccent(c1);
    QStringList rules;
    static const genesis::Rule allRules[] = {
        /* 2D CA */
        genesis::Rule::LIFE,
        genesis::Rule::HIGHLIFE,
        genesis::Rule::SEEDS,
        genesis::Rule::DAY_AND_NIGHT,
        genesis::Rule::BRIANS_BRAIN,
        genesis::Rule::MAZE,
        genesis::Rule::LIFE_WITHOUT_DEATH,
        /* 1D CA */
        genesis::Rule::RULE_30,
        genesis::Rule::RULE_54,
        genesis::Rule::RULE_90,
        genesis::Rule::RULE_110,
        genesis::Rule::RULE_150,
        genesis::Rule::RULE_184,
        /* L-systems */
        genesis::Rule::LS_KOCH_SNOWFLAKE,
        genesis::Rule::LS_DRAGON_CURVE,
        genesis::Rule::LS_SIERPINSKI_TRI,
        genesis::Rule::LS_PLANT_BARNSLEY,
        genesis::Rule::LS_FRACTAL_TREE,
        genesis::Rule::LS_HILBERT_CURVE,
        /* Reaction-diffusion (Gray-Scott) */
        genesis::Rule::RD_CORAL,
        genesis::Rule::RD_SPOTS,
        genesis::Rule::RD_MAZE,
        genesis::Rule::RD_MITOSIS,
        genesis::Rule::RD_PULSING_SOLITONS,
        genesis::Rule::RD_WORMS,
        /* DLA */
        genesis::Rule::DLA_CENTER,
        genesis::Rule::DLA_LINE,
        genesis::Rule::DLA_CROSS,
    };
    for (auto r : allRules) {
        rules << QString("%1 \u00b7 %2").arg(genesis::ruleFamily(r), genesis::ruleName(r));
    }
    m_ruleCombo->addItems(rules);
    m_ruleCombo->setMinimumHeight(34);
    connect(m_ruleCombo, &ArmisticeDropdown::currentTextChanged,
            this, &GenesisStudio::onRuleChanged);
    lay->addWidget(m_ruleCombo);
    lay->addSpacing(4);

    /* Seed selector */
    lay->addWidget(new ArmisticeSectionLabel("SEED"));
    m_seedCombo = new ArmisticeDropdown;
    m_seedCombo->updateAccent(c2);
    m_seedCombo->addItems({
        "Single Cell", "Random Sparse", "Random Dense",
        "Centered Block", "Line Middle"
    });
    m_seedCombo->setCurrentText("Random Sparse");
    m_seedCombo->setMinimumHeight(32);
    connect(m_seedCombo, &ArmisticeDropdown::currentTextChanged,
            this, &GenesisStudio::onSeedChanged);
    lay->addWidget(m_seedCombo);
    lay->addSpacing(4);

    // Transport belongs beside the rule and seed: each edit is observed here.
    auto* transport = new QHBoxLayout;
    transport->setSpacing(8);
    lay->addLayout(transport);

    /* Sliders */
    const bool highContrast = Armistice::prefersHighContrast();
    const QString focus = Armistice::ensureContrast(c2, Palette::SERAPH, 3.0);
    const QString sliderCss = Armistice::sliderCss(c1);
    const QString keyCss = QString(
        "font-family: 'Inter'; font-size: 11px; font-weight: 600;"
        "letter-spacing: 0.5px; color: %1; background: transparent;"
    ).arg(toHex(Palette::PRUINA));
    const QString valCss = QString(
        "font-family: 'JetBrains Mono', 'Consolas', monospace; font-size: 12px;"
        "color: %1; background: transparent;"
    ).arg(toHex(Palette::PRUINA));

    auto addRow = [&](const QString &keyText, int lo, int hi, int init,
                      QSlider *&slider, QLabel *&valLbl, const QString &initText) {
        QWidget *row = new QWidget;
        row->setStyleSheet("background: transparent;");
        auto *rl = new QHBoxLayout(row);
        rl->setContentsMargins(0, 0, 0, 0);
        rl->setSpacing(8);
        QLabel *k = new QLabel(keyText);
        k->setMinimumWidth(48);
        k->setStyleSheet(keyCss);
        slider = new QSlider(Qt::Horizontal);
        slider->setRange(lo, hi);
        slider->setValue(init);
        slider->setAccessibleName(keyText);
        slider->setStyleSheet(sliderCss);
        valLbl = new QLabel(initText);
        valLbl->setMinimumWidth(48);
        valLbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        valLbl->setStyleSheet(valCss);
        rl->addWidget(k);
        rl->addWidget(slider, 1);
        rl->addWidget(valLbl);
        lay->addWidget(row);
    };

    lay->addWidget(new ArmisticeSectionLabel("CONTROLS"));
    addRow("Speed", 1, 120, m_stepsPerSec, m_speedSlider, m_speedValue, "20/s");
    connect(m_speedSlider, &QSlider::valueChanged, this, &GenesisStudio::onSpeedChanged);
    Armistice::enhanceSlider(m_speedSlider, 20);

    addRow("Grid", 50, 512, m_gridSize, m_gridSlider, m_gridValue, "200");
    connect(m_gridSlider, &QSlider::valueChanged, this, &GenesisStudio::onGridSizeChanged);
    Armistice::enhanceSlider(m_gridSlider, 200);

    /* Meta */
    m_metaLabel = new QLabel;
    m_metaLabel->setTextFormat(Qt::PlainText);
    m_metaLabel->setMinimumHeight(64);
    m_metaLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_metaLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_metaLabel->setStyleSheet(QString(
        "font-family: 'JetBrains Mono', 'Consolas', monospace; font-size: 11px;"
        "color: %1; background: transparent;"
    ).arg(toHex(Palette::PRUINA)));
    lay->addWidget(m_metaLabel);

    lay->addStretch(1);

    const auto transportButton = [&](const QString& label, const QString& hint, bool primary = false) {
        auto *button = new QPushButton(label);
        button->setMinimumSize(62, 34);
        button->setCursor(Qt::PointingHandCursor);
        button->setToolTip(hint);
        if (!highContrast) {
            const QColor surface = primary ? Armistice::blend(Palette::SERAPH, c1, 0.13)
                                           : Palette::SERAPH;
            const QColor border = primary ? Armistice::blend(Palette::SERAPH, c1, 0.44)
                                          : Palette::EIGENGRAU;
            button->setStyleSheet(QStringLiteral(
                "QPushButton {font-family:'Inter','Segoe UI';font-size:12px;font-weight:%1;"
                "color:%2;background:%3;border:1px solid %4;border-radius:3px;padding:5px 8px;}"
                "QPushButton:hover {background:%5;}"
                "QPushButton:pressed {background:%6;}"
                "QPushButton:focus {border-color:%7;}")
                .arg(primary ? QStringLiteral("700") : QStringLiteral("600"),
                     toHex(Palette::PRUINA), toHex(surface), toHex(border),
                     toHex(Armistice::blend(surface, c1, 0.10)),
                     toHex(Armistice::blend(surface, c1, 0.20)), focus));
        }
        transport->addWidget(button, primary ? 2 : 1);
        return button;
    };
    m_playBtn = transportButton(tr("Play"), tr("Play or pause the simulation (Space)"), true);
    connect(m_playBtn, &QPushButton::clicked, this, &GenesisStudio::togglePlay);
    m_stepBtn = transportButton(tr("Step"), tr("Advance one generation (N or period)"));
    connect(m_stepBtn, &QPushButton::clicked, this, &GenesisStudio::stepOnce);
    m_resetBtn = transportButton(tr("Reseed"), tr("Restart the current rule and seed (R)"));
    connect(m_resetBtn, &QPushButton::clicked, this, &GenesisStudio::resetSim);
    auto *save = new QPushButton(tr("Export PNG"));
    save->setToolTip(tr("Export the current generation (Ctrl+E)"));
    save->setMinimumHeight(32);
    save->setStyleSheet(m_stepBtn->styleSheet());
    save->setCursor(Qt::PointingHandCursor);
    connect(save, &QPushButton::clicked, this, &GenesisStudio::exportPng);
    lay->addWidget(save);
    auto* help = new QLabel("Space · play/pause\nN · one generation   R · reseed");
    help->setWordWrap(true);
    help->setStyleSheet(QString("color:%1;font-family:%2;font-size:11px;")
        .arg(toHex(Palette::PRUINA), Armistice::Fonts::BODY_CHAIN));
    lay->addWidget(help);
}

/* =========================================================================
 * Slots
 * ========================================================================= */

static genesis::Rule parseRuleFromDisplay(const QString &displayName) {
    /* Display "family · name" -- match on the name part. */
    const QString name = displayName.section(QStringLiteral(" \u00b7 "), 1, 1);
    static const genesis::Rule all[] = {
        genesis::Rule::LIFE, genesis::Rule::HIGHLIFE, genesis::Rule::SEEDS,
        genesis::Rule::DAY_AND_NIGHT, genesis::Rule::BRIANS_BRAIN,
        genesis::Rule::MAZE, genesis::Rule::LIFE_WITHOUT_DEATH,
        genesis::Rule::RULE_30, genesis::Rule::RULE_54, genesis::Rule::RULE_90,
        genesis::Rule::RULE_110, genesis::Rule::RULE_150, genesis::Rule::RULE_184,
        genesis::Rule::LS_KOCH_SNOWFLAKE, genesis::Rule::LS_DRAGON_CURVE,
        genesis::Rule::LS_SIERPINSKI_TRI, genesis::Rule::LS_PLANT_BARNSLEY,
        genesis::Rule::LS_FRACTAL_TREE, genesis::Rule::LS_HILBERT_CURVE,
        genesis::Rule::RD_CORAL, genesis::Rule::RD_SPOTS, genesis::Rule::RD_MAZE,
        genesis::Rule::RD_MITOSIS, genesis::Rule::RD_PULSING_SOLITONS,
        genesis::Rule::RD_WORMS,
        genesis::Rule::DLA_CENTER, genesis::Rule::DLA_LINE, genesis::Rule::DLA_CROSS,
    };
    for (auto r : all) if (genesis::ruleName(r) == name) return r;
    return genesis::Rule::LIFE;
}

void GenesisStudio::onRuleChanged(const QString &displayName) {
    auto r = parseRuleFromDisplay(displayName);
    /* 1D rules need a landscape grid (wider than tall). */
    if (genesis::ruleIs1D(r)) {
        const int w = std::max(m_gridSize, 320);
        m_sim.setGridSize(w, std::max(m_gridSize / 2, 180));
    } else {
        m_sim.setGridSize(m_gridSize, m_gridSize);
    }
    m_sim.setRule(r);
    m_canvas->refresh();
    updateMeta();
}

void GenesisStudio::onSeedChanged(const QString &displayName) {
    genesis::Seed s = genesis::Seed::RANDOM_SPARSE;
    if (displayName == "Single Cell")     s = genesis::Seed::SINGLE_CELL;
    else if (displayName == "Random Dense") s = genesis::Seed::RANDOM_DENSE;
    else if (displayName == "Centered Block") s = genesis::Seed::CENTERED_BLOCK;
    else if (displayName == "Line Middle")  s = genesis::Seed::LINE_MIDDLE;
    m_sim.setSeed(s);
    m_canvas->refresh();
    updateMeta();
}

void GenesisStudio::onSpeedChanged(int value) {
    m_stepsPerSec = std::max(1, value);
    if (m_speedValue) m_speedValue->setText(QString("%1/s").arg(m_stepsPerSec));
    m_tickTimer.setInterval(1000 / m_stepsPerSec);
}

void GenesisStudio::onGridSizeChanged(int value) {
    m_gridSize = value;
    if (m_gridValue) m_gridValue->setText(QString::number(m_gridSize));
    if (genesis::ruleIs1D(m_sim.rule())) {
        m_sim.setGridSize(std::max(m_gridSize, 320),
                          std::max(m_gridSize / 2, 180));
    } else {
        m_sim.setGridSize(m_gridSize, m_gridSize);
    }
    m_canvas->refresh();
    updateMeta();
}

void GenesisStudio::exportPng() {
    const QImage frame = m_canvas->snapshot();
    if (frame.isNull()) return;
    const auto dir = Armistice::Paths::exportPath(QStringLiteral("CANON/MATERIA/APP/GENESIS"));
    const auto name = genesis::ruleName(m_sim.rule()).toUpper().replace(QRegularExpression("[^A-Z0-9]+"), "_");
    const auto path = QDir(dir).filePath(QString("GENESIS_%1_G%2_%3.png")
        .arg(name).arg(m_sim.generation()).arg(Armistice::exportStamp()));
    QSaveFile output(path);
    // Keep cell edges exact by using an integer number of pixels per cell.
    const int multiple = qMax(1, 2048 / qMax(frame.width(), frame.height()));
    if (!dir.isEmpty() && QDir().mkpath(dir) && output.open(QIODevice::WriteOnly)
        && frame.scaled(frame.size()*multiple, Qt::IgnoreAspectRatio, Qt::FastTransformation)
            .save(&output, "PNG") && output.commit()) {
        Armistice::showExportNotice(this, path);
    } else {
        auto *message = new Toast(this);
        message->show(tr("Could not save the current generation"));
        QTimer::singleShot(3500, message, &QObject::deleteLater);
    }
}

void GenesisStudio::togglePlay() {
    m_playing = !m_playing;
    if (m_playing) {
        m_tickTimer.start();
        m_playBtn->setText("Pause");
    } else {
        m_tickTimer.stop();
        m_playBtn->setText("Play");
    }
    updateMeta();
}

void GenesisStudio::resetSim() {
    m_sim.reset();
    m_canvas->refresh();
    updateMeta();
}

void GenesisStudio::stepOnce() {
    m_sim.step();
    m_canvas->refresh();
    updateMeta();
}

void GenesisStudio::tick() {
    m_sim.step();
    m_canvas->refresh();
    updateMeta();
}

void GenesisStudio::updateMeta() {
    if (!m_metaLabel) return;
    const QString meta = QString(
        "RULE : %1\n"
        "GRID : %2 x %3\n"
        "GEN  : %4\n"
        "STATE: %5"
    ).arg(genesis::ruleName(m_sim.rule()))
     .arg(m_sim.width()).arg(m_sim.height())
     .arg(m_sim.generation())
     .arg(m_playing ? tr("RUNNING") : tr("PAUSED"));
    m_metaLabel->setText(meta);
}

/* =========================================================================
 * Keys
 * ========================================================================= */

void GenesisStudio::closeEvent(QCloseEvent *event) {
    /* QA-swarm fix: stop the tick timer so it cannot keep stepping the
     * sim against a hidden widget after the window closes. */
    m_tickTimer.stop();
    QMainWindow::closeEvent(event);
}

void GenesisStudio::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_E && event->modifiers() == Qt::ControlModifier) {
        if (!event->isAutoRepeat()) exportPng();
        return;
    }
    const int k = event->key();
    if (k == Qt::Key_Escape) {
        if (event->isAutoRepeat()) return;
        if (m_playing) { togglePlay(); return; }
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        if (now - m_lastEscTime < 500) { close(); return; }
        m_lastEscTime = now;
        return;
    }
    if (k == Qt::Key_X && !(event->modifiers() & Qt::ControlModifier)) { close(); return; }
    if (k == Qt::Key_F || k == Qt::Key_F11) {
        if (isMaximized()) showNormal(); else showMaximized();
        return;
    }
    if (k == Qt::Key_Space) { togglePlay(); return; }
    if (k == Qt::Key_R && !(event->modifiers() & Qt::ControlModifier)) { resetSim(); return; }
    if (k == Qt::Key_Period || k == Qt::Key_N) { stepOnce(); return; }
    if (k == Qt::Key_B && (event->modifiers() & Qt::ControlModifier)) {
        if (m_sidebar) Armistice::toggleSidebar(m_sidebar, 0);
        return;
    }
    QMainWindow::keyPressEvent(event);
}
