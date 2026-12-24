#include "warehouse_map_widget.h"

#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>

// Exact obstacle layout matching module2-249580/src/route_planner.cpp
static const int kGrid[10][10] = {
    {0,0,0,0,0,0,0,0,0,0},
    {0,1,1,0,0,0,1,1,0,0},
    {0,0,0,0,1,0,0,0,0,0},
    {1,1,0,0,1,0,1,1,1,0},
    {0,0,0,0,0,0,0,0,0,0},
    {0,1,1,1,0,1,1,0,1,0},
    {0,0,0,0,0,0,0,0,0,0},
    {0,1,1,0,1,1,0,1,1,0},
    {0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,1,0,0,0,0,0}
};

WarehouseMapWidget::WarehouseMapWidget(QWidget *parent)
    : QWidget(parent) {
    m_route.append(QPoint(0, 0));
    setMinimumSize(460, 400);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void WarehouseMapWidget::setRouteData(const QVector<QPoint> &route, int robot1Step,
                                      int robot2Step, bool routeLoaded) {
    m_route = route.isEmpty() ? QVector<QPoint>{QPoint(0, 0)} : route;
    m_robot1Step = qBound(0, robot1Step, m_route.size() - 1);
    m_robot2Step = qBound(0, robot2Step, m_route.size() - 1);
    m_routeLoaded = routeLoaded;
    update();
}

void WarehouseMapWidget::setZoneStopped(bool zone1Stopped, bool zone2Stopped) {
    m_zone1Stopped = zone1Stopped;
    m_zone2Stopped = zone2Stopped;
    update();
}

void WarehouseMapWidget::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    p.fillRect(rect(), QColor("#0B1322"));

    const int cols = 10;
    const int rows = 10;
    const int topPad = 42;
    const int bottomPad = 42;
    const int sidePad = 48;

    int cellH = qMin((height() - topPad - bottomPad) / rows, 62);
    int cellW = qMin((width() - sidePad * 2) / cols, cellH * 13 / 10);
    cellH = qMax(26, cellH);
    cellW = qMax(28, cellW);

    const int gridW = cellW * cols;
    const int gridH = cellH * rows;
    const int startX = (width() - gridW) / 2;
    const int startY = (height() - gridH) / 2;

    // Subtle zone background bands (Top = Zone 1, Bottom = Zone 2 visual reference)
    QRect zone1Band(startX - 4, startY - 4, gridW + 8, gridH / 2 + 2);
    QRect zone2Band(startX - 4, startY + gridH / 2 + 2, gridW + 8, gridH / 2 + 2);
    p.setPen(QPen(m_zone1Stopped ? QColor("#7F1D1D") : QColor("#1D334D"), 1, Qt::DashLine));
    p.setBrush(m_zone1Stopped ? QColor(239, 68, 68, 16) : QColor(14, 165, 233, 8));
    p.drawRoundedRect(zone1Band, 8, 8);

    p.setPen(QPen(m_zone2Stopped ? QColor("#7F1D1D") : QColor("#1D334D"), 1, Qt::DashLine));
    p.setBrush(m_zone2Stopped ? QColor(239, 68, 68, 16) : QColor(16, 185, 129, 8));
    p.drawRoundedRect(zone2Band, 8, 8);

    // Axis labels
    p.setFont(QFont("DejaVu Sans", 8, QFont::Bold));
    p.setPen(QColor("#64748B"));
    for (int c = 0; c < cols; c++) {
        p.drawText(startX + c * cellW, startY - 22, cellW, 16, Qt::AlignCenter, QString::number(c));
    }
    for (int r = 0; r < rows; r++) {
        p.drawText(startX - 28, startY + r * cellH, 20, cellH, Qt::AlignCenter, QString::number(r));
    }

    // Draw grid cells and storage racks
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            QRect box(startX + c * cellW + 2, startY + r * cellH + 2, cellW - 4, cellH - 4);
            if (kGrid[r][c] == 1) {
                p.setPen(QPen(QColor("#334155"), 1));
                p.setBrush(QColor("#1E293B"));
                p.drawRoundedRect(box, 5, 5);
                // Diagonal rack hatch accent
                p.setPen(QPen(QColor("#3B4F6B"), 1));
                p.drawLine(box.left() + 5, box.bottom() - 5, box.right() - 5, box.top() + 5);
            } else {
                p.setPen(QPen(QColor("#192940"), 1));
                p.setBrush(QColor("#111D30"));
                p.drawRoundedRect(box, 5, 5);
            }
        }
    }

    auto cellCenter = [&](const QPoint &pt) {
        return QPointF(startX + pt.x() * cellW + cellW / 2.0,
                       startY + pt.y() * cellH + cellH / 2.0);
    };

    // Planned route path
    if (m_routeLoaded && m_route.size() > 1) {
        QPainterPath planned;
        planned.moveTo(cellCenter(m_route[0]));
        for (int i = 1; i < m_route.size(); i++) {
            planned.lineTo(cellCenter(m_route[i]));
        }
        p.setPen(QPen(QColor(56, 189, 248, 70), 6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(planned);
        p.setPen(QPen(QColor("#38BDF8"), 2, Qt::DashLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(planned);

        // Completed path for Robot 1
        if (m_robot1Step > 0) {
            QPainterPath done;
            done.moveTo(cellCenter(m_route[0]));
            for (int i = 1; i <= m_robot1Step; i++) {
                done.lineTo(cellCenter(m_route[i]));
            }
            p.setPen(QPen(QColor("#10B981"), 3.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPath(done);
        }

        // Start & Goal markers
        auto drawPin = [&](const QPoint &pt, const QColor &col, const QString &tag) {
            QPointF c = cellCenter(pt);
            p.setPen(QPen(col.lighter(130), 2));
            p.setBrush(QColor(col.red(), col.green(), col.blue(), 45));
            p.drawRoundedRect(QRectF(c.x() - cellW * 0.36, c.y() - cellH * 0.36,
                                     cellW * 0.72, cellH * 0.72), 6, 6);
            p.setPen(col.lighter(140));
            p.setFont(QFont("DejaVu Sans", 7, QFont::Bold));
            p.drawText(QRectF(c.x() - 14, c.y() + cellH * 0.14, 28, 12), Qt::AlignCenter, tag);
        };
        drawPin(m_route.first(), QColor("#10B981"), "S");
        drawPin(m_route.last(), QColor("#F59E0B"), "G");
    }

    // Robots
    auto drawRobot = [&](int step, const QColor &color, const QString &label, qreal xOffset) {
        QPointF center = cellCenter(m_route[qBound(0, step, m_route.size() - 1)]);
        center.setX(center.x() + xOffset);
        const qreal radius = qMax<qreal>(9.0, cellH * 0.22);

        p.setPen(Qt::NoPen);
        p.setBrush(QColor(color.red(), color.green(), color.blue(), 55));
        p.drawEllipse(center, radius + 4, radius + 4);

        p.setPen(QPen(QColor("#F8FAFC"), 1.8));
        p.setBrush(color);
        p.drawEllipse(center, radius, radius);

        p.setPen(QColor("#FFFFFF"));
        p.setFont(QFont("DejaVu Sans", 8, QFont::Bold));
        p.drawText(QRectF(center.x() - radius, center.y() - radius, radius * 2, radius * 2),
                   Qt::AlignCenter, label);
    };

    const qreal offset = (m_robot1Step == m_robot2Step) ? cellW * 0.15 : 0.0;
    drawRobot(m_robot1Step, QColor("#10B981"), "R1", -offset);
    drawRobot(m_robot2Step, QColor("#0EA5E9"), "R2", offset);

    // Legend footer
    p.setFont(QFont("DejaVu Sans", 8));
    int lx = 16;
    const int ly = height() - 16;
    auto legendItem = [&](const QColor &c, const QString &label) {
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawEllipse(lx, ly - 8, 9, 9);
        p.setPen(QColor("#94A3B8"));
        p.drawText(lx + 14, ly, label);
        lx += 14 + p.fontMetrics().horizontalAdvance(label) + 18;
    };
    legendItem(QColor("#10B981"), "Robot 1");
    legendItem(QColor("#0EA5E9"), "Robot 2");
    legendItem(QColor("#38BDF8"), "Planned Path");
    legendItem(QColor("#3B4F6B"), "Storage Rack");

    p.setPen(QColor("#64748B"));
    p.drawText(width() - 180, ly, 165, 14, Qt::AlignRight, "10 x 10 GRID (0-INDEXED)");
}
