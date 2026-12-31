// SPDX-License-Identifier: GPL-3.0-only
#include "menubar.h"

#include "breezedecoration.h"

#include <KDecoration3/DecoratedWindow>
#include <KDecoration3/DecorationButton>
#include <KDecoration3/DecorationSettings>
#include <dbusmenuimporter.h>

#include <QAction>
#include <QFontMetricsF>
#include <QIcon>
#include <QKeyEvent>
#include <QMenu>
#include <QPainter>

#include <algorithm>
#include <cmath>

namespace Breeze
{
namespace
{
class Importer : public DBusMenuImporter
{
public:
    using DBusMenuImporter::DBusMenuImporter;

protected:
    QIcon iconForName(const QString &name) override
    {
        return QIcon::fromTheme(name);
    }
};
}

class MenuButton : public KDecoration3::DecorationButton
{
public:
    MenuButton(Decoration *decoration, QAction *action, const QString &text, QObject *parent)
        : DecorationButton(KDecoration3::DecorationButtonType::Custom, decoration, parent)
        , m_action(action)
        , m_text(text)
    {
        setCheckable(true);
        setVisible(false);
    }

    QAction *action() const
    {
        return m_action;
    }

    void setText(const QString &text)
    {
        m_text = text;
    }

    qreal preferredWidth() const
    {
        const auto settings = decoration()->settings();
        const QFontMetricsF metrics(settings->font());
        return metrics.size(Qt::TextShowMnemonic, m_text).width() + 4 * settings->smallSpacing();
    }

    void setTopPadding(qreal padding)
    {
        m_topPadding = padding;
    }

    void paint(QPainter *painter, const QRectF &) override
    {
        if (!isVisible()) {
            return;
        }
        const auto deco = static_cast<Decoration *>(decoration());
        const QRectF rect = geometry().adjusted(0, m_topPadding, 0, 0);

        painter->save();
        if (isChecked() || isHovered()) {
            QColor background = deco->fontColor();
            background.setAlphaF(isChecked() ? 0.2 : 0.1);
            painter->setRenderHint(QPainter::Antialiasing);
            painter->setPen(Qt::NoPen);
            painter->setBrush(background);
            painter->drawRoundedRect(rect, 4, 4);
        }
        painter->setFont(deco->settings()->font());
        painter->setPen(deco->fontColor());
        painter->drawText(rect, Qt::AlignCenter | Qt::TextSingleLine | Qt::TextHideMnemonic, m_text);
        painter->restore();
    }

private:
    QPointer<QAction> m_action;
    QString m_text;
    qreal m_topPadding = 0;
};

MenuBar::MenuBar(Decoration *decoration)
    : QObject(decoration)
    , m_decoration(decoration)
{
    const auto window = decoration->window();
    connect(window, &KDecoration3::DecoratedWindow::hasApplicationMenuChanged, this, &MenuBar::load);
    connect(window, &KDecoration3::DecoratedWindow::applicationMenuChanged, this, &MenuBar::load);
    connect(window, &KDecoration3::DecoratedWindow::captionChanged, this, &MenuBar::layout);
    load();
}

MenuBar::~MenuBar()
{
    delete m_overflowMenu;
}

void MenuBar::load()
{
    const auto window = m_decoration->window();
    const bool available = window->hasApplicationMenu();
    const QString service = available ? window->applicationMenuServiceName() : QString();
    const QString path = available ? window->applicationMenuObjectPath() : QString();
    if (service == m_service && path == m_path) {
        return;
    }
    m_service = service;
    m_path = path;

    if (m_openMenu) {
        m_openMenu->hide();
    }
    delete m_importer;
    m_importer = nullptr;
    rebuild();

    if (service.isEmpty() || path.isEmpty()) {
        return;
    }

    m_importer = new Importer(service, path, this);
    connect(m_importer, &DBusMenuImporter::menuUpdated, this, [this](QMenu *menu) {
        if (menu == m_importer->menu()) {
            rebuild();
        } else if (m_pending && m_pending->action() && m_pending->action()->menu() == menu) {
            MenuButton *button = m_pending;
            m_pending = nullptr;
            if (!menu->isEmpty()) {
                popup(button, menu);
            }
        }
    });
    // Sent for Alt+letter pressed inside the application.
    connect(m_importer, &DBusMenuImporter::actionActivationRequested, this, [this](QAction *action) {
        for (MenuButton *button : std::as_const(m_buttons)) {
            if (button->action() == action && m_decoration->window()->isActive()) {
                open(button);
                return;
            }
        }
    });
    m_importer->updateMenu();
}

void MenuBar::rebuild()
{
    QList<QAction *> actions;
    if (m_importer && m_importer->menu()) {
        const auto all = m_importer->menu()->actions();
        for (QAction *action : all) {
            if (action->isVisible() && !action->isSeparator() && !action->text().isEmpty()) {
                actions << action;
            }
        }
    }

    bool same = actions.size() == m_buttons.size();
    for (int i = 0; same && i < actions.size(); ++i) {
        same = m_buttons[i]->action() == actions[i];
    }

    if (same) {
        for (int i = 0; i < actions.size(); ++i) {
            m_buttons[i]->setText(actions[i]->text());
        }
    } else {
        if (m_openMenu) {
            m_openMenu->hide();
        }
        auto discard = [](MenuButton *button) {
            button->setVisible(false);
            button->deleteLater();
        };
        std::for_each(m_buttons.cbegin(), m_buttons.cend(), discard);
        m_buttons.clear();
        if (m_overflow) {
            discard(m_overflow);
            m_overflow = nullptr;
        }

        auto create = [this](QAction *action, const QString &text) {
            auto button = new MenuButton(m_decoration, action, text, this);
            connect(button, &KDecoration3::DecorationButton::clicked, this, [this, button] {
                open(button);
            });
            // While a menu is open, hovering another title switches to it.
            connect(button, &KDecoration3::DecorationButton::hoveredChanged, this, [this, button](bool hovered) {
                if (hovered && m_openMenu && m_openButton != button) {
                    open(button);
                }
            });
            return button;
        };
        for (QAction *action : std::as_const(actions)) {
            m_buttons << create(action, action->text());
            connect(action, &QAction::changed, this, &MenuBar::rebuild, Qt::UniqueConnection);
        }
        if (!actions.isEmpty()) {
            m_overflow = create(nullptr, QStringLiteral("»"));
        }
    }
    layout();
}

void MenuBar::setArea(const QRectF &area, qreal topPadding)
{
    m_area = area;
    m_topPadding = topPadding;
    layout();
}

void MenuBar::layout()
{
    qreal total = 0;
    for (MenuButton *button : std::as_const(m_buttons)) {
        total += button->preferredWidth();
    }
    // The caption comes first, centered in the window: titles that would push it aside move to the overflow menu.
    const QString caption = m_decoration->window()->caption();
    qreal limit = m_area.right();
    if (!caption.isEmpty()) {
        const QFontMetricsF metrics(m_decoration->settings()->font());
        // the extra pixels absorb snapping the caption to the pixel grid
        const qreal captionWidth = std::ceil(metrics.horizontalAdvance(caption)) + 2;
        limit = std::min(limit, std::floor((m_decoration->size().width() - captionWidth) / 2) - captionGap());
    }
    const bool overflowing = m_area.left() + total > limit;
    if (overflowing && m_overflow) {
        limit -= m_overflow->preferredWidth();
    }

    qreal x = m_area.left();
    auto place = [this, &x](MenuButton *button, bool visible) {
        button->setVisible(visible);
        if (visible) {
            button->setTopPadding(m_topPadding);
            button->setGeometry(QRectF(x, m_area.top(), button->preferredWidth(), m_area.height()));
            x += button->preferredWidth();
        }
    };
    bool fits = true;
    for (MenuButton *button : std::as_const(m_buttons)) {
        fits = fits && m_area.height() > 0 && x + button->preferredWidth() <= limit;
        place(button, fits);
    }
    if (m_overflow) {
        place(m_overflow, overflowing && x + m_overflow->preferredWidth() <= m_area.right());
    }
    m_decoration->update();
}

qreal MenuBar::captionGap() const
{
    return 8 * m_decoration->settings()->smallSpacing();
}

qreal MenuBar::right() const
{
    qreal right = 0;
    for (MenuButton *button : m_buttons) {
        if (button->isVisible()) {
            right = button->geometry().right();
        }
    }
    if (m_overflow && m_overflow->isVisible()) {
        right = m_overflow->geometry().right();
    }
    return right;
}

void MenuBar::paint(QPainter *painter, const QRectF &repaintRegion)
{
    for (MenuButton *button : std::as_const(m_buttons)) {
        button->paint(painter, repaintRegion);
    }
    if (m_overflow) {
        m_overflow->paint(painter, repaintRegion);
    }
}

void MenuBar::open(MenuButton *button)
{
    m_pending = nullptr;
    if (m_openMenu && m_openButton == button) {
        m_openMenu->hide();
        return;
    }

    QMenu *menu = nullptr;
    if (button == m_overflow) {
        delete m_overflowMenu;
        m_overflowMenu = new QMenu;
        for (MenuButton *hidden : std::as_const(m_buttons)) {
            if (!hidden->isVisible() && hidden->action()) {
                m_overflowMenu->addAction(hidden->action());
            }
        }
        // Breeze sizes submenu entries too narrow, running the longest into its arrow.
        m_overflowMenu->ensurePolished();
        m_overflowMenu->setMinimumWidth(m_overflowMenu->sizeHint().width() + 12);
        menu = m_overflowMenu;
    } else if (QAction *action = button->action()) {
        menu = action->menu();
        if (!menu) {
            action->trigger();
            return;
        }
        if (menu->isEmpty()) {
            m_pending = button;
            m_importer->updateMenu(menu);
            return;
        }
    }
    if (menu) {
        popup(button, menu);
    }
}

void MenuBar::popup(MenuButton *button, QMenu *menu)
{
    const QPointer<QMenu> previous = m_openMenu;
    if (m_openButton) {
        m_openButton->setChecked(false);
    }
    m_openMenu = menu;
    m_openButton = button;
    button->setChecked(true);

    menu->installEventFilter(this);
    connect(menu, &QMenu::aboutToHide, this, &MenuBar::closed, Qt::UniqueConnection);
    KDecoration3::Positioner positioner;
    positioner.setAnchorRect(button->geometry());
    menu->adjustSize();
    m_decoration->popup(positioner, menu);

    // Hidden after the new one is shown, to avoid flicker.
    if (previous && previous != menu) {
        previous->hide();
    }
}

void MenuBar::closed()
{
    // A menu being replaced by its neighbor is no longer the open one.
    if (sender() != m_openMenu) {
        return;
    }
    if (m_openButton) {
        m_openButton->setChecked(false);
    }
    m_openMenu = nullptr;
    m_openButton = nullptr;
}

void MenuBar::openNeighbor(int step)
{
    QList<MenuButton *> visible;
    for (MenuButton *button : std::as_const(m_buttons)) {
        if (button->isVisible()) {
            visible << button;
        }
    }
    if (m_overflow && m_overflow->isVisible()) {
        visible << m_overflow;
    }
    const int index = visible.indexOf(m_openButton.data());
    if (index >= 0 && visible.size() > 1) {
        open(visible[(index + step + visible.size()) % visible.size()]);
    }
}

bool MenuBar::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_openMenu && event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent *>(event)->key();
        const auto active = m_openMenu->activeAction();
        if (key == Qt::Key_Left) {
            openNeighbor(-1);
            return true;
        }
        if (key == Qt::Key_Right && !(active && active->menu())) {
            openNeighbor(1);
            return true;
        }
    }
    return QObject::eventFilter(watched, event);
}

} // namespace Breeze
