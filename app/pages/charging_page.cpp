#include "charging_page.h"
#include "../widgets/ui_helpers.h"

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QScrollArea>
#include <QVBoxLayout>

namespace {

// Custom anti-aliased radial battery gauge (displays static percentage cleanly)
class BatteryGaugeWidget : public QWidget {
public:
    BatteryGaugeWidget(int percent, const QColor &accent, QWidget *parent = nullptr)
        : QWidget(parent), m_percent(qBound(0, percent, 100)), m_accent(accent) {
        setFixedSize(116, 116);
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const qreal penWidth = 9.0;
        const QRectF arcRect(penWidth + 4, penWidth + 4,
                             width() - 2 * (penWidth + 4),
                             height() - 2 * (penWidth + 4));

        // Subtle inner backdrop circle
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(15, 25, 43, 180));
        p.drawEllipse(arcRect.adjusted(6, 6, -6, -6));

        // Background track ring
        QPen trackPen(QColor("#1E2E46"), penWidth, Qt::SolidLine, Qt::RoundCap);
        p.setPen(trackPen);
        p.setBrush(Qt::NoBrush);
        p.drawArc(arcRect, 0, 360 * 16);

        // Soft outer halo on value arc
        const int startAngle = 90 * 16;
        const int spanAngle = -static_cast<int>((m_percent / 100.0) * 360.0 * 16);
        QColor glow = m_accent;
        glow.setAlpha(45);
        QPen glowPen(glow, penWidth + 5.0, Qt::SolidLine, Qt::RoundCap);
        p.setPen(glowPen);
        p.drawArc(arcRect, startAngle, spanAngle);

        // Active value arc
        QPen valPen(m_accent, penWidth, Qt::SolidLine, Qt::RoundCap);
        p.setPen(valPen);
        p.drawArc(arcRect, startAngle, spanAngle);

        // Percentage text
        p.setPen(QColor("#F8FAFC"));
        QFont fNum = p.font();
        fNum.setPointSize(20);
        fNum.setBold(true);
        p.setFont(fNum);
        p.drawText(QRectF(0, height() / 2.0 - 20, width(), 28),
                   Qt::AlignCenter, QString::number(m_percent) + "%");

        // Sub-caption
        p.setPen(QColor("#64748B"));
        QFont fSub = p.font();
        fSub.setPointSize(7);
        fSub.setBold(true);
        fSub.setLetterSpacing(QFont::AbsoluteSpacing, 1.1);
        p.setFont(fSub);
        p.drawText(QRectF(0, height() / 2.0 + 10, width(), 14),
                   Qt::AlignCenter, "LEVEL");
    }

private:
    int m_percent;
    QColor m_accent;
};

// Crisp segmented battery level bar (10 cells)
class SegmentedBatteryBar : public QWidget {
public:
    SegmentedBatteryBar(int percent, const QColor &accent, QWidget *parent = nullptr)
        : QWidget(parent), m_percent(qBound(0, percent, 100)), m_accent(accent) {
        setFixedHeight(10);
        setMinimumWidth(140);
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        const int segments = 10;
        const int gap = 4;
        const qreal segW = (width() - gap * (segments - 1)) / static_cast<qreal>(segments);
        const int filled = (m_percent + 5) / 10;

        for (int i = 0; i < segments; i++) {
            QRectF r(i * (segW + gap), 0, segW, height());
            p.setPen(Qt::NoPen);
            if (i < filled) {
                p.setBrush(m_accent);
            } else {
                p.setBrush(QColor("#1A2840"));
            }
            p.drawRoundedRect(r, 3, 3);
        }
    }

private:
    int m_percent;
    QColor m_accent;
};

// Vector icon badge for charging bays (lightning bolt in rounded square)
class BayIconWidget : public QWidget {
public:
    BayIconWidget(const QColor &accent, const QColor &bgTint, QWidget *parent = nullptr)
        : QWidget(parent), m_accent(accent), m_bgTint(bgTint) {
        setFixedSize(46, 46);
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        QColor border = m_accent;
        border.setAlpha(95);
        p.setPen(QPen(border, 1.4));
        p.setBrush(m_bgTint);
        p.drawRoundedRect(QRectF(1, 1, width() - 2, height() - 2), 11, 11);

        // Minimal lightning bolt vector
        QPainterPath bolt;
        const qreal cx = width() / 2.0;
        const qreal cy = height() / 2.0;
        bolt.moveTo(cx + 2.5, cy - 11.5);
        bolt.lineTo(cx - 7.5, cy + 1.5);
        bolt.lineTo(cx - 0.5, cy + 1.5);
        bolt.lineTo(cx - 2.5, cy + 11.5);
        bolt.lineTo(cx + 7.5, cy - 1.5);
        bolt.lineTo(cx + 0.5, cy - 1.5);
        bolt.closeSubpath();

        p.setPen(Qt::NoPen);
        p.setBrush(m_accent);
        p.drawPath(bolt);
    }

private:
    QColor m_accent;
    QColor m_bgTint;
};

// Small info icon dot for the static reference notice
class InfoIconWidget : public QWidget {
public:
    explicit InfoIconWidget(QWidget *parent = nullptr) : QWidget(parent) {
        setFixedSize(22, 22);
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(QPen(QColor("#D97706"), 1.6));
        p.setBrush(QColor(217, 119, 6, 30));
        p.drawEllipse(QRectF(2, 2, 18, 18));

        p.setPen(QColor("#FCD34D"));
        QFont f = p.font();
        f.setPointSize(9);
        f.setBold(true);
        p.setFont(f);
        p.drawText(rect(), Qt::AlignCenter, "i");
    }
};

// Status pill with crisp leading dot
QFrame *createDotStatusPill(const QString &text, const QString &dotHex,
                            const QString &bgHex, const QString &fgHex,
                            const QString &borderHex, QWidget *parent) {
    QFrame *pill = new QFrame(parent);
    pill->setStyleSheet(QString(
        "QFrame { background-color: %1; border: 1px solid %2; border-radius: 12px; }")
        .arg(bgHex, borderHex));
    QHBoxLayout *l = new QHBoxLayout(pill);
    l->setContentsMargins(10, 4, 12, 4);
    l->setSpacing(6);

    QLabel *dot = new QLabel(pill);
    dot->setFixedSize(7, 7);
    dot->setStyleSheet(QString("background-color: %1; border-radius: 3px; border: none;").arg(dotHex));

    QLabel *lbl = new QLabel(text, pill);
    lbl->setStyleSheet(QString(
        "color: %1; font-size: 11px; font-weight: 700; background: transparent; border: none;")
        .arg(fgHex));

    l->addWidget(dot);
    l->addWidget(lbl);
    return pill;
}

QFrame *createMetaCell(const QString &key, const QString &val,
                       const QString &valColor, QWidget *parent) {
    QFrame *cell = new QFrame(parent);
    cell->setStyleSheet(
        "QFrame { background-color: #0E1728; border: 1px solid #1E2E46; border-radius: 8px; }");
    QVBoxLayout *l = new QVBoxLayout(cell);
    l->setContentsMargins(11, 8, 11, 8);
    l->setSpacing(2);

    QLabel *k = new QLabel(key.toUpper(), cell);
    k->setStyleSheet(
        "color: #64748B; font-size: 9px; font-weight: 700; letter-spacing: 0.7px; background: transparent; border: none;");
    QLabel *v = new QLabel(val, cell);
    v->setStyleSheet(QString(
        "color: %1; font-size: 12px; font-weight: 600; background: transparent; border: none;")
        .arg(valColor));

    l->addWidget(k);
    l->addWidget(v);
    return cell;
}

} // namespace

ChargingPage::ChargingPage(QWidget *parent) : QWidget(parent) {
    setObjectName("pageRoot");

    QVBoxLayout *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    QScrollArea *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    QWidget *content = new QWidget(scroll);
    content->setObjectName("pageRoot");
    QVBoxLayout *root = new QVBoxLayout(content);
    root->setContentsMargins(24, 20, 24, 24);
    root->setSpacing(18);

    // ===== Header =====
    QHBoxLayout *header = new QHBoxLayout();
    QVBoxLayout *titleCol = new QVBoxLayout();
    titleCol->setSpacing(3);
    titleCol->addWidget(UiHelpers::createPageTitle("Battery & Charging Bays", content));
    titleCol->addWidget(UiHelpers::createPageSubtitle(
        "Module 3 (249591) — Power reserve levels and docking bay allocation overview.", content));
    header->addLayout(titleCol);
    header->addStretch();
    header->addWidget(createDotStatusPill("Static Reference Data", "#FBBF24", "#221B0F", "#FCD34D", "#78350F", content));
    root->addLayout(header);

    // ===== Slim Static Notice Banner =====
    QFrame *notice = new QFrame(content);
    notice->setStyleSheet(
        "QFrame { background-color: #141923; border: 1px solid #2A3342; "
        "border-left: 3px solid #D97706; border-radius: 8px; }");
    QHBoxLayout *nl = new QHBoxLayout(notice);
    nl->setContentsMargins(14, 10, 14, 10);
    nl->setSpacing(10);
    nl->addWidget(new InfoIconWidget(notice), 0, Qt::AlignVCenter);
    QLabel *noticeText = new QLabel(
        "<b style='color:#FCD34D;'>Static Reference Values:</b> "
        "<span style='color:#94A3B8;'>Readings and bay states below reflect the static labels defined in "
        "<code style='color:#CBD5E1;'>module3-249591/gui/WarehouseGUI/mainwindow.cpp</code>. "
        "No live battery telemetry or charging daemon IPC is currently connected.</span>",
        notice);
    noticeText->setWordWrap(true);
    noticeText->setTextFormat(Qt::RichText);
    noticeText->setStyleSheet("font-size: 11.5px; background: transparent; border: none;");
    nl->addWidget(noticeText, 1);
    root->addWidget(notice);

    // ===== Summary KPI Row =====
    QHBoxLayout *kpiRow = new QHBoxLayout();
    kpiRow->setSpacing(14);
    auto kpiAvg = UiHelpers::createKpiCard("AVG. BATTERY (STATIC)", "72.5%", "Across Robot 101 & 102", "#34D399", content);
    auto kpiUnits = UiHelpers::createKpiCard("MONITORED UNITS", "2", "Static Module 3 labels", "#38BDF8", content);
    auto kpiBays = UiHelpers::createKpiCard("AVAILABLE BAYS", "1 / 2", "Bay 1 Free  •  Bay 2 Occupied", "#FBBF24", content);
    kpiRow->addWidget(kpiAvg.frame, 1);
    kpiRow->addWidget(kpiUnits.frame, 1);
    kpiRow->addWidget(kpiBays.frame, 1);
    root->addLayout(kpiRow);

    // ===== Robot Battery Status Cards =====
    root->addWidget(UiHelpers::createSectionLabel("Robot Battery Status", content));

    QHBoxLayout *batRow = new QHBoxLayout();
    batRow->setSpacing(16);

    auto makeBatteryCard = [&](const QString &robotName, const QString &unitRole,
                               int percent, const QString &accentHex,
                               const QString &healthLabel, const QString &healthBg,
                               const QString &healthFg, const QString &healthBorder) {
        QFrame *card = UiHelpers::createCard("card", content);
        card->setStyleSheet(QString(
            "QFrame#card { background-color: #121D31; border: 1px solid #22334D; "
            "border-top: 2px solid %1; border-radius: 12px; }").arg(accentHex));

        QVBoxLayout *cl = new QVBoxLayout(card);
        cl->setContentsMargins(20, 18, 20, 18);
        cl->setSpacing(14);

        // Card header row
        QHBoxLayout *hdr = new QHBoxLayout();
        QVBoxLayout *nameCol = new QVBoxLayout();
        nameCol->setSpacing(2);
        QLabel *lblName = new QLabel(robotName, card);
        lblName->setStyleSheet("color: #F8FAFC; font-size: 17px; font-weight: 700;");
        QLabel *lblRole = new QLabel(unitRole, card);
        lblRole->setStyleSheet("color: #64748B; font-size: 11px;");
        nameCol->addWidget(lblName);
        nameCol->addWidget(lblRole);

        hdr->addLayout(nameCol);
        hdr->addStretch();
        hdr->addWidget(createDotStatusPill(healthLabel, accentHex, healthBg, healthFg, healthBorder, card));
        cl->addLayout(hdr);

        // Main visual: radial gauge + structured specs
        QHBoxLayout *body = new QHBoxLayout();
        body->setSpacing(20);

        auto *gauge = new BatteryGaugeWidget(percent, QColor(accentHex), card);
        body->addWidget(gauge, 0, Qt::AlignVCenter);

        QVBoxLayout *right = new QVBoxLayout();
        right->setSpacing(10);

        QHBoxLayout *barLabelRow = new QHBoxLayout();
        QLabel *barTitle = new QLabel("CHARGE CAPACITY", card);
        barTitle->setStyleSheet("color: #64748B; font-size: 10px; font-weight: 700; letter-spacing: 0.8px;");
        QLabel *barVal = new QLabel(QString("%1 / 100%").arg(percent), card);
        barVal->setStyleSheet(QString("color: %1; font-size: 11px; font-weight: 700;").arg(accentHex));
        barLabelRow->addWidget(barTitle);
        barLabelRow->addStretch();
        barLabelRow->addWidget(barVal);

        right->addLayout(barLabelRow);
        right->addWidget(new SegmentedBatteryBar(percent, QColor(accentHex), card));

        QGridLayout *meta = new QGridLayout();
        meta->setHorizontalSpacing(8);
        meta->setVerticalSpacing(8);
        meta->addWidget(createMetaCell("Data Mode", "Static Label", "#CBD5E1", card), 0, 0);
        meta->addWidget(createMetaCell("Live Stream", "Not Connected", "#94A3B8", card), 0, 1);
        right->addLayout(meta);

        body->addLayout(right, 1);
        cl->addLayout(body);

        // Subtle footer source line
        cl->addWidget(UiHelpers::createDivider(false, card));
        QHBoxLayout *foot = new QHBoxLayout();
        QLabel *src = new QLabel("Source: module3-249591/gui/WarehouseGUI/mainwindow.cpp", card);
        src->setStyleSheet("color: #52637A; font-size: 10.5px;");
        QLabel *tag = new QLabel("READ-ONLY", card);
        tag->setStyleSheet("color: #52637A; font-size: 9.5px; font-weight: 700; letter-spacing: 0.8px;");
        foot->addWidget(src);
        foot->addStretch();
        foot->addWidget(tag);
        cl->addLayout(foot);

        return card;
    };

    batRow->addWidget(makeBatteryCard(
        "Robot 101", "Warehouse Unit  •  Reference Reading",
        80, "#10B981", "Healthy", "#064E3B", "#6EE7B7", "#059669"), 1);

    batRow->addWidget(makeBatteryCard(
        "Robot 102", "Warehouse Unit  •  Reference Reading",
        65, "#38BDF8", "Moderate", "#0C4A6E", "#7DD3FC", "#0284C7"), 1);

    root->addLayout(batRow);

    // ===== Charging Bay Cards =====
    root->addWidget(UiHelpers::createSectionLabel("Charging Bay Allocation", content));

    QHBoxLayout *bayRow = new QHBoxLayout();
    bayRow->setSpacing(16);

    auto makeBayCard = [&](const QString &bayTitle, const QString &bayId,
                           const QString &statusText, bool available,
                           const QString &detailText) {
        const QString accentHex = available ? "#10B981" : "#F59E0B";
        const QString bgHex     = available ? "#064E3B" : "#451A03";
        const QString fgHex     = available ? "#6EE7B7" : "#FCD34D";
        const QString borderHex = available ? "#059669" : "#D97706";
        const QColor iconTint   = available ? QColor(16, 185, 129, 28) : QColor(245, 158, 11, 28);

        QFrame *card = UiHelpers::createCard("card", content);
        card->setStyleSheet(QString(
            "QFrame#card { background-color: #121D31; border: 1px solid #22334D; "
            "border-left: 3px solid %1; border-radius: 12px; }").arg(accentHex));

        QVBoxLayout *cl = new QVBoxLayout(card);
        cl->setContentsMargins(20, 18, 20, 18);
        cl->setSpacing(14);

        // Header with icon + title + clear status pill
        QHBoxLayout *top = new QHBoxLayout();
        top->setSpacing(14);
        top->addWidget(new BayIconWidget(QColor(accentHex), iconTint, card), 0, Qt::AlignVCenter);

        QVBoxLayout *info = new QVBoxLayout();
        info->setSpacing(2);
        QLabel *t = new QLabel(bayTitle, card);
        t->setStyleSheet("color: #F8FAFC; font-size: 17px; font-weight: 700;");
        QLabel *sub = new QLabel(bayId, card);
        sub->setStyleSheet("color: #64748B; font-size: 11px;");
        info->addWidget(t);
        info->addWidget(sub);

        top->addLayout(info);
        top->addStretch();
        top->addWidget(createDotStatusPill(statusText, accentHex, bgHex, fgHex, borderHex, card), 0, Qt::AlignVCenter);
        cl->addLayout(top);

        // Clear descriptive line
        QLabel *desc = new QLabel(detailText, card);
        desc->setWordWrap(true);
        desc->setStyleSheet("color: #94A3B8; font-size: 12px;");
        cl->addWidget(desc);

        // Metadata grid
        QGridLayout *meta = new QGridLayout();
        meta->setHorizontalSpacing(8);
        meta->setVerticalSpacing(8);
        meta->addWidget(createMetaCell("Bay Status", statusText, fgHex, card), 0, 0);
        meta->addWidget(createMetaCell("Session Control", "Unsupported", "#94A3B8", card), 0, 1);
        meta->addWidget(createMetaCell("Data Source", "Static Label", "#CBD5E1", card), 1, 0);
        meta->addWidget(createMetaCell("Backend IPC", "Not Connected", "#94A3B8", card), 1, 1);
        cl->addLayout(meta);

        return card;
    };

    bayRow->addWidget(makeBayCard(
        "Bay 1", "Charging Station  •  DOCK-01", "Available", true,
        "Reported as available in the static Module 3 GUI definition. No live docking or charge-start command is exposed by the backend."), 1);

    bayRow->addWidget(makeBayCard(
        "Bay 2", "Charging Station  •  DOCK-02", "Occupied", false,
        "Reported as occupied in the static Module 3 GUI definition. Assigned robot identity and live charge rate are not exposed by the backend."), 1);

    root->addLayout(bayRow);

    // ===== Preserved Backend Sources Card =====
    QFrame *refCard = UiHelpers::createCard("card", content);
    QVBoxLayout *rl = new QVBoxLayout(refCard);
    rl->setContentsMargins(18, 14, 18, 14);
    rl->setSpacing(6);

    QHBoxLayout *refHdr = new QHBoxLayout();
    refHdr->addWidget(UiHelpers::createSectionLabel("Preserved Module 3 Backend Sources", refCard));
    refHdr->addStretch();
    refHdr->addWidget(UiHelpers::createBadge("CLI Only", "#1E293B", "#94A3B8", "#334155", refCard));
    rl->addLayout(refHdr);

    QLabel *refText = new QLabel(
        "Existing backend sources in <b>module3-249591/src/</b> "
        "(<code>charge_manager.cpp</code>, <code>charger.cpp</code>, <code>charging_timer.cpp</code>, "
        "<code>allocation.cpp</code>, <code>ipc.cpp</code>, <code>sync.cpp</code>, "
        "<code>signals.cpp</code>, <code>threads.cpp</code>) are preserved unmodified. "
        "No fake controls or simulated live updates are attached.",
        refCard);
    refText->setWordWrap(true);
    refText->setTextFormat(Qt::RichText);
    refText->setStyleSheet("color: #94A3B8; font-size: 11.5px; line-height: 1.4;");
    rl->addWidget(refText);
    root->addWidget(refCard);

    root->addStretch(1);
    scroll->setWidget(content);
    outer->addWidget(scroll);
}
