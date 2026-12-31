// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QList>
#include <QObject>
#include <QPointer>
#include <QRectF>
#include <QString>

class DBusMenuImporter;
class QAction;
class QMenu;
class QPainter;

namespace Breeze
{
class Decoration;
class MenuButton;

// The active window's application menu, drawn as buttons in its title bar.
class MenuBar : public QObject
{
    Q_OBJECT

public:
    explicit MenuBar(Decoration *decoration);
    ~MenuBar() override;

    // topPadding is the part of the area above the caption, kept clickable on screen edges.
    void setArea(const QRectF &area, qreal topPadding);
    // Right edge of the last visible button, or 0 when there is no menu.
    qreal right() const;
    void paint(QPainter *painter, const QRectF &repaintRegion);
    // Space between the last button and the caption.
    qreal captionGap() const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void load();
    void rebuild();
    void layout();
    void open(MenuButton *button);
    void popup(MenuButton *button, QMenu *menu);
    void openNeighbor(int step);
    void closed();

    Decoration *m_decoration;
    DBusMenuImporter *m_importer = nullptr;
    QString m_service;
    QString m_path;
    QList<MenuButton *> m_buttons;
    MenuButton *m_overflow = nullptr;
    QMenu *m_overflowMenu = nullptr;
    QPointer<QMenu> m_openMenu;
    QPointer<MenuButton> m_openButton;
    QPointer<MenuButton> m_pending;
    QRectF m_area;
    qreal m_topPadding = 0;
};

} // namespace Breeze
