/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2026  Ishara Lakshan <ishara@tuta.io>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * In addition, as a special exception, the copyright holders give permission to
 * link this program with the OpenSSL project's "OpenSSL" library (or with
 * modified versions of it that use the same license as the "OpenSSL" library),
 * and distribute the linked executables. You must obey the GNU General Public
 * License in all respects for all of the code used other than "OpenSSL".  If
 * you modify file(s), you may extend this exception to your version of the file(s),
 * but you are not obligated to do so. If you do not wish to do so, delete this
 * exception statement from your version.
 */

#include "qvantacommandpalette.h"

#include <algorithm>
#include <utility>

#include <QEvent>
#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QVBoxLayout>

#include "base/global.h"
#include "gui/uithememanager.h"
#include "qvantathemeengine.h"

using namespace Qt::Literals::StringLiterals;

namespace
{
    constexpr int TitleRole = Qt::UserRole + 1;
    constexpr int SubtitleRole = Qt::UserRole + 2;
    constexpr int CategoryRole = Qt::UserRole + 3;
    constexpr int ShortcutRole = Qt::UserRole + 4;
    constexpr int SwatchPrimaryRole = Qt::UserRole + 5;
    constexpr int SwatchSecondaryRole = Qt::UserRole + 6;
    constexpr int SourceIndexRole = Qt::UserRole + 7;

    bool isWordBoundary(const QString &text, const int pos)
    {
        if (pos <= 0)
            return true;
        const QChar prev = text.at(pos - 1);
        return prev.isSpace() || (prev == u'-') || (prev == u'_') || (prev == u'/') || (prev == u'.') || (prev == u':');
    }

    int scoreTokenAgainstField(const QString &token, const QString &fieldLower, const int fieldWeight)
    {
        if (fieldLower.isEmpty())
            return -1;

        // Exact prefix match
        if (fieldLower.startsWith(token))
            return (220 * fieldWeight) - static_cast<int>(fieldLower.size() - token.size());

        // Word-boundary contiguous substring match
        qsizetype idx = fieldLower.indexOf(token);
        if (idx >= 0)
        {
            const int base = isWordBoundary(fieldLower, static_cast<int>(idx)) ? 160 : 110;
            return (base * fieldWeight) - static_cast<int>(idx);
        }

        // Ordered fuzzy subsequence match
        int tPos = 0;
        int firstHit = -1;
        int prevHit = -1;
        int consecutive = 0;
        int boundaryHits = 0;
        for (int i = 0; (i < fieldLower.size()) && (tPos < token.size()); ++i)
        {
            if (fieldLower.at(i) == token.at(tPos))
            {
                if (firstHit < 0)
                    firstHit = i;
                if ((prevHit >= 0) && (i == (prevHit + 1)))
                    ++consecutive;
                if (isWordBoundary(fieldLower, i))
                    ++boundaryHits;
                prevHit = i;
                ++tPos;
            }
        }

        if (tPos < token.size())
            return -1;

        const int span = std::max(1, (prevHit - firstHit) + 1);
        const int gapPenalty = std::min(40, (span - static_cast<int>(token.size())) * 2);
        return std::max(1, (50 * fieldWeight) + (consecutive * 8) + (boundaryHits * 12) - gapPenalty);
    }

    class CommandPaletteDelegate final : public QStyledItemDelegate
    {
    public:
        explicit CommandPaletteDelegate(QObject *parent = nullptr)
            : QStyledItemDelegate(parent)
        {
        }

        QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override
        {
            return {520, 46};
        }

        void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
        {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);

            const auto *engine = QVantaThemeEngine::instance();
            const bool builtIn = engine && engine->isBuiltInThemeActive();
            const QColor accentCol = builtIn ? engine->activePreset().accent : option.palette.color(QPalette::Highlight);
            const QColor activeBg = builtIn ? engine->activePreset().active : option.palette.color(QPalette::Highlight);
            const QColor activeText = builtIn ? engine->activePreset().activeText : option.palette.color(QPalette::HighlightedText);
            const QColor hoverBg = builtIn ? engine->activePreset().hover : option.palette.color(QPalette::AlternateBase);
            const QColor textPrimary = builtIn ? engine->activePreset().textPrimary : option.palette.color(QPalette::Text);
            const QColor textSecondary = builtIn ? engine->activePreset().textSecondary : option.palette.color(QPalette::PlaceholderText);
            const QColor pillBg = builtIn ? engine->activePreset().card : option.palette.color(QPalette::Base);
            const QColor pillBorder = builtIn ? engine->activePreset().border : option.palette.color(QPalette::Mid);

            const bool selected = option.state.testFlag(QStyle::State_Selected);
            const bool hovered = option.state.testFlag(QStyle::State_MouseOver);

            const QRectF rowRect = QRectF(option.rect).adjusted(6.0, 2.0, -6.0, -2.0);
            if (selected)
            {
                painter->setPen(Qt::NoPen);
                painter->setBrush(activeBg);
                painter->drawRoundedRect(rowRect, 8.0, 8.0);

                // Crisp vertical accent rail on the active row
                painter->setBrush(accentCol);
                painter->drawRoundedRect(QRectF(rowRect.left() + 3.0, rowRect.top() + 8.0, 3.0, rowRect.height() - 16.0), 1.5, 1.5);
            }
            else if (hovered)
            {
                painter->setPen(Qt::NoPen);
                painter->setBrush(hoverBg);
                painter->drawRoundedRect(rowRect, 8.0, 8.0);
            }

            // Left swatch or category accent dot
            const QColor primarySwatch = index.data(SwatchPrimaryRole).value<QColor>();
            const QColor secondarySwatch = index.data(SwatchSecondaryRole).value<QColor>();
            const qreal iconCenterX = rowRect.left() + 22.0;
            const qreal iconCenterY = rowRect.center().y();

            if (primarySwatch.isValid())
            {
                painter->setPen(QPen(pillBorder, 1.0));
                painter->setBrush(primarySwatch);
                painter->drawEllipse(QPointF(iconCenterX, iconCenterY), 7.0, 7.0);
                if (secondarySwatch.isValid())
                {
                    painter->setPen(Qt::NoPen);
                    painter->setBrush(secondarySwatch);
                    painter->drawEllipse(QPointF(iconCenterX, iconCenterY), 3.2, 3.2);
                }
            }
            else
            {
                QColor dot = accentCol;
                if (!selected)
                    dot.setAlpha(185);
                painter->setPen(Qt::NoPen);
                painter->setBrush(dot);
                painter->drawEllipse(QPointF(iconCenterX, iconCenterY), 4.0, 4.0);
            }

            // Right-side shortcut keycap and category pill
            qreal rightEdge = rowRect.right() - 10.0;
            QFont badgeFont = option.font;
            badgeFont.setPointSizeF(std::max(7.5, badgeFont.pointSizeF() - 1.5));
            badgeFont.setWeight(QFont::Medium);
            const QFontMetrics badgeFm(badgeFont);

            const QString shortcut = index.data(ShortcutRole).toString();
            if (!shortcut.isEmpty())
            {
                const qreal keyW = badgeFm.horizontalAdvance(shortcut) + 12.0;
                const QRectF keyRect(rightEdge - keyW, iconCenterY - 10.0, keyW, 20.0);
                painter->setPen(QPen(pillBorder, 1.0));
                painter->setBrush(pillBg);
                painter->drawRoundedRect(keyRect, 5.0, 5.0);
                painter->setFont(badgeFont);
                painter->setPen(selected ? activeText : textSecondary);
                painter->drawText(keyRect, Qt::AlignCenter, shortcut);
                rightEdge = keyRect.left() - 6.0;
            }

            const QString category = index.data(CategoryRole).toString();
            if (!category.isEmpty())
            {
                const qreal catW = badgeFm.horizontalAdvance(category) + 14.0;
                const QRectF catRect(rightEdge - catW, iconCenterY - 9.5, catW, 19.0);
                QColor catFill = pillBg;
                catFill.setAlpha(selected ? 210 : 175);
                painter->setPen(QPen(pillBorder, 0.8));
                painter->setBrush(catFill);
                painter->drawRoundedRect(catRect, 9.5, 9.5);
                painter->setFont(badgeFont);
                painter->setPen(selected ? activeText : textSecondary);
                painter->drawText(catRect, Qt::AlignCenter, category);
                rightEdge = catRect.left() - 10.0;
            }

            // Title and subtitle
            const qreal textLeft = rowRect.left() + 38.0;
            const qreal textWidth = std::max<qreal>(40.0, rightEdge - textLeft);
            const QString title = index.data(TitleRole).toString();
            const QString subtitle = index.data(SubtitleRole).toString();

            QFont titleFont = option.font;
            titleFont.setWeight(QFont::DemiBold);
            painter->setFont(titleFont);
            painter->setPen(selected ? activeText : textPrimary);

            const QFontMetrics titleFm(titleFont);
            const QString elidedTitle = titleFm.elidedText(title, Qt::ElideRight, static_cast<int>(textWidth));

            if (subtitle.isEmpty())
            {
                painter->drawText(QRectF(textLeft, rowRect.top(), textWidth, rowRect.height()),
                    Qt::AlignLeft | Qt::AlignVCenter, elidedTitle);
            }
            else
            {
                painter->drawText(QRectF(textLeft, rowRect.top() + 5.0, textWidth, 18.0),
                    Qt::AlignLeft | Qt::AlignVCenter, elidedTitle);

                QFont subFont = option.font;
                subFont.setPointSizeF(std::max(8.0, subFont.pointSizeF() - 1.2));
                painter->setFont(subFont);
                QColor subCol = selected ? activeText : textSecondary;
                if (selected)
                    subCol.setAlpha(195);
                painter->setPen(subCol);
                const QString elidedSub = QFontMetrics(subFont).elidedText(subtitle, Qt::ElideRight, static_cast<int>(textWidth));
                painter->drawText(QRectF(textLeft, rowRect.top() + 23.0, textWidth, 16.0),
                    Qt::AlignLeft | Qt::AlignVCenter, elidedSub);
            }

            painter->restore();
        }
    };
}

QVantaCommandPalette::QVantaCommandPalette(QWidget *parent)
    : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint)
{
    setObjectName(u"qvantaCommandPalette"_s);
    setModal(true);
    setAttribute(Qt::WA_TranslucentBackground, true);
    resize(596, 444);

    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(14, 14, 14, 14);
    rootLayout->setSpacing(0);

    // Search header
    auto *headerWidget = new QWidget(this);
    auto *headerLayout = new QHBoxLayout(headerWidget);
    headerLayout->setContentsMargins(14, 12, 14, 10);
    headerLayout->setSpacing(10);

    m_searchIconLabel = new QLabel(headerWidget);
    m_searchIconLabel->setFixedSize(18, 18);
    headerLayout->addWidget(m_searchIconLabel);

    m_searchEdit = new QLineEdit(headerWidget);
    m_searchEdit->setPlaceholderText(tr("Search commands, themes, appearance, or torrents..."));
    m_searchEdit->setFrame(false);
    m_searchEdit->installEventFilter(this);
    QFont searchFont = font();
    searchFont.setPointSizeF(std::max(11.0, searchFont.pointSizeF() + 1.5));
    m_searchEdit->setFont(searchFont);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &QVantaCommandPalette::rebuildFilteredList);
    headerLayout->addWidget(m_searchEdit, 1);

    m_escBadgeLabel = new QLabel(u"ESC"_s, headerWidget);
    m_escBadgeLabel->setAlignment(Qt::AlignCenter);
    QFont escFont = font();
    escFont.setPointSizeF(std::max(7.5, escFont.pointSizeF() - 1.5));
    escFont.setWeight(QFont::DemiBold);
    m_escBadgeLabel->setFont(escFont);
    headerLayout->addWidget(m_escBadgeLabel);

    rootLayout->addWidget(headerWidget);

    auto *topDivider = new QFrame(this);
    topDivider->setObjectName(u"qvantaPaletteDivider"_s);
    topDivider->setFrameShape(QFrame::HLine);
    topDivider->setFixedHeight(1);
    rootLayout->addWidget(topDivider);

    // Results list
    m_listWidget = new QListWidget(this);
    m_listWidget->setFrameShape(QFrame::NoFrame);
    m_listWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_listWidget->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_listWidget->setMouseTracking(true);
    m_listWidget->setUniformItemSizes(true);
    m_listWidget->setItemDelegate(new CommandPaletteDelegate(m_listWidget));
    connect(m_listWidget, &QListWidget::itemClicked, this, [this](QListWidgetItem *item)
    {
        activateRow(m_listWidget->row(item));
    });
    rootLayout->addWidget(m_listWidget, 1);

    m_emptyLabel = new QLabel(tr("No matching commands or torrents."), this);
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->hide();
    rootLayout->addWidget(m_emptyLabel, 1);

    auto *bottomDivider = new QFrame(this);
    bottomDivider->setObjectName(u"qvantaPaletteDivider"_s);
    bottomDivider->setFrameShape(QFrame::HLine);
    bottomDivider->setFixedHeight(1);
    rootLayout->addWidget(bottomDivider);

    // Footer bar
    auto *footerWidget = new QWidget(this);
    auto *footerLayout = new QHBoxLayout(footerWidget);
    footerLayout->setContentsMargins(14, 8, 14, 9);

    QFont footerFont = font();
    footerFont.setPointSizeF(std::max(8.0, footerFont.pointSizeF() - 1.2));

    m_footerHintLabel = new QLabel(tr("↑↓ Navigate   ·   ↵ Execute   ·   Esc Close"), footerWidget);
    m_footerHintLabel->setFont(footerFont);
    footerLayout->addWidget(m_footerHintLabel, 1);

    m_footerCountLabel = new QLabel(footerWidget);
    m_footerCountLabel->setFont(footerFont);
    footerLayout->addWidget(m_footerCountLabel);

    rootLayout->addWidget(footerWidget);

    refreshTheme();
    if (const auto *themeManager = UIThemeManager::instance())
        connect(themeManager, &UIThemeManager::themeChanged, this, &QVantaCommandPalette::refreshTheme);
}

void QVantaCommandPalette::setItems(QList<QVantaCommandItem> items)
{
    m_allItems = std::move(items);
    rebuildFilteredList();
}

void QVantaCommandPalette::setSearchText(const QString &text)
{
    m_searchEdit->setText(text);
}

void QVantaCommandPalette::openCentered(QWidget *anchor)
{
    m_searchEdit->clear();
    rebuildFilteredList();

    if (anchor)
    {
        const QPoint center = anchor->mapToGlobal(anchor->rect().center());
        const int targetX = center.x() - (width() / 2);
        const int targetY = anchor->mapToGlobal(QPoint(0, 0)).y() + std::max(56, (anchor->height() - height()) / 4);
        move(targetX, targetY);
    }

    show();
    raise();
    activateWindow();
    m_searchEdit->setFocus();
}

int QVantaCommandPalette::visibleItemCount() const
{
    return m_listWidget->count();
}

QString QVantaCommandPalette::selectedItemId() const
{
    const int row = m_listWidget->currentRow();
    if ((row < 0) || (row >= m_filteredIndices.size()))
        return {};
    return m_allItems.at(m_filteredIndices.at(row)).id;
}

bool QVantaCommandPalette::triggerSelected()
{
    const int row = m_listWidget->currentRow();
    if ((row < 0) || (row >= m_filteredIndices.size()))
        return false;

    activateRow(row);
    return true;
}

int QVantaCommandPalette::fuzzyScore(const QString &query, const QVantaCommandItem &item)
{
    const QString trimmed = query.trimmed().toLower();
    if (trimmed.isEmpty())
        return 1;

    const QStringList tokens = trimmed.split(u' ', Qt::SkipEmptyParts);
    if (tokens.isEmpty())
        return 1;

    const QString titleLower = item.title.toLower();
    const QString subtitleLower = item.subtitle.toLower();
    const QString categoryLower = item.category.toLower();
    const QString keywordsLower = item.keywords.toLower();

    int totalScore = 0;
    for (const QString &token : tokens)
    {
        int best = scoreTokenAgainstField(token, titleLower, 3);
        best = std::max(best, scoreTokenAgainstField(token, categoryLower, 2));
        best = std::max(best, scoreTokenAgainstField(token, subtitleLower, 2));
        best = std::max(best, scoreTokenAgainstField(token, keywordsLower, 1));

        if (best < 0)
            return -1;
        totalScore += best;
    }

    return totalScore;
}

bool QVantaCommandPalette::eventFilter(QObject *watched, QEvent *event)
{
    if ((watched == m_searchEdit) && (event->type() == QEvent::KeyPress))
    {
        const auto *keyEvent = static_cast<QKeyEvent *>(event);
        switch (keyEvent->key())
        {
        case Qt::Key_Down:
            moveSelection(1);
            return true;
        case Qt::Key_Up:
            moveSelection(-1);
            return true;
        case Qt::Key_PageDown:
            moveSelection(5);
            return true;
        case Qt::Key_PageUp:
            moveSelection(-5);
            return true;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            triggerSelected();
            return true;
        case Qt::Key_Escape:
            reject();
            return true;
        default:
            break;
        }
    }

    return QDialog::eventFilter(watched, event);
}

void QVantaCommandPalette::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape)
    {
        reject();
        return;
    }

    QDialog::keyPressEvent(event);
}

void QVantaCommandPalette::paintEvent([[maybe_unused]] QPaintEvent *event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const auto *engine = QVantaThemeEngine::instance();
    const bool builtIn = engine && engine->isBuiltInThemeActive();
    const QColor cardBg = builtIn ? engine->activePreset().cardElevated : palette().color(QPalette::Window);
    const QColor borderCol = builtIn ? engine->activePreset().border : palette().color(QPalette::Mid);
    const QColor accentCol = builtIn ? engine->activePreset().accent : palette().color(QPalette::Highlight);
    const bool isDark = builtIn ? engine->activePreset().isDark : true;

    const QRectF shellRect = QRectF(rect()).adjusted(8.5, 8.5, -8.5, -8.5);

    // Soft outer elevation ring
    for (int i = 3; i >= 1; --i)
    {
        QColor shadowCol = isDark ? QColor(0, 0, 0) : QColor(15, 23, 42);
        shadowCol.setAlpha(isDark ? (26 - (i * 6)) : (18 - (i * 4)));
        painter.setPen(Qt::NoPen);
        painter.setBrush(shadowCol);
        painter.drawRoundedRect(shellRect.adjusted(-i * 2.0, -i * 1.5 + 1.0, i * 2.0, i * 2.5), 14.0 + i, 14.0 + i);
    }

    // Subtle accent halo border + elevated card surface
    QColor rimCol = accentCol;
    rimCol.setAlpha(isDark ? 95 : 70);
    painter.setPen(QPen(rimCol, 1.5));
    painter.setBrush(cardBg);
    painter.drawRoundedRect(shellRect, 14.0, 14.0);

    painter.setPen(QPen(borderCol, 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(shellRect.adjusted(0.5, 0.5, -0.5, -0.5), 13.5, 13.5);
}

void QVantaCommandPalette::rebuildFilteredList()
{
    const QString query = m_searchEdit->text();

    struct ScoredEntry
    {
        int index;
        int score;
    };

    QList<ScoredEntry> matches;
    matches.reserve(m_allItems.size());

    for (int i = 0; i < m_allItems.size(); ++i)
    {
        const int score = fuzzyScore(query, m_allItems.at(i));
        if (score >= 0)
            matches.append({i, score});
    }

    if (!query.trimmed().isEmpty())
    {
        std::ranges::stable_sort(matches, [](const ScoredEntry &a, const ScoredEntry &b)
        {
            return a.score > b.score;
        });
    }

    m_filteredIndices.clear();
    m_listWidget->clear();
    m_filteredIndices.reserve(matches.size());

    for (const ScoredEntry &entry : matches)
    {
        const QVantaCommandItem &cmd = m_allItems.at(entry.index);
        m_filteredIndices.append(entry.index);

        auto *rowItem = new QListWidgetItem(m_listWidget);
        rowItem->setData(TitleRole, cmd.title);
        rowItem->setData(SubtitleRole, cmd.subtitle);
        rowItem->setData(CategoryRole, cmd.category);
        rowItem->setData(ShortcutRole, cmd.shortcut);
        rowItem->setData(SwatchPrimaryRole, cmd.swatchColor);
        rowItem->setData(SwatchSecondaryRole, cmd.secondarySwatchColor);
        rowItem->setData(SourceIndexRole, entry.index);
    }

    const bool hasMatches = !m_filteredIndices.isEmpty();
    m_listWidget->setVisible(hasMatches);
    m_emptyLabel->setVisible(!hasMatches);
    if (hasMatches)
        m_listWidget->setCurrentRow(0);

    m_footerCountLabel->setText(tr("%n item(s)", "", static_cast<int>(m_filteredIndices.size())));
}

void QVantaCommandPalette::moveSelection(const int delta)
{
    const int count = m_listWidget->count();
    if (count <= 0)
        return;

    int nextRow = m_listWidget->currentRow() + delta;
    if (nextRow < 0)
        nextRow = count - 1;
    else if (nextRow >= count)
        nextRow = 0;

    m_listWidget->setCurrentRow(nextRow);
    m_listWidget->scrollToItem(m_listWidget->currentItem());
}

void QVantaCommandPalette::activateRow(const int row)
{
    if ((row < 0) || (row >= m_filteredIndices.size()))
        return;

    const int sourceIdx = m_filteredIndices.at(row);
    const auto callback = m_allItems.at(sourceIdx).execute;
    accept();
    if (callback)
        callback();
}

void QVantaCommandPalette::refreshTheme()
{
    const auto *engine = QVantaThemeEngine::instance();
    const bool builtIn = engine && engine->isBuiltInThemeActive();
    const QColor textPrimary = builtIn ? engine->activePreset().textPrimary : palette().color(QPalette::Text);
    const QColor textSecondary = builtIn ? engine->activePreset().textSecondary : palette().color(QPalette::PlaceholderText);
    const QColor textMuted = builtIn ? engine->activePreset().textMuted : palette().color(QPalette::PlaceholderText);
    const QColor cardBg = builtIn ? engine->activePreset().card : palette().color(QPalette::Base);
    const QColor borderCol = builtIn ? engine->activePreset().border : palette().color(QPalette::Mid);
    const QColor dividerCol = builtIn ? engine->activePreset().borderSubtle : palette().color(QPalette::Mid);

    QPixmap searchPm;
    if (const auto *themeManager = UIThemeManager::instance())
        searchPm = themeManager->getScaledPixmap(u"edit-find"_s, 16);

    if (searchPm.isNull())
    {
        const qreal dpr = std::max<qreal>(1.0, devicePixelRatioF());
        searchPm = QPixmap(static_cast<int>(18 * dpr), static_cast<int>(18 * dpr));
        searchPm.setDevicePixelRatio(dpr);
        searchPm.fill(Qt::transparent);
        QPainter sp(&searchPm);
        sp.setRenderHint(QPainter::Antialiasing, true);
        sp.setPen(QPen(textSecondary, 1.7, Qt::SolidLine, Qt::RoundCap));
        sp.setBrush(Qt::NoBrush);
        sp.drawEllipse(QRectF(2.5, 2.5, 9.5, 9.5));
        sp.drawLine(QPointF(10.8, 10.8), QPointF(15.3, 15.3));
        sp.end();
    }
    m_searchIconLabel->setPixmap(searchPm);

    m_searchEdit->setStyleSheet(u"QLineEdit { background: transparent; border: none; color: %1; padding: 2px 0px; }"_s
        .arg(textPrimary.name(QColor::HexRgb)));
    m_escBadgeLabel->setStyleSheet(u"QLabel { background-color: %1; color: %2; border: 1px solid %3; border-radius: 5px; padding: 2px 6px; }"_s
        .arg(cardBg.name(QColor::HexRgb), textSecondary.name(QColor::HexRgb), borderCol.name(QColor::HexRgb)));
    m_listWidget->setStyleSheet(u"QListWidget { background: transparent; border: none; padding: 4px 0px; outline: 0; }"_s);
    m_emptyLabel->setStyleSheet(u"QLabel { background: transparent; color: %1; padding: 24px; }"_s
        .arg(textMuted.name(QColor::HexRgb)));
    m_footerHintLabel->setStyleSheet(u"QLabel { background: transparent; color: %1; }"_s
        .arg(textMuted.name(QColor::HexRgb)));
    m_footerCountLabel->setStyleSheet(u"QLabel { background: transparent; color: %1; }"_s
        .arg(textSecondary.name(QColor::HexRgb)));

    for (QFrame *divider : findChildren<QFrame *>(u"qvantaPaletteDivider"_s))
        divider->setStyleSheet(u"QFrame { background-color: %1; border: none; }"_s.arg(dividerCol.name(QColor::HexRgb)));

    m_listWidget->viewport()->update();
    update();
}
