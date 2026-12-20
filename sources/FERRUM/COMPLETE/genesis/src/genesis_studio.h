/*
 * GENESIS STUDIO -- Grid-evolution explorer.
 *
 * First-light family: Cellular Automata (1D elementary + 2D totalistic).
 * Future: L-systems, reaction-diffusion, DLA share the same studio.
 *
 * ARMISTICE Protocol // PHOENIX // GENESIS
 */

#pragma once

#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QSlider>
#include <QTimer>

#include "armistice/armistice_chrome.h"
#include "armistice/armistice_widgets.h"
#include "genesis_canvas.h"
#include "genesis_engine.h"

class GenesisStudio : public QMainWindow {
    Q_OBJECT
public:
    explicit GenesisStudio(QWidget *parent = nullptr);
    void keyPressEvent(QKeyEvent *event) override;
    void closeEvent(QCloseEvent *event) override;   // QA-swarm fix: stop tick timer on close

private slots:
    void onRuleChanged(const QString &displayName);
    void onSeedChanged(const QString &displayName);
    void onSpeedChanged(int value);
    void onGridSizeChanged(int value);
    void exportPng();
    void togglePlay();
    void resetSim();
    void stepOnce();
    void tick();

private:
    static constexpr const char *IDENTITY_LAT = "PHOENIX";

    void buildSidebar(QVBoxLayout *lay, const QColor &c1, const QColor &c2);
    void updateMeta();

    ArmisticeTitleBar            *m_titleBar = nullptr;
    ArmisticeSidebar             *m_sidebar  = nullptr;
    GenesisCanvas                *m_canvas   = nullptr;

    Armistice::ArmisticeDropdown *m_ruleCombo = nullptr;
    Armistice::ArmisticeDropdown *m_seedCombo = nullptr;
    QSlider                      *m_speedSlider = nullptr;
    QLabel                       *m_speedValue  = nullptr;
    QSlider                      *m_gridSlider  = nullptr;
    QLabel                       *m_gridValue   = nullptr;

    QPushButton *m_playBtn  = nullptr;
    QPushButton *m_stepBtn  = nullptr;
    QPushButton *m_resetBtn = nullptr;

    QLabel *m_metaLabel  = nullptr;

    genesis::Simulation  m_sim;
    QTimer               m_tickTimer;
    bool                 m_playing = false;
    int                  m_stepsPerSec = 20;
    int                  m_gridSize = 200;

    int    m_escCount = 0;
    qint64 m_lastEscTime = 0;
};
