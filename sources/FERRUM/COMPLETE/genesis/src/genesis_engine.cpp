/*
 * genesis_engine.cpp -- CA engine.
 *
 * ARMISTICE Protocol // PHOENIX // GENESIS
 */

#define _USE_MATH_DEFINES
#include "genesis_engine.h"

#include <armistice/armistice_parallel.h>

#include <QRandomGenerator>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace genesis {

QString ruleName(Rule r) {
    switch (r) {
    case Rule::RULE_30:            return "Rule 30";
    case Rule::RULE_54:            return "Rule 54";
    case Rule::RULE_90:            return "Rule 90 (Sierpinski)";
    case Rule::RULE_110:           return "Rule 110 (Turing)";
    case Rule::RULE_150:           return "Rule 150";
    case Rule::RULE_184:           return "Rule 184 (Traffic)";
    case Rule::LIFE:               return "Life (B3/S23)";
    case Rule::HIGHLIFE:           return "HighLife (B36/S23)";
    case Rule::SEEDS:              return "Seeds (B2/S)";
    case Rule::DAY_AND_NIGHT:      return "Day & Night";
    case Rule::BRIANS_BRAIN:       return "Brian's Brain";
    case Rule::MAZE:               return "Maze (B3/S12345)";
    case Rule::LIFE_WITHOUT_DEATH: return "Life w/o Death";
    case Rule::LS_KOCH_SNOWFLAKE:  return "Koch Snowflake";
    case Rule::LS_DRAGON_CURVE:    return "Dragon Curve";
    case Rule::LS_SIERPINSKI_TRI:  return "Sierpinski Triangle";
    case Rule::LS_PLANT_BARNSLEY:  return "Barnsley Plant";
    case Rule::LS_FRACTAL_TREE:    return "Fractal Tree";
    case Rule::LS_HILBERT_CURVE:   return "Hilbert Curve";
    case Rule::RD_CORAL:           return "Coral";
    case Rule::RD_SPOTS:           return "Spots";
    case Rule::RD_MAZE:            return "Maze (RD)";
    case Rule::RD_MITOSIS:         return "Mitosis";
    case Rule::RD_PULSING_SOLITONS:return "Pulsing Solitons";
    case Rule::RD_WORMS:           return "Worms";
    case Rule::DLA_CENTER:         return "DLA (center seed)";
    case Rule::DLA_LINE:           return "DLA (line seed)";
    case Rule::DLA_CROSS:          return "DLA (cross seed)";
    default:                       return "?";
    }
}

Family familyOf(Rule r) {
    const int v = static_cast<int>(r);
    if (v <= 6)  return Family::CA_1D;
    if (v <= 26) return Family::CA_2D;
    if (v <= 49) return Family::LSYSTEM;
    if (v <= 69) return Family::REACTION_DIFFUSION;
    return Family::DLA;
}

QString ruleFamily(Rule r) {
    switch (familyOf(r)) {
    case Family::CA_1D:              return QStringLiteral("1D Elementary");
    case Family::CA_2D:              return QStringLiteral("2D Totalistic");
    case Family::LSYSTEM:            return QStringLiteral("L-System");
    case Family::REACTION_DIFFUSION: return QStringLiteral("Reaction-Diffusion");
    case Family::DLA:                return QStringLiteral("DLA");
    }
    return QStringLiteral("?");
}

bool ruleIs1D(Rule r) {
    return familyOf(r) == Family::CA_1D;
}

/* Map enum -> Wolfram rule number. */
static int wolframRuleNumber(Rule r) {
    switch (r) {
    case Rule::RULE_30:  return 30;
    case Rule::RULE_54:  return 54;
    case Rule::RULE_90:  return 90;
    case Rule::RULE_110: return 110;
    case Rule::RULE_150: return 150;
    case Rule::RULE_184: return 184;
    default:             return 0;
    }
}

Simulation::Simulation() {
    setGridSize(320, 200);
}

void Simulation::setRule(Rule r) {
    if (m_rule == r) return;
    m_rule = r;
    reset();
}

void Simulation::setGridSize(int w, int h) {
    w = std::max(4, w);
    h = std::max(4, h);
    if (w == m_w && h == m_h) return;
    m_w = w; m_h = h;
    m_grid.resize(static_cast<size_t>(w) * h);
    m_scratch.resize(m_grid.size());
    reset();
}

void Simulation::setSeed(Seed s, quint64 salt) {
    m_seed = s;
    m_salt = salt;
    reset();
}

void Simulation::reset() {
    if (m_salt) {
        std::seed_seq sequence{quint32(m_salt), quint32(m_salt >> 32)};
        m_seeded.seed(sequence);
    }
    std::fill(m_grid.begin(), m_grid.end(), 0);
    std::fill(m_scratch.begin(), m_scratch.end(), 0);
    m_gen = 0;
    m_row1d = 0;
    m_lsDepth = 0;
    m_lsNeedsRaster = true;

    /* Family-specific inits bypass the CA seed logic below. */
    const Family fam = familyOf(m_rule);
    if (fam == Family::LSYSTEM) {
        rasterLSystem();
        return;
    }
    if (fam == Family::REACTION_DIFFUSION) {
        initRD();
        return;
    }
    if (fam == Family::DLA) {
        initDLA();
        return;
    }

    auto setCell = [&](int x, int y, uint8_t v) {
        if (x < 0 || x >= m_w || y < 0 || y >= m_h) return;
        m_grid[static_cast<size_t>(y) * m_w + x] = v;
    };

    const int cx = m_w / 2;
    const int cy = m_h / 2;

    if (ruleIs1D(m_rule)) {
        /* 1D rules: seed the first row (top of the image). Subsequent
           rows are filled by step1D as time advances. */
        switch (m_seed) {
        case Seed::SINGLE_CELL:
        case Seed::CENTERED_BLOCK:
            setCell(cx, 0, 1);
            break;
        case Seed::LINE_MIDDLE:
            for (int x = m_w / 4; x < 3 * m_w / 4; ++x) setCell(x, 0, 1);
            break;
        case Seed::RANDOM_SPARSE: {
            auto *rng = m_salt ? &m_seeded : QRandomGenerator::global();
            for (int x = 0; x < m_w; ++x) setCell(x, 0, (rng->generate() & 15) == 0 ? 1 : 0);
        } break;
        case Seed::RANDOM_DENSE: {
            auto *rng = m_salt ? &m_seeded : QRandomGenerator::global();
            for (int x = 0; x < m_w; ++x) setCell(x, 0, (rng->generate() & 1));
        } break;
        }
        m_row1d = 1;   /* next step writes row 1 */
    } else {
        auto *rng = m_salt ? &m_seeded : QRandomGenerator::global();
        switch (m_seed) {
        case Seed::SINGLE_CELL:
            setCell(cx, cy, 1);
            break;
        case Seed::CENTERED_BLOCK:
            for (int dy = -2; dy <= 2; ++dy)
                for (int dx = -2; dx <= 2; ++dx) setCell(cx + dx, cy + dy, 1);
            break;
        case Seed::LINE_MIDDLE:
            for (int x = m_w / 4; x < 3 * m_w / 4; ++x) setCell(x, cy, 1);
            break;
        case Seed::RANDOM_SPARSE:
            for (int y = 0; y < m_h; ++y)
                for (int x = 0; x < m_w; ++x)
                    setCell(x, y, (rng->generate() % 100) < 8 ? 1 : 0);
            break;
        case Seed::RANDOM_DENSE:
            for (int y = 0; y < m_h; ++y)
                for (int x = 0; x < m_w; ++x)
                    setCell(x, y, (rng->generate() & 1));
            break;
        }
    }
}

void Simulation::step() {
    switch (familyOf(m_rule)) {
    case Family::CA_1D:              step1D();      break;
    case Family::CA_2D:              step2D();      break;
    case Family::LSYSTEM:            stepLSystem(); break;
    case Family::REACTION_DIFFUSION: stepRD();      break;
    case Family::DLA:                stepDLA();     break;
    }
    ++m_gen;
}

void Simulation::step1D() {
    /* Elementary CA: next row = f(previous row's triplets).
       Source = m_row1d - 1, destination = m_row1d. If we hit bottom,
       scroll everything up by one row so new generations keep appearing. */
    const int rule = wolframRuleNumber(m_rule);
    int srcRow = m_row1d - 1;
    int dstRow = m_row1d;
    if (srcRow < 0) srcRow = 0;
    if (dstRow >= m_h) {
        /* scroll up */
        std::memmove(&m_grid[0], &m_grid[m_w],
                     static_cast<size_t>(m_w) * (m_h - 1));
        std::memset(&m_grid[static_cast<size_t>(m_w) * (m_h - 1)], 0, m_w);
        srcRow = m_h - 2;
        dstRow = m_h - 1;
    }
    for (int x = 0; x < m_w; ++x) {
        const int xl = (x - 1 + m_w) % m_w;
        const int xr = (x + 1) % m_w;
        const int triplet = ((m_grid[static_cast<size_t>(srcRow) * m_w + xl] & 1) << 2)
                          | ((m_grid[static_cast<size_t>(srcRow) * m_w + x]  & 1) << 1)
                          |  (m_grid[static_cast<size_t>(srcRow) * m_w + xr] & 1);
        m_grid[static_cast<size_t>(dstRow) * m_w + x] =
            static_cast<uint8_t>((rule >> triplet) & 1);
    }
    ++m_row1d;
}

void Simulation::step2D() {
    /* Outer-totalistic neighbor count on Moore 3x3 (toroidal wrap). */
    const int W = m_w, H = m_h;
    auto at = [&](int x, int y) {
        x = (x + W) % W;
        y = (y + H) % H;
        return m_grid[static_cast<size_t>(y) * W + x];
    };
    auto birth  = [&](int n) {
        switch (m_rule) {
        case Rule::LIFE:               return n == 3;
        case Rule::HIGHLIFE:           return n == 3 || n == 6;
        case Rule::SEEDS:              return n == 2;
        case Rule::DAY_AND_NIGHT:      return n == 3 || n == 6 || n == 7 || n == 8;
        case Rule::BRIANS_BRAIN:       return n == 2;
        case Rule::MAZE:               return n == 3;
        case Rule::LIFE_WITHOUT_DEATH: return n == 3;
        default:                       return false;
        }
    };
    auto survive = [&](int n) {
        switch (m_rule) {
        case Rule::LIFE:               return n == 2 || n == 3;
        case Rule::HIGHLIFE:           return n == 2 || n == 3;
        case Rule::SEEDS:              return false;
        case Rule::DAY_AND_NIGHT:      return n == 3 || n == 4 || n == 6 || n == 7 || n == 8;
        case Rule::BRIANS_BRAIN:       return false;   /* Brian's Brain: alive -> dying, no survival */
        case Rule::MAZE:               return n >= 1 && n <= 5;
        case Rule::LIFE_WITHOUT_DEATH: return true;    /* once alive, always alive */
        default:                       return false;
        }
    };

    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            /* Count only ALIVE neighbors (value == 1). */
            int n = 0;
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (dx == 0 && dy == 0) continue;
                    if (at(x + dx, y + dy) == 1) ++n;
                }
            }
            const uint8_t cell = at(x, y);
            uint8_t next = 0;
            if (m_rule == Rule::BRIANS_BRAIN) {
                /* 3-state: 0 dead, 1 alive, 2 dying.
                     alive -> dying
                     dying -> dead
                     dead  -> alive if exactly 2 alive neighbors */
                if (cell == 1) next = 2;
                else if (cell == 2) next = 0;
                else next = (n == 2) ? 1 : 0;
            } else {
                if (cell == 1) {
                    next = survive(n) ? 1 : 0;
                } else {
                    next = birth(n) ? 1 : 0;
                }
            }
            m_scratch[static_cast<size_t>(y) * W + x] = next;
        }
    }
    m_grid.swap(m_scratch);
}

/* =========================================================================
 * L-SYSTEMS -- grammar + turtle graphics rasterised onto the grid.
 *
 * Each preset defines an axiom + rewrite rules + turn angle + iteration
 * cap. We rewrite the string m_lsDepth times (grown by step()) and then
 * trace a turtle through the result, setting m_grid cells to 255 along
 * the path. Canvas renders 255 as the identity c1 color.
 * ========================================================================= */

namespace {
struct LSPreset {
    const char*     axiom;
    std::vector<std::pair<char, const char*>> rules;
    double          angleDeg;
    int             maxDepth;
    double          startAngleDeg;   /* initial heading, 0 = east, 90 = north */
    double          marginFrac;      /* viewport margin as fraction of min(w,h) */
};
}

static LSPreset lsPresetFor(Rule r) {
    switch (r) {
    case Rule::LS_KOCH_SNOWFLAKE:
        return { "F--F--F",
                 {{'F', "F+F--F+F"}}, 60.0, 5, 0.0, 0.10 };
    case Rule::LS_DRAGON_CURVE:
        return { "FX",
                 {{'X', "X+YF+"}, {'Y', "-FX-Y"}}, 90.0, 12, 0.0, 0.10 };
    case Rule::LS_SIERPINSKI_TRI:
        /* Sierpinski via arrowhead */
        return { "A",
                 {{'A', "B-A-B"}, {'B', "A+B+A"}}, 60.0, 7, 0.0, 0.08 };
    case Rule::LS_PLANT_BARNSLEY:
        return { "X",
                 {{'X', "F+[[X]-X]-F[-FX]+X"}, {'F', "FF"}},
                 25.0, 6, 90.0, 0.06 };
    case Rule::LS_FRACTAL_TREE:
        return { "X",
                 {{'X', "F[+X][-X]FX"}, {'F', "FF"}},
                 22.5, 7, 90.0, 0.06 };
    case Rule::LS_HILBERT_CURVE:
        return { "A",
                 {{'A', "-BF+AFA+FB-"}, {'B', "+AF-BFB-FA+"}}, 90.0, 6, 0.0, 0.08 };
    default:
        return { "F", {}, 90.0, 1, 0.0, 0.1 };
    }
}

void Simulation::rasterLSystem() {
    std::fill(m_grid.begin(), m_grid.end(), 0);
    const LSPreset preset = lsPresetFor(m_rule);
    m_lsDepthMax = preset.maxDepth;
    const int depth = std::clamp(m_lsDepth, 1, m_lsDepthMax);

    /* Expand string. */
    std::string s = preset.axiom;
    for (int d = 0; d < depth; ++d) {
        std::string out;
        out.reserve(s.size() * 4);
        for (char c : s) {
            bool replaced = false;
            for (const auto &rule : preset.rules) {
                if (rule.first == c) { out.append(rule.second); replaced = true; break; }
            }
            if (!replaced) out.push_back(c);
        }
        s = std::move(out);
        /* Safety -- billion-char strings are not welcome. */
        if (s.size() > 5'000'000) break;
    }

    /* Pass 1: dry-run turtle to get bounds, no drawing. */
    struct Pose { double x, y, a; };
    Pose p0{0.0, 0.0, preset.startAngleDeg * M_PI / 180.0};
    double minX = 0, maxX = 0, minY = 0, maxY = 0;
    const double len = 1.0;
    const double dA  = preset.angleDeg * M_PI / 180.0;
    std::vector<Pose> stack;
    Pose p = p0;
    for (char c : s) {
        switch (c) {
        case 'F': case 'A': case 'B': case 'G': {
            const double nx = p.x + len * std::cos(p.a);
            const double ny = p.y + len * std::sin(p.a);
            minX = std::min(minX, nx); maxX = std::max(maxX, nx);
            minY = std::min(minY, ny); maxY = std::max(maxY, ny);
            p.x = nx; p.y = ny;
        } break;
        case 'f': {
            const double nx = p.x + len * std::cos(p.a);
            const double ny = p.y + len * std::sin(p.a);
            minX = std::min(minX, nx); maxX = std::max(maxX, nx);
            minY = std::min(minY, ny); maxY = std::max(maxY, ny);
            p.x = nx; p.y = ny;
        } break;
        case '+': p.a += dA; break;
        case '-': p.a -= dA; break;
        case '[': stack.push_back(p); break;
        case ']': if (!stack.empty()) { p = stack.back(); stack.pop_back(); } break;
        default: break;
        }
    }

    const double bw = std::max(1e-6, maxX - minX);
    const double bh = std::max(1e-6, maxY - minY);
    const int mgn = static_cast<int>(std::min(m_w, m_h) * preset.marginFrac);
    const int vw = std::max(1, m_w - 2 * mgn);
    const int vh = std::max(1, m_h - 2 * mgn);
    const double sx = vw / bw;
    const double sy = vh / bh;
    const double scale = std::min(sx, sy);

    auto mapX = [&](double x) {
        return (x - minX) * scale + (m_w - bw * scale) * 0.5;
    };
    auto mapY = [&](double y) {
        /* Flip Y so +angle = up on screen. */
        return m_h - ((y - minY) * scale + (m_h - bh * scale) * 0.5);
    };

    auto plot = [&](int x, int y) {
        if (x < 0 || x >= m_w || y < 0 || y >= m_h) return;
        m_grid[static_cast<size_t>(y) * m_w + x] = 255;
    };
    auto drawLine = [&](double ax, double ay, double bx, double by) {
        /* Bresenham */
        int x0 = static_cast<int>(mapX(ax));
        int y0 = static_cast<int>(mapY(ay));
        int x1 = static_cast<int>(mapX(bx));
        int y1 = static_cast<int>(mapY(by));
        const int ddx = std::abs(x1 - x0);
        const int ddy = -std::abs(y1 - y0);
        const int stepX = (x0 < x1) ? 1 : -1;
        const int stepY = (y0 < y1) ? 1 : -1;
        int err = ddx + ddy;
        while (true) {
            plot(x0, y0);
            if (x0 == x1 && y0 == y1) break;
            const int e2 = 2 * err;
            if (e2 >= ddy) { err += ddy; x0 += stepX; }
            if (e2 <= ddx) { err += ddx; y0 += stepY; }
        }
    };

    /* Pass 2: actually draw. */
    stack.clear();
    p = p0;
    for (char c : s) {
        switch (c) {
        case 'F': case 'A': case 'B': case 'G': {
            const double nx = p.x + len * std::cos(p.a);
            const double ny = p.y + len * std::sin(p.a);
            drawLine(p.x, p.y, nx, ny);
            p.x = nx; p.y = ny;
        } break;
        case 'f': {
            p.x += len * std::cos(p.a);
            p.y += len * std::sin(p.a);
        } break;
        case '+': p.a += dA; break;
        case '-': p.a -= dA; break;
        case '[': stack.push_back(p); break;
        case ']': if (!stack.empty()) { p = stack.back(); stack.pop_back(); } break;
        default: break;
        }
    }
}

void Simulation::stepLSystem() {
    /* Each step grows the rewrite depth by 1 until we hit max. */
    const LSPreset preset = lsPresetFor(m_rule);
    if (m_lsDepth < preset.maxDepth) {
        m_lsDepth += 1;
        rasterLSystem();
    }
    /* If we're already at max depth, step is a no-op (further ticks
       do nothing but increment generation -- UI can pause here). */
}

/* =========================================================================
 * REACTION-DIFFUSION -- Gray-Scott PDE.
 *   dU/dt = Du * lap(U) - U*V^2 + F * (1 - U)
 *   dV/dt = Dv * lap(V) + U*V^2 - (F + K) * V
 *
 * Each preset is a (F, K) parameter pair. We render V (converted to
 * uint8_t 0..255) so established structure reads as "alive".
 * ========================================================================= */

static std::pair<double, double> rdParamsFor(Rule r) {
    switch (r) {
    case Rule::RD_CORAL:            return {0.0545, 0.062};
    case Rule::RD_SPOTS:            return {0.0367, 0.0649};
    case Rule::RD_MAZE:             return {0.029,  0.057};
    case Rule::RD_MITOSIS:          return {0.0367, 0.0649};
    case Rule::RD_PULSING_SOLITONS: return {0.025,  0.06};
    case Rule::RD_WORMS:            return {0.078,  0.061};
    default:                        return {0.0545, 0.062};
    }
}

void Simulation::initRD() {
    const auto p = rdParamsFor(m_rule);
    m_rdF = p.first;
    m_rdK = p.second;

    const size_t N = static_cast<size_t>(m_w) * m_h;
    m_rdU.assign(N, 1.0f);
    m_rdV.assign(N, 0.0f);
    m_rdUNext.assign(N, 1.0f);
    m_rdVNext.assign(N, 0.0f);

    /* Seed V with a central blob. */
    const int cx = m_w / 2;
    const int cy = m_h / 2;
    const int R  = std::max(6, std::min(m_w, m_h) / 12);
    auto *rng = m_salt ? &m_seeded : QRandomGenerator::global();
    for (int y = cy - R; y <= cy + R; ++y) {
        for (int x = cx - R; x <= cx + R; ++x) {
            if (x < 0 || x >= m_w || y < 0 || y >= m_h) continue;
            const int dx = x - cx, dy = y - cy;
            if (dx * dx + dy * dy > R * R) continue;
            const float jitter = (rng->generate() & 0x3FF) / 1024.0f * 0.2f;
            m_rdU[static_cast<size_t>(y) * m_w + x] = 0.5f + jitter;
            m_rdV[static_cast<size_t>(y) * m_w + x] = 0.25f + jitter;
        }
    }

    /* QA-swarm fix: assign (not just fill) so m_grid is guaranteed sized to
     * N here -- the RD render loop writes m_grid[i] for i in [0, m_rdV.size())
     * and must not depend on an externally-held setGridSize size invariant. */
    m_grid.assign(N, 0);
}

void Simulation::stepRD() {
    if (m_rdU.size() != static_cast<size_t>(m_w) * m_h) initRD();

    const int W = m_w, H = m_h;
    const float Du = 0.16f;
    const float Dv = 0.08f;
    const float F  = static_cast<float>(m_rdF);
    const float K  = static_cast<float>(m_rdK);
    const float dt = 1.0f;

    /* Multiple sub-steps per 'step()' so visible change is healthy. */
    const int SUB = 10;
    for (int sub = 0; sub < SUB; ++sub) {
        armistice::parallel_for(0, H, [&](int y) {
            const int yN = (y - 1 + H) % H;
            const int yS = (y + 1) % H;
            for (int x = 0; x < W; ++x) {
                const int xW = (x - 1 + W) % W;
                const int xE = (x + 1) % W;
                const size_t i = static_cast<size_t>(y) * W + x;
                const float u = m_rdU[i], v = m_rdV[i];
                /* 5-point Laplacian, centered stencil. */
                const float lapU =
                    m_rdU[static_cast<size_t>(yN) * W + x] +
                    m_rdU[static_cast<size_t>(yS) * W + x] +
                    m_rdU[static_cast<size_t>(y)  * W + xW] +
                    m_rdU[static_cast<size_t>(y)  * W + xE] - 4.0f * u;
                const float lapV =
                    m_rdV[static_cast<size_t>(yN) * W + x] +
                    m_rdV[static_cast<size_t>(yS) * W + x] +
                    m_rdV[static_cast<size_t>(y)  * W + xW] +
                    m_rdV[static_cast<size_t>(y)  * W + xE] - 4.0f * v;
                const float uvv = u * v * v;
                m_rdUNext[i] = u + dt * (Du * lapU - uvv + F * (1.0f - u));
                m_rdVNext[i] = v + dt * (Dv * lapV + uvv - (F + K) * v);
            }
        });
        m_rdU.swap(m_rdUNext);
        m_rdV.swap(m_rdVNext);
    }

    /* Render V into the grid (clip and map to 0..255). */
    for (size_t i = 0; i < m_rdV.size(); ++i) {
        float v = m_rdV[i] * 2.2f;   /* stretch so mature patterns saturate */
        if (v < 0) v = 0; else if (v > 1) v = 1;
        m_grid[i] = static_cast<uint8_t>(3 + v * 252);   /* 3..255 gradient */
    }
}

/* =========================================================================
 * DLA -- Diffusion-Limited Aggregation.
 * Seed cells are placed first; random walkers spawn at a radius and
 * wander until they touch an occupied cell, then attach. The resulting
 * cluster is the classic branching "lightning" structure.
 * ========================================================================= */

void Simulation::initDLA() {
    std::fill(m_grid.begin(), m_grid.end(), 0);
    const int cx = m_w / 2, cy = m_h / 2;
    auto setOcc = [&](int x, int y) {
        if (x < 0 || x >= m_w || y < 0 || y >= m_h) return;
        m_grid[static_cast<size_t>(y) * m_w + x] = 1;
    };
    switch (m_rule) {
    case Rule::DLA_CENTER:
        setOcc(cx, cy);
        break;
    case Rule::DLA_LINE: {
        const int y = m_h - 2;
        for (int x = 0; x < m_w; ++x) setOcc(x, y);
    } break;
    case Rule::DLA_CROSS:
        setOcc(cx, cy);
        for (int k = 1; k < std::min(m_w, m_h) / 8; ++k) {
            setOcc(cx + k, cy);
            setOcc(cx - k, cy);
            setOcc(cx, cy + k);
            setOcc(cx, cy - k);
        }
        break;
    default: setOcc(cx, cy); break;
    }
    m_dlaOccupied = 0;
    for (uint8_t v : m_grid) if (v) ++m_dlaOccupied;
}

void Simulation::stepDLA() {
    const int W = m_w, H = m_h;
    auto *rng = m_salt ? &m_seeded : QRandomGenerator::global();
    const int cx = W / 2, cy = H / 2;

    auto at = [&](int x, int y) {
        return m_grid[static_cast<size_t>(y) * W + x];
    };

    /* Try to attach N walkers per step. Each walker:
        - spawns at a random point on the outer ring
        - random-walks 4-connected
        - if it lands adjacent to occupied, it attaches
        - if it wanders too far off, we abandon it */
    const int WALKERS_PER_STEP = 150;
    const int MAX_STEPS = std::max(400, (W + H) * 6);

    for (int w = 0; w < WALKERS_PER_STEP; ++w) {
        const double theta = (rng->generate() & 0xFFFF) * (2.0 * M_PI / 65536.0);
        const int R = std::min(W, H) / 2 - 2;
        int x = cx + static_cast<int>(std::cos(theta) * R);
        int y = cy + static_cast<int>(std::sin(theta) * R);
        if (x < 1 || x >= W - 1 || y < 1 || y >= H - 1) continue;

        bool attached = false;
        for (int s = 0; s < MAX_STEPS && !attached; ++s) {
            const int dir = rng->generate() & 3;
            switch (dir) {
            case 0: ++x; break;
            case 1: --x; break;
            case 2: ++y; break;
            case 3: --y; break;
            }
            if (x < 1 || x >= W - 1 || y < 1 || y >= H - 1) break;
            /* Check 4-neighborhood for attachment. */
            if (at(x + 1, y) || at(x - 1, y) ||
                at(x, y + 1) || at(x, y - 1))
            {
                m_grid[static_cast<size_t>(y) * W + x] = 1;
                ++m_dlaOccupied;
                attached = true;
            }
        }
    }
}

} // namespace genesis
