#pragma once
// SalfetkaCore look: sidebar, header card and "glass" style sheet. Appearance only.
#include <QBoxLayout>
#include <QCheckBox>
#include <QFrame>
#include <QLabel>
#include <QMainWindow>
#include <QToolButton>

namespace Salfetka {

inline void paint(QMainWindow *w, bool dark) {
    const QString ink = dark ? "#f4f7ff" : "#111a2e";
    const QString glass = dark ? "rgba(30,36,58,170)" : "rgba(255,255,255,150)";
    const QString edge = dark ? "rgba(255,255,255,40)" : "rgba(255,255,255,230)";
    const QString hover = dark ? "rgba(255,255,255,35)" : "rgba(255,255,255,220)";
    const QString base = dark ? "#0b1020" : "#e6ecfb";
    const QString top = dark ? "#0b3b5c" : "#c4ebff";
    const QString low = dark ? "#2a1c55" : "#f6d3e8";
    w->setStyleSheet(QStringLiteral(
        "QWidget#centralwidget{background:qlineargradient(x1:1,y1:0,x2:0,y2:1,stop:0 %1,stop:0.5 %2,stop:1 %3);}"
        "QFrame#sfSide,QFrame#sfHero{background:%4;border:1px solid %5;border-radius:22px;}"
        "QLabel#sfBrand{color:%6;font-size:16px;font-weight:700;padding:6px 8px 14px 8px;}"
        "QFrame#sfSide QToolButton{color:%6;background:transparent;border:none;border-radius:13px;padding:0 12px;text-align:left;}"
        "QFrame#sfSide QToolButton:hover,QFrame#sfSide QToolButton:focus{background:%7;}"
        "QFrame#sfSide QToolButton::menu-indicator{image:none;}"
        "QFrame#sfHero QCheckBox{color:%6;spacing:8px;}"
        "QTabWidget::pane{background:%4;border:1px solid %5;border-radius:18px;}"
        "QTableView,QTreeView,QTextBrowser{background:transparent;border:none;}"
        "QTabBar::tab{color:%6;background:transparent;padding:7px 16px;margin:2px;border-radius:12px;}"
        "QTabBar::tab:selected{background:%7;}"
        "QHeaderView,QHeaderView::section,QTableCornerButton::section{color:%6;background:transparent;border:none;padding:3px 6px;}"
        "QLabel{color:%6;}")
        .arg(top, base, low, glass, edge, ink, hover));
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
}

} // namespace Salfetka
