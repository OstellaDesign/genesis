#pragma once
/*
 * genesis_canvas.h -- Grid-to-pixels renderer.
 *
 * Reads the Simulation's current grid (row-major uint8_t) and paints
 * cells at the widget's pixel scale. Alive = identity c1, dying = c2
 * (Brian's Brain only), dead = background.
 *
 * ARMISTICE Protocol // PHOENIX // GENESIS
 */

#include <QColor>
#include <QImage>
#include <QWidget>

#include "genesis_engine.h"

class GenesisCanvas : public QWidget {
    Q_OBJECT
public:
    explicit GenesisCanvas(QWidget *parent = nullptr);

    void setSimulation(genesis::Simulation *sim);
    void setAccent(const QColor &c1, const QColor &c2);
    QImage snapshot() const { return m_image; }
    void refresh();   /* re-read grid, repaint */

protected:
    void paintEvent(QPaintEvent *ev) override;

private:
    void rebuildImage();

    genesis::Simulation *m_sim = nullptr;
    QColor m_c1{0x5A, 0xE6, 0x7E};   /* PHOENIX green */
    QColor m_c2{0xE6, 0x5A, 0x7E};   /* PHOENIX rose  */
    QImage m_image;
};
