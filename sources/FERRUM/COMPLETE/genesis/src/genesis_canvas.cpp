/*
 * genesis_canvas.cpp -- Grid -> QImage -> widget paint.
 *
 * ARMISTICE Protocol // PHOENIX // GENESIS
 */

#include "genesis_canvas.h"

#include "armistice/armistice_theme.h"

#include <QFont>
#include <QPainter>
#include <QPaintEvent>

using Armistice::Palette;

GenesisCanvas::GenesisCanvas(QWidget *parent)
    : QWidget(parent)
{
    setAutoFillBackground(false);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMinimumSize(480, 360);
}

void GenesisCanvas::setSimulation(genesis::Simulation *sim) {
    m_sim = sim;
    refresh();
}

void GenesisCanvas::setAccent(const QColor &c1, const QColor &c2) {
    m_c1 = c1; m_c2 = c2;
    rebuildImage();
    update();
}

void GenesisCanvas::refresh() {
    rebuildImage();
    update();
}

void GenesisCanvas::rebuildImage() {
    if (!m_sim) { m_image = QImage(); return; }
    const int W = m_sim->width();
    const int H = m_sim->height();
    if (W < 1 || H < 1) { m_image = QImage(); return; }

    m_image = QImage(W, H, QImage::Format_RGB32);
    const QColor bg = Palette::STYGIAN;
    const QRgb cDead  = bg.rgb();
    const QRgb cAlive = m_c1.rgb();
    const QRgb cDying = m_c2.rgb();
    const int bgR = bg.red(), bgG = bg.green(), bgB = bg.blue();
    const int c1R = m_c1.red(), c1G = m_c1.green(), c1B = m_c1.blue();

    const auto &grid = m_sim->grid();
    for (int y = 0; y < H; ++y) {
        QRgb *line = reinterpret_cast<QRgb*>(m_image.scanLine(y));
        for (int x = 0; x < W; ++x) {
            const uint8_t v = grid[static_cast<size_t>(y) * W + x];
            if (v == 0) { line[x] = cDead; continue; }
            if (v == 1) { line[x] = cAlive; continue; }
            if (v == 2) { line[x] = cDying; continue; }
            /* 3..255 gradient -- lerp from bg to c1 over (v-3)/252. */
            const float t = static_cast<float>(v - 3) / 252.0f;
            const int r = static_cast<int>(bgR + t * (c1R - bgR));
            const int g = static_cast<int>(bgG + t * (c1G - bgG));
            const int b = static_cast<int>(bgB + t * (c1B - bgB));
            line[x] = qRgb(r, g, b);
        }
    }
}

void GenesisCanvas::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.fillRect(rect(), Palette::STYGIAN);

    if (m_image.isNull()) {
        p.setPen(Palette::CINIS);
        p.setFont(QFont("Cinzel, Georgia, serif", 14));
        p.drawText(rect(), Qt::AlignCenter,
                   "GENESIS\n\nchoose a rule \u00b7 press STEP");
        return;
    }

    /* Fit image to widget preserving aspect ratio. Nearest-neighbour
       scale so cells stay crisp (no interpolation blur on small grids). */
    const QImage scaled = m_image.scaled(size(),
        Qt::KeepAspectRatio, Qt::FastTransformation);
    const int ox = (width()  - scaled.width())  / 2;
    const int oy = (height() - scaled.height()) / 2;
    p.drawImage(ox, oy, scaled);
}
