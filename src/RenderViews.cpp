#include "RenderViews.h"

#include "TetrisCore.h"

#include <QFont>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QRadialGradient>

#include <algorithm>
#include <cmath>

namespace {

using tetris::TetrisCore;

constexpr int kPaletteCount = 7;
const QColor kPalette[kPaletteCount] = {
    QColor(QStringLiteral("#31D7E8")), // I
    QColor(QStringLiteral("#FFD447")), // O
    QColor(QStringLiteral("#B279FF")), // T
    QColor(QStringLiteral("#4DE28A")), // S
    QColor(QStringLiteral("#FF5E7A")), // Z
    QColor(QStringLiteral("#4F8DFF")), // J
    QColor(QStringLiteral("#FF9B42"))  // L
};

QColor alphaColor(QColor color, int alpha)
{
    color.setAlpha(std::clamp(alpha, 0, 255));
    return color;
}

QRectF cellRect(const QRectF &board, qreal cell, int col, int row)
{
    return QRectF(board.left() + col * cell, board.top() + row * cell, cell, cell);
}

void drawBeveledBlock(QPainter &painter, const QRectF &rect, const QColor &color,
                      qreal opacity = 1.0, bool glow = false)
{
    const qreal inset = std::max(1.2, rect.width() * 0.045);
    const QRectF block = rect.adjusted(inset, inset, -inset, -inset);
    const qreal radius = block.width() * 0.17;

    if (glow) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(alphaColor(color, static_cast<int>(58 * opacity)));
        painter.drawRoundedRect(block.adjusted(-2.2, -2.2, 2.2, 2.2),
                                radius + 2.0, radius + 2.0);
    }

    QColor top = color.lighter(127);
    QColor mid = color;
    QColor bottom = color.darker(148);
    top.setAlpha(static_cast<int>(top.alpha() * opacity));
    mid.setAlpha(static_cast<int>(mid.alpha() * opacity));
    bottom.setAlpha(static_cast<int>(bottom.alpha() * opacity));

    QLinearGradient fill(block.topLeft(), block.bottomLeft());
    fill.setColorAt(0.0, top);
    fill.setColorAt(0.52, mid);
    fill.setColorAt(1.0, bottom);
    painter.setBrush(fill);
    painter.setPen(QPen(alphaColor(color.lighter(170), static_cast<int>(135 * opacity)),
                        0.9));
    painter.drawRoundedRect(block, radius, radius);

    painter.save();
    QPainterPath clip;
    clip.addRoundedRect(block, radius, radius);
    painter.setClipPath(clip);

    QLinearGradient gloss(block.topLeft(),
                          QPointF(block.left(), block.center().y()));
    gloss.setColorAt(0.0, QColor(255, 255, 255, static_cast<int>(92 * opacity)));
    gloss.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter.fillRect(block, gloss);

    painter.setPen(QPen(QColor(255, 255, 255, static_cast<int>(108 * opacity)), 1.0));
    painter.drawLine(QPointF(block.left() + radius * 0.7, block.top() + 2.0),
                     QPointF(block.right() - radius * 0.7, block.top() + 2.0));
    painter.setPen(QPen(QColor(0, 0, 0, static_cast<int>(76 * opacity)), 1.1));
    painter.drawLine(QPointF(block.left() + radius * 0.7, block.bottom() - 2.0),
                     QPointF(block.right() - radius * 0.7, block.bottom() - 2.0));
    painter.restore();
}

void drawGhostBlock(QPainter &painter, const QRectF &rect, const QColor &color)
{
    const QRectF ghost = rect.adjusted(2.4, 2.4, -2.4, -2.4);
    const qreal radius = ghost.width() * 0.17;
    painter.setPen(QPen(alphaColor(color.lighter(140), 128), 1.25));
    painter.setBrush(alphaColor(color, 26));
    painter.drawRoundedRect(ghost, radius, radius);

    const QRectF dot(ghost.center().x() - 1.2, ghost.center().y() - 1.2, 2.4, 2.4);
    painter.setPen(Qt::NoPen);
    painter.setBrush(alphaColor(color, 82));
    painter.drawEllipse(dot);
}

struct MaskBounds {
    int minRow = 4;
    int maxRow = -1;
    int minCol = 4;
    int maxCol = -1;
};

MaskBounds maskBounds(int type, int rotation)
{
    MaskBounds bounds;
    const int box = TetrisCore::boxSize(type);
    const uint16_t mask = TetrisCore::shapeMask(type, rotation);
    for (int r = 0; r < box; ++r) {
        for (int c = 0; c < box; ++c) {
            if ((mask & (uint16_t(1) << (r * 4 + c))) == 0)
                continue;
            bounds.minRow = std::min(bounds.minRow, r);
            bounds.maxRow = std::max(bounds.maxRow, r);
            bounds.minCol = std::min(bounds.minCol, c);
            bounds.maxCol = std::max(bounds.maxCol, c);
        }
    }
    return bounds;
}

void drawPreviewPiece(QPainter &painter, const QRectF &area, int type,
                      qreal cell, qreal opacity, bool glow)
{
    if (type < 0 || type >= kPaletteCount)
        return;
    const MaskBounds bounds = maskBounds(type, 0);
    if (bounds.maxRow < 0)
        return;
    const qreal width = (bounds.maxCol - bounds.minCol + 1) * cell;
    const qreal height = (bounds.maxRow - bounds.minRow + 1) * cell;
    const qreal originX = area.center().x() - width / 2.0 - bounds.minCol * cell;
    const qreal originY = area.center().y() - height / 2.0 - bounds.minRow * cell;
    const uint16_t mask = TetrisCore::shapeMask(type, 0);
    const int box = TetrisCore::boxSize(type);
    for (int r = 0; r < box; ++r) {
        for (int c = 0; c < box; ++c) {
            if ((mask & (uint16_t(1) << (r * 4 + c))) == 0)
                continue;
            drawBeveledBlock(painter,
                             QRectF(originX + c * cell, originY + r * cell, cell, cell),
                             kPalette[type], opacity, glow);
        }
    }
}

void drawFloatingPiece(QPainter &painter, qreal cx, qreal cy, qreal cell,
                       int type, int rotation, qreal angle, int fillAlpha, int strokeAlpha)
{
    const int box = TetrisCore::boxSize(type);
    const uint16_t mask = TetrisCore::shapeMask(type, rotation);
    const QColor color = kPalette[type];
    painter.save();
    painter.translate(cx, cy);
    painter.rotate(angle);
    for (int r = 0; r < box; ++r) {
        for (int c = 0; c < box; ++c) {
            if ((mask & (uint16_t(1) << (r * 4 + c))) == 0)
                continue;
            const QRectF block((c - box / 2.0) * cell + 1.5,
                               (r - box / 2.0) * cell + 1.5,
                               cell - 3.0, cell - 3.0);
            painter.setPen(Qt::NoPen);
            painter.setBrush(alphaColor(color, fillAlpha));
            painter.drawRoundedRect(block, cell * 0.16, cell * 0.16);
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(alphaColor(color.lighter(135), strokeAlpha), 1.2));
            painter.drawRoundedRect(block, cell * 0.16, cell * 0.16);
        }
    }
    painter.restore();
}

void drawRadialGlow(QPainter &painter, const QPointF &center, qreal radius,
                    const QColor &inner, int innerAlpha)
{
    QRadialGradient gradient(center, radius);
    gradient.setColorAt(0.0, alphaColor(inner, innerAlpha));
    gradient.setColorAt(0.42, alphaColor(inner, innerAlpha / 3));
    gradient.setColorAt(1.0, alphaColor(inner, 0));
    painter.fillRect(painter.viewport(), gradient);
}

} // namespace

// ---------------------------------------------------------------------------
// BoardView
// ---------------------------------------------------------------------------

BoardView::BoardView(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    // The painted board has rounded corners. Keep the item transparent so the
    // glass card shows through the anti-aliased corner cut-outs.
    setOpaquePainting(false);
    m_flashTimer = new QTimer(this);
    m_flashTimer->setInterval(16);
    m_flashTimer->setTimerType(Qt::PreciseTimer);
    connect(m_flashTimer, &QTimer::timeout, this, &BoardView::onFlashTick);
}

void BoardView::setEngine(GameEngine *engine)
{
    if (m_engine == engine)
        return;
    if (m_engine)
        disconnect(m_engine, nullptr, this, nullptr);
    m_engine = engine;
    if (m_engine) {
        connect(m_engine, &GameEngine::boardChanged,
                this, &BoardView::onBoardChanged);
        connect(m_engine, &GameEngine::linesCleared,
                this, &BoardView::onLinesCleared);
    }
    m_flashRows.clear();
    m_flashTimer->stop();
    emit engineChanged();
    update();
}

void BoardView::onBoardChanged()
{
    if (m_engine && m_engine->ready()) {
        m_flashRows.clear();
        m_flashTimer->stop();
    }
    update();
}

void BoardView::onLinesCleared(int count, const QList<int> &rows)
{
    Q_UNUSED(count)
    m_flashRows.clear();
    for (int row : rows) {
        if (row >= 0 && row < TetrisCore::Rows)
            m_flashRows.append(row);
    }
    if (!m_flashRows.isEmpty()) {
        m_flashClock.start();
        m_flashTimer->start();
    }
}

void BoardView::onFlashTick()
{
    if (!m_flashClock.isValid()
        || m_flashClock.elapsed() >= m_flashDurationMs) {
        m_flashTimer->stop();
        m_flashRows.clear();
    }
    update();
}

void BoardView::paint(QPainter *painter)
{
    if (!painter || !m_engine)
        return;
    QPainter &p = *painter;
    const QRectF bounds = boundingRect();
    if (bounds.width() < 10.0 || bounds.height() < 10.0)
        return;

    const qreal cell = std::min(bounds.width() / TetrisCore::Columns,
                                bounds.height() / TetrisCore::Rows);
    const QRectF board((bounds.width() - cell * TetrisCore::Columns) / 2.0,
                       (bounds.height() - cell * TetrisCore::Rows) / 2.0,
                       cell * TetrisCore::Columns, cell * TetrisCore::Rows);
    const tetris::TetrisCore &core = m_engine->core();
    const auto phase = core.phase();

    p.save();
    QPainterPath clip;
    clip.addRoundedRect(board, 14.0, 14.0);
    p.setClipPath(clip);

    QLinearGradient background(board.topLeft(), board.bottomRight());
    background.setColorAt(0.0, QColor(QStringLiteral("#070C1A")));
    background.setColorAt(0.5, QColor(QStringLiteral("#0B1226")));
    background.setColorAt(1.0, QColor(QStringLiteral("#080A18")));
    p.fillRect(board, background);

    // Quietly lit wells give each cell a tactile location without drawing 400
    // QML items or a full grid of heavy borders.
    p.setPen(Qt::NoPen);
    for (int r = 0; r < TetrisCore::Rows; ++r) {
        for (int c = 0; c < TetrisCore::Columns; ++c) {
            const QRectF well = cellRect(board, cell, c, r).adjusted(
                1.5, 1.5, -1.5, -1.5);
            const int alpha = ((r + c) & 1) ? 8 : 4;
            p.setBrush(QColor(255, 255, 255, alpha));
            p.drawRoundedRect(well, cell * 0.13, cell * 0.13);
        }
    }

    p.setPen(QPen(QColor(255, 255, 255, 12), 1.0));
    for (int c = 1; c < TetrisCore::Columns; ++c) {
        const qreal x = board.left() + c * cell;
        p.drawLine(QPointF(x, board.top() + 4.0),
                   QPointF(x, board.bottom() - 4.0));
    }
    for (int r = 1; r < TetrisCore::Rows; ++r) {
        const qreal y = board.top() + r * cell;
        p.drawLine(QPointF(board.left() + 4.0, y),
                   QPointF(board.right() - 4.0, y));
    }

    // Locked cells.
    const auto &cells = core.cells();
    for (int r = 0; r < TetrisCore::Rows; ++r) {
        for (int c = 0; c < TetrisCore::Columns; ++c) {
            const int value = cells[static_cast<size_t>(r * TetrisCore::Columns + c)];
            if (value <= 0 || value > kPaletteCount)
                continue;
            drawBeveledBlock(p, cellRect(board, cell, c, r), kPalette[value - 1]);
        }
    }

    const TetrisCore::Piece piece = core.currentPiece();
    const bool hasLivePiece = piece.type >= 0
        && (phase == TetrisCore::Phase::Playing || phase == TetrisCore::Phase::Paused);

    if (hasLivePiece) {
        const int ghostY = core.ghostY();
        if (ghostY != piece.y) {
            const int box = TetrisCore::boxSize(piece.type);
            const uint16_t mask = TetrisCore::shapeMask(piece.type, piece.rotation);
            for (int r = 0; r < box; ++r) {
                for (int c = 0; c < box; ++c) {
                    if ((mask & (uint16_t(1) << (r * 4 + c))) == 0)
                        continue;
                    const int br = ghostY + r;
                    const int bc = piece.x + c;
                    if (br < 0 || br >= TetrisCore::Rows
                        || bc < 0 || bc >= TetrisCore::Columns)
                        continue;
                    drawGhostBlock(p, cellRect(board, cell, bc, br),
                                   kPalette[piece.type]);
                }
            }
        }

        const int box = TetrisCore::boxSize(piece.type);
        const uint16_t mask = TetrisCore::shapeMask(piece.type, piece.rotation);
        for (int r = 0; r < box; ++r) {
            for (int c = 0; c < box; ++c) {
                if ((mask & (uint16_t(1) << (r * 4 + c))) == 0)
                    continue;
                const int br = piece.y + r;
                const int bc = piece.x + c;
                if (br < 0 || br >= TetrisCore::Rows
                    || bc < 0 || bc >= TetrisCore::Columns)
                    continue;
                drawBeveledBlock(p, cellRect(board, cell, bc, br),
                                 kPalette[piece.type], 1.0, true);
            }
        }
    }

    // Brief luminous sweep over rows that just cleared. Timer only runs while
    // the 260 ms animation is alive, never during normal idle/play.
    if (m_flashTimer->isActive() && m_flashClock.isValid() && !m_flashRows.isEmpty()) {
        const qreal t = std::clamp(m_flashClock.elapsed()
                                       / static_cast<qreal>(m_flashDurationMs),
                                   0.0, 1.0);
        const qreal fade = (1.0 - t) * (1.0 - t);
        for (int row : m_flashRows) {
            const QRectF band(board.left(), board.top() + row * cell,
                              board.width(), cell);
            QLinearGradient glow(0.0, band.top(), 0.0, band.bottom());
            glow.setColorAt(0.0, QColor(190, 246, 255, 0));
            glow.setColorAt(0.44, QColor(190, 246, 255, static_cast<int>(150 * fade)));
            glow.setColorAt(0.5, QColor(255, 255, 255, static_cast<int>(235 * fade)));
            glow.setColorAt(0.56, QColor(190, 246, 255, static_cast<int>(150 * fade)));
            glow.setColorAt(1.0, QColor(190, 246, 255, 0));
            p.fillRect(band, glow);
        }
    }

    p.restore();
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(255, 255, 255, 34), 1.0));
    p.drawRoundedRect(board.adjusted(0.5, 0.5, -0.5, -0.5), 14.0, 14.0);
}

// ---------------------------------------------------------------------------
// PiecePreviewView
// ---------------------------------------------------------------------------

PiecePreviewView::PiecePreviewView(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
}

void PiecePreviewView::setEngine(GameEngine *engine)
{
    if (m_engine == engine)
        return;
    if (m_engine)
        disconnect(m_engine, nullptr, this, nullptr);
    m_engine = engine;
    if (m_engine) {
        connect(m_engine, &GameEngine::previewChanged, this,
                [this]() { update(); });
    }
    emit engineChanged();
    update();
}

void PiecePreviewView::setMode(int mode)
{
    mode = std::clamp(mode, 0, 1);
    if (m_mode == mode)
        return;
    m_mode = mode;
    emit modeChanged();
    update();
}

void PiecePreviewView::paint(QPainter *painter)
{
    if (!painter || !m_engine)
        return;
    QPainter &p = *painter;
    const QRectF bounds = boundingRect();
    if (bounds.width() < 20.0 || bounds.height() < 20.0)
        return;
    const tetris::TetrisCore &core = m_engine->core();

    if (m_mode == 0) {
        const qreal slotHeight = bounds.height() / 3.0;
        for (int i = 0; i < 3; ++i) {
            const QRectF slot(1.0, i * slotHeight + 2.0,
                              bounds.width() - 2.0, slotHeight - 4.0);
            p.setPen(QPen(QColor(255, 255, 255, i == 0 ? 32 : 14), 1.0));
            p.setBrush(QColor(255, 255, 255, i == 0 ? 10 : 4));
            p.drawRoundedRect(slot, 10.0, 10.0);
            const int type = core.upcoming(i);
            if (type < 0)
                continue;
            if (i == 0) {
                const qreal cell = std::min(18.5, (slotHeight - 10.0) * 0.42);
                drawPreviewPiece(p, slot, type, cell, 1.0, true);
            } else {
                const qreal cell = std::min(14.5, (slotHeight - 10.0) * 0.38);
                drawPreviewPiece(p, slot, type, cell, 0.72, false);
            }
        }
        return;
    }

    const QRectF slot = bounds.adjusted(1.0, 1.0, -1.0, -1.0);
    p.setBrush(QColor(255, 255, 255, 5));
    p.setPen(QPen(QColor(255, 255, 255, 19), 1.0));
    p.drawRoundedRect(slot, 10.0, 10.0);

    const int held = core.holdType();
    if (held < 0) {
        p.setBrush(Qt::NoBrush);
        QPen dashed(QColor(255, 255, 255, 30), 1.0, Qt::DashLine);
        p.setPen(dashed);
        p.drawRoundedRect(slot.adjusted(4.0, 4.0, -4.0, -4.0), 9.0, 9.0);
        QFont font(QStringLiteral("Microsoft YaHei UI"));
        font.setPixelSize(12);
        p.setFont(font);
        p.setPen(QColor(255, 255, 255, 78));
        p.drawText(slot, Qt::AlignCenter, QStringLiteral("按 C 暂存"));
        return;
    }

    const qreal cell = std::min(21.0, bounds.height() * 0.30);
    drawPreviewPiece(p, slot, held, cell,
                     core.holdUsed() ? 0.46 : 0.96, !core.holdUsed());
}

// ---------------------------------------------------------------------------
// BackdropView
// ---------------------------------------------------------------------------

BackdropView::BackdropView(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    setOpaquePainting(true);
}

void BackdropView::paint(QPainter *painter)
{
    if (!painter)
        return;
    QPainter &p = *painter;
    const QRectF bounds = boundingRect();
    const qreal w = bounds.width();
    const qreal h = bounds.height();
    if (w < 10.0 || h < 10.0)
        return;

    QLinearGradient base(0.0, 0.0, w, h);
    base.setColorAt(0.0, QColor(QStringLiteral("#070A17")));
    base.setColorAt(0.42, QColor(QStringLiteral("#0C1227")));
    base.setColorAt(0.78, QColor(QStringLiteral("#080D1D")));
    base.setColorAt(1.0, QColor(QStringLiteral("#050812")));
    p.fillRect(bounds, base);

    drawRadialGlow(p, QPointF(w * 0.80, h * 0.02), h * 0.82,
                   QColor(102, 79, 244), 70);
    drawRadialGlow(p, QPointF(w * 0.05, h * 0.92), w * 0.52,
                   QColor(30, 184, 205), 42);
    drawRadialGlow(p, QPointF(w * 0.50, h * 0.45), w * 0.58,
                   QColor(47, 69, 150), 34);

    // Fine blueprint grid.
    p.setPen(QPen(QColor(255, 255, 255, 5), 1.0));
    for (qreal x = 36.0; x < w; x += 72.0)
        p.drawLine(QPointF(x, 0.0), QPointF(x, h));
    for (qreal y = 36.0; y < h; y += 72.0)
        p.drawLine(QPointF(0.0, y), QPointF(w, y));

    // Dotted stars, deterministic so repaint draws the same sky.
    uint32_t seed = 0x9E3779B9u;
    for (int i = 0; i < 64; ++i) {
        seed = seed * 1664525u + 1013904223u;
        const qreal x = ((seed >> 8) & 0xFFFF) / 65535.0 * w;
        seed = seed * 1664525u + 1013904223u;
        const qreal y = ((seed >> 8) & 0xFFFF) / 65535.0 * h;
        seed = seed * 1664525u + 1013904223u;
        const qreal size = 1.0 + ((seed >> 16) & 3) * 0.45;
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 13 + static_cast<int>((seed >> 5) & 15)));
        p.drawEllipse(QPointF(x, y), size, size);
    }

    // Large concentric arcs give the canvas depth without any animation.
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(155, 134, 255, 22), 1.0));
    p.drawEllipse(QPointF(w * 0.83, h * 0.13), h * 0.36, h * 0.36);
    p.setPen(QPen(QColor(155, 134, 255, 14), 1.0));
    p.drawEllipse(QPointF(w * 0.83, h * 0.13), h * 0.27, h * 0.27);
    p.setPen(QPen(QColor(84, 229, 245, 15), 1.0));
    p.drawEllipse(QPointF(w * 0.02, h * 0.86), h * 0.30, h * 0.30);

    // Floating, outlined tetrominoes echo the playfield palette.
    drawFloatingPiece(p, w * 0.060, h * 0.70, 34.0, 2, 1, -14.0, 22, 55);
    drawFloatingPiece(p, w * 0.955, h * 0.15, 28.0, 0, 1, 16.0, 18, 46);
    drawFloatingPiece(p, w * 0.895, h * 0.88, 24.0, 4, 0, -19.0, 17, 42);
    drawFloatingPiece(p, w * 0.015, h * 0.275, 21.0, 1, 0, 11.0, 12, 34);
    drawFloatingPiece(p, w * 0.71, h * 0.975, 18.0, 3, 0, 8.0, 13, 32);

    QLinearGradient bottomFade(0.0, h * 0.65, 0.0, h);
    bottomFade.setColorAt(0.0, QColor(0, 0, 0, 0));
    bottomFade.setColorAt(1.0, QColor(0, 0, 0, 74));
    p.fillRect(bounds, bottomFade);
    QLinearGradient topFade(0.0, 0.0, 0.0, h * 0.22);
    topFade.setColorAt(0.0, QColor(0, 0, 0, 42));
    topFade.setColorAt(1.0, QColor(0, 0, 0, 0));
    p.fillRect(bounds, topFade);
}
