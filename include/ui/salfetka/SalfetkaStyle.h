#pragma once
// SalfetkaCore look: sidebar, header card and "glass" style sheet. Appearance only.
#include "include/ui/widget/StartStopButton.hpp"
#include <QApplication>
#include <QBoxLayout>
#include <QCursor>
#include <QDialog>
#include <QMenu>
#include <QPropertyAnimation>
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
inline void paint(QMainWindow *w, bool dark);

class Glass : public QObject {
public:
    bool dark = true;
    friend void paint(QMainWindow *w, bool dark);
    Glass(QMainWindow *w, QWidget *start) : QObject(w), win(w), orb(start) {
        for (int i = 0; i < 130; ++i) {
            auto *r = QRandomGenerator::global();
            flakes.push_back({r->generateDouble(), r->generateDouble(), 0.8 + r->generateDouble() * 2.6, r->generateDouble() * 6.28});
        }
        auto *t = new QTimer(this);
        connect(t, &QTimer::timeout, this, [this] {
            if (!motion || !win->isActiveWindow() || win->isMinimized()) return; // no idle CPU use
            time += 0.05;
            win->centralWidget()->update();
        });
        t->start(50);
#ifdef Q_OS_WIN
        BOOL animations = TRUE;
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animations, 0);
        motion = animations;
#endif
        qApp->installEventFilter(this);
        orb->installEventFilter(this); // dialogs and menus share the design system
        win->centralWidget()->installEventFilter(this);
    }
    bool eventFilter(QObject *o, QEvent *e) override {
        const auto type = e->type();
        if (type == QEvent::Polish) {
            if (auto *menu = qobject_cast<QMenu *>(o)) menu->setAttribute(Qt::WA_TranslucentBackground); // rounded corners
        } else if (auto *dialog = qobject_cast<QDialog *>(o)) {
            if (type == QEvent::Show) reveal(dialog);
            if (type == QEvent::Paint) { paintDialog(dialog); return true; }
        } else if (type == QEvent::Paint) {
            if (o == orb) { paintOrb(); return true; }
            if (o == win->centralWidget()) { paintBackdrop(win->centralWidget()); return true; }
            if (auto *box = qobject_cast<QCheckBox *>(o); box && box->property("sfSwitch").toBool()) { paintSwitch(box); return true; }
        }
        return false;
    }

private:
    struct Flake { double x, y, r, phase; };
    QMainWindow *win;
    QWidget *orb;
    std::vector<Flake> flakes;
    double time = 0;
    bool motion = true;

    void titleBar(QWidget *w);
    void reveal(QDialog *d) {
        titleBar(d);
        if (!motion) return;
        auto *fade = new QPropertyAnimation(d, "windowOpacity", d);
        fade->setDuration(180);
        fade->setStartValue(0.0);
        fade->setEndValue(1.0);
        fade->setEasingCurve(QEasingCurve::OutCubic);
        fade->start(QAbstractAnimation::DeleteWhenStopped);
    }
    void paintDialog(QDialog *d) {
        QPainter p(d);
        p.fillRect(d->rect(), QColor(dark ? "#0d1015" : "#edf1f8"));
        QRadialGradient ice(QPointF(d->width(), 0), d->width() * 0.9);
        ice.setColorAt(0, QColor(100, 180, 255, dark ? 60 : 90));
        ice.setColorAt(1, QColor(100, 180, 255, 0));
        p.fillRect(d->rect(), ice);
    }

    void scene(QPainter &p, const QSizeF &s) {
        p.fillRect(QRectF({}, s), QColor(dark ? "#090b0f" : "#e9eef7"));
        const auto blob = [&](double x, double y, double r, const char *color, double phase) {
            const QPointF c(s.width() * (x + 0.06 * std::sin(time * 0.25 + phase)), s.height() * (y + 0.07 * std::cos(time * 0.2 + phase)));
            QRadialGradient g(c, s.width() * r);
            QColor col(color);
            col.setAlpha(dark ? 105 : 170);
            g.setColorAt(0, col);
            col.setAlpha(0);
            g.setColorAt(1, col);
            p.fillRect(QRectF({}, s), g);
        };
        blob(0.85, 0.05, 0.55, dark ? "#2f8fe0" : "#8fd6ff", 0);
        blob(0.10, 0.90, 0.55, dark ? "#3c4a78" : "#c9d2ff", 2);
        blob(0.60, 0.75, 0.40, dark ? "#1d6f86" : "#bfeaf2", 4);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, dark ? 115 : 235));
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
            p.fillRect(r, dark ? QColor(28, 32, 40, 135) : QColor(255, 255, 255, 130));
            QLinearGradient shine(r.topLeft(), r.bottomRight());
            shine.setColorAt(0, QColor(255, 255, 255, dark ? 38 : 120));
            shine.setColorAt(0.35, QColor(255, 255, 255, 0));
            p.fillRect(r, shine);
            const QPointF cursor = c->mapFromGlobal(QCursor::pos());
            if (r.contains(cursor)) {
                QRadialGradient glint(cursor, 180);
                glint.setColorAt(0, QColor(170, 215, 255, dark ? 34 : 90));
                glint.setColorAt(1, QColor(170, 215, 255, 0));
                p.fillRect(r, glint);
            }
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
        if (!glow.isValid() || glow.saturation() < 60) glow = QColor("#3d9bff"); // idle ring is grey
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
    // Round glass orb in place of the square chrome; clicks and states stay the button's own.
    void paintOrb() {
        auto *button = static_cast<StartStopButton *>(orb);
        QPainter p(orb);
        p.setRenderHint(QPainter::Antialiasing);
        const bool running = button->state() == StartStopButton::State::Running;
        const bool busy = button->state() == StartStopButton::State::Connecting || button->state() == StartStopButton::State::Disconnecting;
        const QRectF r = QRectF(orb->rect()).adjusted(5, 5, -5, -5);
        QColor tint = orb->property("ringColor").value<QColor>();
        if (!running && !busy) tint = QColor("#3d9bff");
        p.setOpacity(button->isEnabled() ? 1.0 : 0.55);
        QRadialGradient body(r.center() - QPointF(r.width() * 0.18, r.height() * 0.24), r.width() * 0.8);
        body.setColorAt(0, tint.lighter(165));
        body.setColorAt(0.55, tint);
        body.setColorAt(1, tint.darker(170));
        p.setBrush(body);
        p.setPen(QPen(QColor(255, 255, 255, button->underMouse() || button->hasFocus() ? 230 : 110), 1.6));
        p.drawEllipse(r);
        const QPointF m = r.center();
        const double u = r.width() * 0.17;
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::white);
        if (busy) {
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(Qt::white, 3.5, Qt::SolidLine, Qt::RoundCap));
            p.drawArc(QRectF(m.x() - u, m.y() - u, 2 * u, 2 * u), int(-time * 360 * 16), 100 * 16);
        } else if (running) {
            p.drawRoundedRect(QRectF(m.x() - u * 0.8, m.y() - u * 0.8, u * 1.6, u * 1.6), 5, 5);
        } else {
            p.drawPolygon(QPolygonF({m + QPointF(-u * 0.6, -u), m + QPointF(u, 0), m + QPointF(-u * 0.6, u)}));
        }
        const auto lock = button->lock(); // kill switch indicator
        if (lock != StartStopButton::Lock::Hidden) {
            p.setBrush(lock == StartStopButton::Lock::Passing ? QColor("#4fbf7a")
                       : lock == StartStopButton::Lock::Pending ? QColor("#e0a84a") : QColor("#d9605a"));
            p.drawEllipse(QPointF(r.right() - 12, r.bottom() - 12), 7, 7);
        }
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

inline void Glass::titleBar(QWidget *w) {
#ifdef Q_OS_WIN
    const HWND hwnd = reinterpret_cast<HWND>(w->winId());
    const BOOL darkBar = dark;
    const COLORREF caption = dark ? RGB(9, 11, 15) : RGB(233, 238, 247);
    DwmSetWindowAttribute(hwnd, 20, &darkBar, sizeof(darkBar)); // immersive dark title bar
    DwmSetWindowAttribute(hwnd, 35, &caption, sizeof(caption)); // Windows 11 caption colour
#else
    Q_UNUSED(w)
#endif
}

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
        "QTabWidget::pane{background:transparent;border:none;top:0;padding:0 12px 12px 12px;}"
        "QTabWidget::tab-bar{left:10px;}"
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
        "QSplitter::handle{background:transparent;height:10px;}"
        "QCheckBox,QRadioButton,QGroupBox{color:%1;}"
        "QGroupBox{background:%2;border:1px solid %4;border-radius:16px;margin-top:20px;padding:12px 8px 8px 8px;font-weight:600;}"
        "QGroupBox::title{subcontrol-origin:margin;left:12px;top:2px;}"
        "QDialog QTabWidget::pane{background:%2;border:1px solid %4;border-radius:16px;}"
        "QPlainTextEdit,QTextEdit,QListView{color:%1;background:%2;border:1px solid %4;border-radius:12px;padding:4px;}"
        "QPushButton:pressed,QPushButton:default{background:rgba(64,156,255,110);}"
        "QMenu{color:%1;background:%6;border:1px solid %4;border-radius:14px;padding:6px;}"
        "QMenu::item{padding:7px 28px 7px 14px;border-radius:8px;}"
        "QMenu::item:selected{background:rgba(64,156,255,110);}"
        "QMenu::item:disabled{color:#7d8596;}"
        "QMenu::separator{height:1px;background:%4;margin:5px 10px;}"
        "QComboBox QAbstractItemView{color:%1;background:%6;border:1px solid %4;selection-background-color:#2f7fd0;}"
        "QToolTip{color:%1;background:%6;border:1px solid %4;border-radius:8px;padding:5px 9px;}")
        .arg(ink, soft, hover, line, dark ? "#090b0f" : "#e9eef7", dark ? "rgba(26,30,38,242)" : "rgba(248,250,255,245)"));
    if (auto *glass = static_cast<Glass *>(w->property("sfGlass").value<QObject *>())) glass->titleBar(w);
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
    for (auto *box : {vpn, proxy}) box->setProperty("sfSwitch", true);
    for (auto *box : {vpn, proxy}) box->setMinimumSize(box->fontMetrics().horizontalAdvance(box->text()) + 70, 30);
    w->setProperty("sfGlass", QVariant::fromValue<QObject *>(glass));
}

} // namespace Salfetka
