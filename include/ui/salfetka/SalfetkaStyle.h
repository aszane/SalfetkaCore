#pragma once
// SalfetkaCore look: sidebar, header card and "glass" style sheet. Appearance only.
#include <QBoxLayout>
#include <QPainter>
#include <QPainterPath>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QTabWidget>
#include <QTimer>
#include <cmath>
#include <vector>
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi")
#endif
#include <QCheckBox>
#include <QFrame>
#include <QLabel>
#include <QMainWindow>
#include <QToolButton>

namespace Salfetka {

// Animated backdrop: aurora, snow, frosted panels, glow and switches. Painting only.
class Glass : public QObject {
public:
    bool dark = true;
    Glass(QMainWindow *w, QWidget *start) : QObject(w), win(w), orb(start) {
        for (int i = 0; i < 130; ++i) {
            auto *r = QRandomGenerator::global();
            flakes.push_back({r->generateDouble(), r->generateDouble(), 0.8 + r->generateDouble() * 2.6, r->generateDouble() * 6.28});
        }
        auto *t = new QTimer(this);
        connect(t, &QTimer::timeout, this, [this] {
            if (!win->isActiveWindow() || win->isMinimized()) return; // no idle CPU use
            time += 0.05;
            win->centralWidget()->update();
        });
        t->start(50);
        win->centralWidget()->installEventFilter(this);
    }
    bool eventFilter(QObject *o, QEvent *e) override {
        if (e->type() != QEvent::Paint) return false;
        if (auto *box = qobject_cast<QCheckBox *>(o)) { paintSwitch(box); return true; }
        paintBackdrop(static_cast<QWidget *>(o));
        return true;
    }

private:
    struct Flake { double x, y, r, phase; };
    QMainWindow *win;
    QWidget *orb;
    std::vector<Flake> flakes;
    double time = 0;

    void scene(QPainter &p, const QSizeF &s) {
        p.fillRect(QRectF({}, s), QColor(dark ? "#070b18" : "#e9eefc"));
        const auto blob = [&](double x, double y, double r, const char *color, double phase) {
            const QPointF c(s.width() * (x + 0.06 * std::sin(time * 0.25 + phase)), s.height() * (y + 0.07 * std::cos(time * 0.2 + phase)));
            QRadialGradient g(c, s.width() * r);
            QColor col(color);
            col.setAlpha(dark ? 165 : 190);
            g.setColorAt(0, col);
            col.setAlpha(0);
            g.setColorAt(1, col);
            p.fillRect(QRectF({}, s), g);
        };
        blob(0.85, 0.05, 0.55, dark ? "#0a84ff" : "#7fd4ff", 0);
        blob(0.10, 0.90, 0.55, dark ? "#7b3ff2" : "#ffb3d9", 2);
        blob(0.60, 0.75, 0.40, dark ? "#00b7a8" : "#b9a8ff", 4);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, dark ? 170 : 235));
        for (const auto &f : flakes) {
            const double y = std::fmod(f.y * s.height() + time * f.r * 11, s.height());
            const double x = f.x * s.width() + 14 * std::sin(time * 0.7 + f.phase);
            p.drawEllipse(QPointF(x, y), f.r, f.r);
        }
    }
    void paintBackdrop(QWidget *c) {
        QPainter p(c);
        p.setRenderHint(QPainter::Antialiasing);
        scene(p, c->size());
        QImage frost(c->width() / 9 + 1, c->height() / 9 + 1, QImage::Format_ARGB32_Premultiplied);
        {
            QPainter q(&frost);
            q.scale(1.0 / 9, 1.0 / 9);
            scene(q, c->size());
        }
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        QList<QWidget *> panels = c->findChildren<QWidget *>(QRegularExpression("^sf(Side|Hero)$"));
        for (auto *tabs : c->findChildren<QTabWidget *>()) panels << tabs;
        for (auto *panel : panels) {
            if (!panel->isVisible()) continue;
            const QRectF r = QRectF(QRect(panel->mapTo(c, QPoint()), panel->size())).adjusted(0.5, 0.5, -0.5, -0.5);
            QPainterPath path;
            path.addRoundedRect(r, 24, 24);
            p.save();
            p.setClipPath(path);
            p.drawImage(QRectF(0, 0, frost.width() * 9, frost.height() * 9), frost); // the frost
            p.fillRect(r, dark ? QColor(20, 26, 48, 120) : QColor(255, 255, 255, 130));
            QLinearGradient shine(r.topLeft(), r.bottomRight());
            shine.setColorAt(0, QColor(255, 255, 255, dark ? 38 : 120));
            shine.setColorAt(0.35, QColor(255, 255, 255, 0));
            p.fillRect(r, shine);
            p.restore();
            QLinearGradient rim(r.topLeft(), r.bottomRight());
            rim.setColorAt(0, QColor(255, 255, 255, dark ? 130 : 255));
            rim.setColorAt(0.5, QColor(255, 255, 255, dark ? 18 : 90));
            rim.setColorAt(1, QColor(255, 255, 255, dark ? 70 : 200));
            p.setPen(QPen(rim, 1.2));
            p.setBrush(Qt::NoBrush);
            p.drawPath(path);
        }
        // breathing halo in the start button's state colour
        QColor glow = orb->property("ringColor").value<QColor>();
        if (!glow.isValid()) glow = QColor("#2aa8ff");
        const QPointF mid = orb->mapTo(c, orb->rect().center());
        const double radius = orb->width() * (0.85 + 0.07 * std::sin(time * 1.6));
        QRadialGradient halo(mid, radius);
        glow.setAlpha(150);
        halo.setColorAt(0.45, glow);
        glow.setAlpha(0);
        halo.setColorAt(1, glow);
        p.setPen(Qt::NoPen);
        p.setBrush(halo);
        p.drawEllipse(mid, radius, radius);
    }
    void paintSwitch(QCheckBox *box) {
        QPainter p(box);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF track(1, (box->height() - 24) / 2.0, 44, 24);
        p.setPen(box->hasFocus() ? QPen(QColor("#7fd4ff"), 2) : QPen(Qt::NoPen));
        p.setBrush(box->isChecked() ? QColor("#0a84ff") : QColor(128, 140, 170, 110));
        p.drawRoundedRect(track, 12, 12);
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::white);
        p.drawEllipse(QRectF(track.x() + (box->isChecked() ? 22 : 2), track.y() + 2, 20, 20));
        p.setPen(dark ? QColor("#f4f7ff") : QColor("#111a2e"));
        p.drawText(box->rect().adjusted(56, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft, box->text());
    }
};

inline void paint(QMainWindow *w, bool dark) {
    if (auto *glass = static_cast<Glass *>(w->property("sfGlass").value<QObject *>())) glass->dark = dark;
    const QString ink = dark ? "#f4f7ff" : "#111a2e";
    const QString soft = dark ? "rgba(255,255,255,22)" : "rgba(255,255,255,150)";
    const QString hover = dark ? "rgba(255,255,255,45)" : "rgba(255,255,255,235)";
    const QString line = dark ? "rgba(255,255,255,45)" : "rgba(255,255,255,240)";
    w->setStyleSheet(QStringLiteral(
        "QMainWindow{background:%5;}"
        "QLabel{color:%1;}"
        "QLabel#sfBrand{font-size:19px;font-weight:800;padding:6px 8px 16px 8px;}"
        "QFrame#sfSide QToolButton{color:%1;background:transparent;border:1px solid transparent;border-radius:15px;padding:0 14px;font-weight:600;}"
        "QFrame#sfSide QToolButton:hover,QFrame#sfSide QToolButton:focus{background:%3;border-color:%4;}"
        "QToolButton::menu-indicator{image:none;}"
        "QTabWidget::pane{background:transparent;border:none;top:0;}"
        "QTabBar{background:transparent;}"
        "QTabBar::tab{color:%1;background:%2;border:1px solid transparent;border-radius:14px;padding:7px 18px;margin:8px 3px 6px 3px;font-weight:600;}"
        "QTabBar::tab:selected{background:%3;border-color:%4;}"
        "QAbstractItemView,QTextBrowser{background:transparent;alternate-background-color:%2;border:none;color:%1;outline:none;}"
        "QHeaderView,QHeaderView::section,QTableCornerButton::section{color:%1;background:transparent;border:none;padding:5px 8px;}"
        "QLineEdit,QComboBox,QSpinBox,QPushButton{color:%1;background:%2;border:1px solid %4;border-radius:12px;padding:5px 12px;}"
        "QPushButton:hover,QLineEdit:focus{background:%3;}"
        "QScrollBar{background:transparent;border:none;width:10px;height:10px;}"
        "QScrollBar::handle{background:rgba(140,160,200,120);border-radius:5px;min-height:30px;min-width:30px;}"
        "QScrollBar::add-line,QScrollBar::sub-line,QScrollBar::add-page,QScrollBar::sub-page{background:none;width:0;height:0;}"
        "QSplitter::handle{background:transparent;height:10px;}")
        .arg(ink, soft, hover, line, dark ? "#070b18" : "#e9eefc"));
#ifdef Q_OS_WIN
    const HWND hwnd = reinterpret_cast<HWND>(w->winId());
    const BOOL darkBar = dark;
    const COLORREF caption = dark ? RGB(7, 11, 24) : RGB(233, 238, 252);
    DwmSetWindowAttribute(hwnd, 20, &darkBar, sizeof(darkBar)); // immersive dark title bar
    DwmSetWindowAttribute(hwnd, 35, &caption, sizeof(caption)); // Windows 11 caption colour
#endif
}

inline void build(QMainWindow *w, QBoxLayout *root, QBoxLayout *oldTop, const QList<QToolButton *> &nav,
                  QWidget *start, QCheckBox *vpn, QCheckBox *proxy, QWidget *dataView) {
    while (auto *item = oldTop->takeAt(0)) delete item; // widgets survive and are re-added below

    auto *side = new QFrame;
    side->setObjectName("sfSide");
    side->setFixedWidth(208);
    auto *sideBox = new QVBoxLayout(side);
    sideBox->setContentsMargins(12, 14, 12, 14);
    auto *brand = new QLabel("SalfetkaCore");
    brand->setObjectName("sfBrand");
    sideBox->addWidget(brand);
    for (auto *b : nav) {
        b->setStyleSheet({});
        b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        b->setIconSize({20, 20});
        b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        b->setFixedHeight(44);
        sideBox->addWidget(b);
    }
    sideBox->addStretch();

    auto *hero = new QFrame;
    hero->setObjectName("sfHero");
    auto *heroBox = new QHBoxLayout(hero);
    heroBox->setContentsMargins(22, 18, 22, 18);
    heroBox->setSpacing(22);
    start->setFixedSize(96, 96);
    heroBox->addWidget(start);
    auto *modes = new QVBoxLayout;
    modes->addStretch();
    modes->addWidget(vpn);
    modes->addWidget(proxy);
    modes->addStretch();
    heroBox->addLayout(modes);
    heroBox->addWidget(dataView, 1);
    hero->setFixedHeight(150);

    auto *body = new QVBoxLayout;
    body->setSpacing(12);
    body->addWidget(hero);
    while (root->count() > 1) { // item 0 is the emptied top bar
        auto *item = root->takeAt(1);
        if (auto *child = item->widget()) {
            body->addWidget(child, child->inherits("QSplitter") ? 1 : 0);
            delete item;
        } else if (auto *layout = item->layout()) {
            body->addLayout(layout);
        } else {
            body->addItem(item);
        }
    }
    auto *columns = new QHBoxLayout;
    columns->setSpacing(12);
    columns->addWidget(side);
    columns->addLayout(body, 1);
    root->addLayout(columns);
    root->setStretch(0, 0);
    root->setStretch(1, 1);
    root->setContentsMargins(12, 8, 12, 12);

    auto *glass = new Glass(w, start);
    vpn->installEventFilter(glass);
    proxy->installEventFilter(glass);
    for (auto *box : {vpn, proxy}) box->setMinimumSize(box->fontMetrics().horizontalAdvance(box->text()) + 70, 30);
    w->setProperty("sfGlass", QVariant::fromValue<QObject *>(glass));
}

} // namespace Salfetka
