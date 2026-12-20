#pragma once
/*
 * genesis_engine.h -- Grid evolution kernels.
 *
 * First-light family: CELLULAR AUTOMATA.
 *   - 1D elementary rules (Wolfram): time x space rendered as single image
 *   - 2D outer-totalistic: Conway's Life, Seeds, Brian's Brain, HighLife
 *
 * The studio runs evolve() step() to advance one generation at a time;
 * the canvas reads the current grid and paints it. Simple, fast, and
 * the pattern language is clean.
 *
 * Future families to extend here:
 *   - L-systems (grammar + turtle graphics -> grid rasterize)
 *   - Reaction-diffusion (Gray-Scott, Swift-Hohenberg)
 *   - DLA (stochastic aggregation)
 *
 * ARMISTICE Protocol // PHOENIX // GENESIS
 * AUTHOR: Star Seeker
 */

#include <QString>
#include <QRandomGenerator>
#include <cstdint>
#include <vector>

namespace genesis {

enum class Rule : uint16_t {
    /* 1D elementary (Wolfram rules 0..255 -- we expose key ones) */
    RULE_30            =  1,
    RULE_54            =  2,
    RULE_90            =  3,
    RULE_110           =  4,
    RULE_150           =  5,
    RULE_184           =  6,

    /* 2D outer-totalistic */
    LIFE               = 20,   /* B3/S23 -- Conway */
    HIGHLIFE           = 21,   /* B36/S23 */
    SEEDS              = 22,   /* B2/S */
    DAY_AND_NIGHT      = 23,   /* B3678/S34678 */
    BRIANS_BRAIN       = 24,   /* 3-state */
    MAZE               = 25,   /* B3/S12345 */
    LIFE_WITHOUT_DEATH = 26,   /* B3/S012345678 */

    /* L-systems (grammar + turtle graphics rasterised onto the grid).
       "Step" advances the rewrite depth up to a per-preset cap. */
    LS_KOCH_SNOWFLAKE  = 40,
    LS_DRAGON_CURVE    = 41,
    LS_SIERPINSKI_TRI  = 42,
    LS_PLANT_BARNSLEY  = 43,
    LS_FRACTAL_TREE    = 44,
    LS_HILBERT_CURVE   = 45,

    /* Reaction-diffusion (Gray-Scott). Each preset is a (F, K) pair.
       Step advances one Euler time step of the PDE. */
    RD_CORAL           = 60,
    RD_SPOTS           = 61,
    RD_MAZE            = 62,
    RD_MITOSIS         = 63,
    RD_PULSING_SOLITONS= 64,
    RD_WORMS           = 65,

    /* Diffusion-limited aggregation -- random walkers attach to seed.
       Step spawns a batch of walkers and runs them to attachment. */
    DLA_CENTER         = 80,
    DLA_LINE           = 81,
    DLA_CROSS          = 82,

    NUM_RULES,
};

enum class Family {
    CA_1D,
    CA_2D,
    LSYSTEM,
    REACTION_DIFFUSION,
    DLA
};
Family familyOf(Rule r);

QString ruleName(Rule r);
QString ruleFamily(Rule r);           /* "1D Elementary" or "2D Totalistic" */
bool    ruleIs1D(Rule r);

/* Seed pattern for reset. */
enum class Seed {
    SINGLE_CELL,       /* one live cell center */
    RANDOM_SPARSE,     /* 8% density */
    RANDOM_DENSE,      /* 50% density */
    CENTERED_BLOCK,    /* 5x5 square center */
    LINE_MIDDLE,       /* horizontal line */
};

class Simulation {
public:
    Simulation();

    void setRule(Rule r);
    void setGridSize(int w, int h);
    void setSeed(Seed s, quint64 salt = 0);
    void reset();
    void step();              /* advance one generation */

    Rule rule() const { return m_rule; }
    int  width() const { return m_w; }
    int  height() const { return m_h; }
    int  generation() const { return m_gen; }

    /* Raw grid: row-major, values are:
         0=dead, 1=alive, 2=dying (Brian's Brain only).
       For 1D rules the grid holds the time x space image built up over
       generations -- one row per generation. */
    const std::vector<uint8_t> &grid() const { return m_grid; }

private:
    Rule     m_rule = Rule::LIFE;
    int      m_w = 160, m_h = 160;
    int      m_gen = 0;
    Seed     m_seed = Seed::RANDOM_SPARSE;
    quint64  m_salt = 0;
    QRandomGenerator m_seeded;

    /* Grid encoding:
        0       = dead / background
        1       = alive (c1)
        2       = dying (c2, Brian's Brain only)
        3..255  = continuous intensity (RD field, L-system raster, etc.)
                  rendered as a gradient toward c1. */
    std::vector<uint8_t> m_grid;
    std::vector<uint8_t> m_scratch; /* second buffer for 2D CA update */

    /* Reaction-diffusion auxiliary float fields (U, V concentrations). */
    std::vector<float>   m_rdU, m_rdV, m_rdUNext, m_rdVNext;
    double               m_rdF = 0.0545, m_rdK = 0.062;

    /* DLA state: set of occupied cells + walker spawn radius. */
    int                  m_dlaOccupied = 0;
    int                  m_dlaWalkers = 0;

    /* 1D CA: row cursor within m_grid. */
    int m_row1d = 0;

    /* L-system: rewrite depth in use + rebuild flag. */
    int  m_lsDepth = 0;
    int  m_lsDepthMax = 6;
    bool m_lsNeedsRaster = true;

    void step1D();
    void step2D();
    void stepLSystem();
    void stepRD();
    void stepDLA();

    void initRD();
    void initDLA();
    void rasterLSystem();
};

} // namespace genesis
