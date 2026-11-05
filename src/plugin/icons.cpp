#include "icons.h"

#include <cmath>
#include <functional>
#include <optional>
#include <numbers>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPixmap>
#include <QPolygonF>
#include <QWidget>

#include "contrast.h"

namespace tuxdsk {

namespace {

constexpr int kGrid = 20;
const char* const kIconProperty = "tuxdskIcon";
const char* const kToggleProperty = "tuxdskToggle";

// The outlines: nearly black, or as light as the window in use needs them
// to be to stand out from it.
QColor ink()
{
    return readable(QColor(0x30, 0x30, 0x38), QApplication::palette().color(QPalette::Window), kGraphicContrast + 1.5);
}

// What is drawn on paper, which is light in either look.
const QColor kDarkInk(0x30, 0x30, 0x38);
const QColor kGreen(0x1E, 0x9E, 0x3A);
const QColor kBlue(0x2F, 0x6F, 0xD0);
const QColor kRed(0xC8, 0x30, 0x30);
const QColor kYellow(0xE8, 0xB0, 0x20);
const QColor kPaper(0xF4, 0xF4, 0xF0);

QPen outline(const QColor& colour = ink(), qreal width = 1.4)
{
    QPen pen(colour, width);
    pen.setJoinStyle(Qt::RoundJoin);
    pen.setCapStyle(Qt::RoundCap);
    return pen;
}

void arrow(QPainter& p, QPointF from, QPointF to, const QColor& colour)
{
    p.setPen(outline(colour, 1.8));
    p.drawLine(from, to);
    const qreal angle = std::atan2(to.y() - from.y(), to.x() - from.x());
    for (const qreal side : {-1.0, 1.0}) {
        const qreal a = angle + std::numbers::pi + side * 0.6;
        p.drawLine(to, to + QPointF(std::cos(a), std::sin(a)) * 3.5);
    }
}

// A 3-inch disc, 12 by 16 at (x, y): its case, its shutter at the top and
// its label below.
void disc(QPainter& p, qreal x, qreal y, qreal scale, const QColor& body)
{
    p.save();
    p.translate(x, y);
    p.scale(scale, scale);
    p.setPen(outline());
    p.setBrush(body);
    p.drawRoundedRect(QRectF(0, 0, 12, 16), 1, 1);
    p.setBrush(QColor(0xB8, 0xBC, 0xC4));
    p.drawRect(QRectF(3, 0, 6, 5));
    p.setBrush(kPaper);
    p.drawRect(QRectF(2, 8, 8, 6));
    p.restore();
}

// A sheet of paper, its corner folded.
void page(QPainter& p, const QRectF& r, bool lines = true)
{
    const qreal fold = std::min(r.width(), r.height()) * 0.3;
    p.setPen(outline());
    p.setBrush(kPaper);
    p.drawPolygon(QPolygonF({r.topLeft(), {r.right() - fold, r.top()}, {r.right(), r.top() + fold}, r.bottomRight(), r.bottomLeft()}));
    p.drawPolyline(QPolygonF({{r.right() - fold, r.top()}, {r.right() - fold, r.top() + fold}, {r.right(), r.top() + fold}}));
    if (!lines)
        return;
    p.setPen(outline(kDarkInk, 1.1));
    for (qreal y = r.top() + fold + 2.2; y < r.bottom() - 1.5; y += 2.6)
        p.drawLine(QPointF(r.left() + 2, y), QPointF(r.right() - 2, y));
}

// A round badge in a corner: + to make, as the green of what is added.
void plusBadge(QPainter& p, QPointF centre)
{
    p.setPen(outline(kGreen.darker(140), 1.2));
    p.setBrush(kGreen);
    p.drawEllipse(centre, 4.4, 4.4);
    p.setPen(outline(Qt::white, 1.7));
    p.drawLine(centre + QPointF(-2.2, 0), centre + QPointF(2.2, 0));
    p.drawLine(centre + QPointF(0, -2.2), centre + QPointF(0, 2.2));
}

void pencil(QPainter& p, QPointF tip, qreal length)
{
    p.save();
    p.translate(tip);
    p.rotate(-45);
    p.setPen(outline(kDarkInk, 1.1));
    p.setBrush(kYellow);
    p.drawRect(QRectF(3, -1.8, length - 3, 3.6));
    p.setBrush(kPaper);
    p.drawPolygon(QPolygonF({{0, 0}, {3, -1.8}, {3, 1.8}}));
    p.setBrush(kRed);
    p.drawRect(QRectF(length - 1.5, -1.8, 1.5, 3.6));
    p.restore();
}

void circleWithText(QPainter& p, const QString& text)
{
    p.setPen(outline(kBlue.darker(130)));
    p.setBrush(kBlue);
    p.drawEllipse(QPointF(10, 10), 8, 8);
    QFont font = p.font();
    font.setPixelSize(13);
    font.setBold(true);
    p.setFont(font);
    p.setPen(Qt::white);
    p.drawText(QRectF(2, 2.5, 16, 16), Qt::AlignCenter, text);
}

// A drive of the CPC, its letter on its label.
void drive(QPainter& p, QChar letter)
{
    p.setPen(outline());
    p.setBrush(QColor(0x9A, 0xA0, 0xAA));
    p.drawRoundedRect(QRectF(1.5, 3.5, 17, 13), 1.5, 1.5);
    p.setPen(outline(kDarkInk, 1.8));
    p.drawLine(QPointF(4, 6.8), QPointF(16, 6.8));
    p.setPen(outline(kDarkInk, 1.1));
    p.setBrush(kPaper);
    p.drawRoundedRect(QRectF(6, 8.8, 8, 6.4), 1, 1);
    QFont font = p.font();
    font.setPixelSize(7);
    font.setBold(true);
    p.setFont(font);
    p.setPen(kDarkInk);
    p.drawText(QRectF(6, 8.9, 8, 6.4), Qt::AlignCenter, QString(letter));
}

void chevron(QPainter& p, bool right)
{
    p.setPen(outline(ink(), 2.4));
    const qreal x = right ? 7.5 : 12.5;
    const qreal point = right ? 13.5 : 6.5;
    p.drawPolyline(QPolygonF({{x, 4}, {point, 10}, {x, 16}}));
}

void draw(QPainter& p, Icon id)
{
    switch (id) {
    case Icon::NewDisc:
        disc(p, 2, 2, 1, kBlue);
        plusBadge(p, {15, 15});
        break;
    case Icon::OpenDisc:
        // A folder, open, a disc in it.
        p.setPen(outline());
        p.setBrush(kYellow.darker(115));
        p.drawPolygon(QPolygonF({{1.5, 4}, {6.5, 4}, {8.5, 6}, {16.5, 6}, {16.5, 17}, {1.5, 17}}));
        disc(p, 7, 1.5, 0.55, kBlue);
        p.setPen(outline());
        p.setBrush(kYellow);
        p.drawPolygon(QPolygonF({{4.5, 10}, {19, 10}, {16.5, 17}, {1.5, 17}}));
        break;
    case Icon::SaveDisc:
    case Icon::SaveDiscAs:
        // The disc as programs draw "save": its shutter, its label.
        p.setPen(outline());
        p.setBrush(kBlue);
        p.drawPolygon(QPolygonF({{2.5, 2.5}, {14.5, 2.5}, {17.5, 5.5}, {17.5, 17.5}, {2.5, 17.5}}));
        p.setBrush(QColor(0xB8, 0xBC, 0xC4));
        p.drawRect(QRectF(5.5, 2.5, 8, 5));
        p.setBrush(kPaper);
        p.drawRect(QRectF(5, 10.5, 10, 7));
        if (id == Icon::SaveDiscAs)
            pencil(p, {9.5, 19}, 11);
        break;
    case Icon::AddFiles:
        page(p, QRectF(2.5, 1.5, 11, 15));
        plusBadge(p, {14.5, 14.5});
        break;
    case Icon::ImportDisc:
        // Another disc, its files coming out to this one.
        disc(p, 1, 2, 0.8, QColor(0x8A, 0x60, 0xC8));
        page(p, QRectF(12, 7, 7, 10), false);
        arrow(p, {9, 15.5}, {16, 15.5}, kGreen);
        break;
    case Icon::ExportFiles:
        page(p, QRectF(1.5, 1.5, 11, 15));
        arrow(p, {8, 12.5}, {18.5, 12.5}, kBlue);
        break;
    case Icon::ViewFile: {
        // An eye.
        QPainterPath eye;
        eye.moveTo(1.5, 10);
        eye.quadTo(10, 1.5, 18.5, 10);
        eye.quadTo(10, 18.5, 1.5, 10);
        p.setPen(outline());
        p.setBrush(kPaper);
        p.drawPath(eye);
        p.setBrush(kBlue);
        p.drawEllipse(QPointF(10, 10), 3.6, 3.6);
        p.setPen(Qt::NoPen);
        p.setBrush(kDarkInk);
        p.drawEllipse(QPointF(10, 10), 1.5, 1.5);
        break;
    }
    case Icon::Properties: {
        circleWithText(p, QString());
        p.setPen(outline(Qt::white, 2.2));
        p.drawLine(QPointF(10, 9), QPointF(10, 14.5));
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::white);
        p.drawEllipse(QPointF(10, 5.8), 1.4, 1.4);
        break;
    }
    case Icon::Rename:
        // A name, and a pencil writing another.
        p.setPen(outline());
        p.setBrush(kPaper);
        p.drawRoundedRect(QRectF(1.5, 5.5, 17, 9), 1.5, 1.5);
        p.setPen(outline(kDarkInk, 1.1));
        p.drawLine(QPointF(4, 10), QPointF(9, 10));
        pencil(p, {9.5, 16.5}, 12);
        break;
    case Icon::Delete:
        // A bin.
        p.setPen(outline());
        p.drawLine(QPointF(3, 5), QPointF(17, 5));
        p.drawLine(QPointF(8, 5), QPointF(8.5, 2.5));
        p.drawLine(QPointF(8.5, 2.5), QPointF(11.5, 2.5));
        p.drawLine(QPointF(11.5, 2.5), QPointF(12, 5));
        p.setBrush(kRed);
        p.drawPolygon(QPolygonF({{4.5, 5}, {15.5, 5}, {14.5, 18}, {5.5, 18}}));
        p.setPen(outline(Qt::white, 1.2));
        for (const qreal x : {8.0, 10.0, 12.0})
            p.drawLine(QPointF(x, 8), QPointF(x, 15.5));
        break;
    case Icon::DriveA:
        drive(p, QLatin1Char('A'));
        break;
    case Icon::DriveB:
        drive(p, QLatin1Char('B'));
        break;
    case Icon::Run:
        p.setPen(outline(kGreen.darker(130)));
        p.setBrush(kGreen);
        p.drawPolygon(QPolygonF({{5, 3}, {16, 10}, {5, 17}}));
        break;
    case Icon::Directory:
        // A table: its heading, its rows.
        p.setPen(outline());
        p.setBrush(kPaper);
        p.drawRect(QRectF(2, 3, 16, 14));
        p.setBrush(kBlue);
        p.drawRect(QRectF(2, 3, 16, 3.5));
        p.setPen(outline(kDarkInk, 1.0));
        for (const qreal y : {9.5, 12.5, 15.0})
            p.drawLine(QPointF(4, y), QPointF(16, y));
        p.drawLine(QPointF(8, 6.5), QPointF(8, 17));
        break;
    case Icon::Hexadecimal: {
        p.setPen(outline());
        p.setBrush(kPaper);
        p.drawRoundedRect(QRectF(1.5, 3.5, 17, 13), 2, 2);
        QFont font = p.font();
        font.setPixelSize(10);
        font.setBold(true);
        p.setFont(font);
        p.setPen(kBlue.darker(130));
        p.drawText(QRectF(1.5, 3.5, 17, 13), Qt::AlignCenter, QStringLiteral("&FF"));
        break;
    }
    case Icon::Sectors: {
        // A disc's surface: its tracks, and one sector of one.
        p.setPen(outline());
        p.setBrush(kPaper);
        p.drawEllipse(QPointF(10, 10), 8.3, 8.3);
        QPainterPath sector;
        sector.arcMoveTo(QRectF(1.7, 1.7, 16.6, 16.6), 20);
        sector.arcTo(QRectF(1.7, 1.7, 16.6, 16.6), 20, 60);
        sector.arcTo(QRectF(5, 5, 10, 10), 80, -60);
        sector.closeSubpath();
        p.setBrush(kBlue);
        p.drawPath(sector);
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(QPointF(10, 10), 5, 5);
        p.setBrush(ink());
        p.drawEllipse(QPointF(10, 10), 1.4, 1.4);
        break;
    }
    case Icon::CopyRight:
    case Icon::CopyLeft: {
        const bool right = id == Icon::CopyRight;
        const qreal x = right ? 1.5 : 10.5;
        page(p, QRectF(x, 2, 8, 11), false);
        page(p, QRectF(x + 2.5, 5, 8, 11), false);
        arrow(p, {right ? 11.0 : 9.0, 16.5}, {right ? 18.5 : 1.5, 16.5}, kGreen);
        break;
    }
    case Icon::Swap:
        arrow(p, {3, 6.5}, {17, 6.5}, kBlue);
        arrow(p, {17, 13.5}, {3, 13.5}, kGreen);
        break;
    case Icon::Compare:
        page(p, QRectF(1, 3, 7.5, 14));
        page(p, QRectF(11.5, 3, 7.5, 14));
        p.setPen(outline(kBlue, 1.4));
        p.drawLine(QPointF(9.2, 8.8), QPointF(10.8, 8.8));
        p.drawLine(QPointF(9.2, 11.6), QPointF(10.8, 11.6));
        break;
    case Icon::TwoDiscs:
        // A window cut in two, a disc on each side.
        p.setPen(outline());
        p.setBrush(kPaper);
        p.drawRoundedRect(QRectF(1.5, 3, 17, 14), 1.5, 1.5);
        p.drawLine(QPointF(10, 3), QPointF(10, 17));
        disc(p, 3.2, 6, 0.5, kBlue);
        disc(p, 11.7, 6, 0.5, QColor(0x8A, 0x60, 0xC8));
        break;
    case Icon::Settings: {
        // A cog.
        p.setPen(Qt::NoPen);
        p.setBrush(ink());
        p.translate(10, 10);
        for (int tooth = 0; tooth < 8; ++tooth) {
            p.drawRect(QRectF(-1.6, -8.5, 3.2, 4));
            p.rotate(45);
        }
        p.drawEllipse(QPointF(0, 0), 6, 6);
        p.setBrush(kPaper);
        p.drawEllipse(QPointF(0, 0), 2.4, 2.4);
        p.resetTransform();
        break;
    }
    case Icon::About:
        circleWithText(p, QStringLiteral("?"));
        break;
    case Icon::Listing:
        // A program: its line numbers, its lines.
        page(p, QRectF(3, 1.5, 14, 17), false);
        p.setPen(outline(kBlue, 1.3));
        for (const qreal y : {7.0, 10.0, 13.0, 16.0})
            p.drawLine(QPointF(5, y), QPointF(6.5, y));
        p.setPen(outline(kDarkInk, 1.1));
        p.drawLine(QPointF(8.5, 7), QPointF(13, 7));
        p.drawLine(QPointF(8.5, 10), QPointF(14.5, 10));
        p.drawLine(QPointF(8.5, 13), QPointF(12, 13));
        p.drawLine(QPointF(8.5, 16), QPointF(14, 16));
        break;
    case Icon::Source:
        // An assembler's source: labels, and instructions set in.
        page(p, QRectF(3, 1.5, 14, 17), false);
        p.setPen(outline(kRed, 1.3));
        p.drawLine(QPointF(5, 7), QPointF(9, 7));
        p.drawLine(QPointF(5, 13), QPointF(8, 13));
        p.setPen(outline(kBlue, 1.3));
        p.drawLine(QPointF(8, 10), QPointF(14.5, 10));
        p.drawLine(QPointF(8, 16), QPointF(13, 16));
        break;
    case Icon::Disassembly:
        // The Z80: a chip.
        p.setPen(outline());
        for (const qreal y : {5.0, 8.3, 11.7, 15.0}) {
            p.drawLine(QPointF(2, y), QPointF(5, y));
            p.drawLine(QPointF(15, y), QPointF(18, y));
        }
        p.setBrush(QColor(0x50, 0x54, 0x5C));
        p.drawRect(QRectF(5, 2.5, 10, 15));
        p.setBrush(kPaper);
        p.drawEllipse(QPointF(10, 4.8), 1.2, 1.2);
        break;
    case Icon::Screen:
    case Icon::SavePicture:
        // A monitor, a picture on it.
        p.setPen(outline());
        p.setBrush(kBlue);
        p.drawRect(QRectF(id == Icon::Screen ? 2 : 1, 3, id == Icon::Screen ? 16 : 13, 11));
        p.setPen(Qt::NoPen);
        p.setBrush(kGreen);
        p.drawPolygon(QPolygonF({{id == Icon::Screen ? 3.0 : 2.0, 13}, {7.5, 8}, {11, 11.5}, {13, 9.5},
                                 {id == Icon::Screen ? 17.0 : 13.0, 13}}));
        p.setBrush(kYellow);
        p.drawEllipse(QPointF(id == Icon::Screen ? 14.0 : 10.5, 6.5), 1.6, 1.6);
        p.setPen(outline());
        if (id == Icon::Screen) {
            p.drawLine(QPointF(10, 14), QPointF(10, 17));
            p.drawLine(QPointF(6, 17.5), QPointF(14, 17.5));
        } else {
            arrow(p, {9.5, 16.5}, {18.5, 16.5}, kBlue);
        }
        break;
    case Icon::SaveText:
        page(p, QRectF(1.5, 1.5, 11, 15));
        arrow(p, {8, 13}, {18.5, 13}, kBlue);
        break;
    case Icon::SaveWindow:
        // A window of the CPC's drawing programs: its frame, its picture.
        p.setPen(outline());
        p.setBrush(kPaper);
        p.drawRect(QRectF(1.5, 2.5, 12, 10));
        p.setBrush(kBlue);
        p.drawRect(QRectF(1.5, 2.5, 12, 2.5));
        p.setPen(Qt::NoPen);
        p.setBrush(kGreen);
        p.drawPolygon(QPolygonF({{2.5, 12}, {6, 8}, {9, 10.5}, {12.5, 7.5}, {12.5, 12}}));
        arrow(p, {9.5, 16.5}, {18.5, 16.5}, kBlue);
        break;
    case Icon::Previous:
        chevron(p, false);
        break;
    case Icon::Next:
        chevron(p, true);
        break;
    }
}

QIcon rendered(const std::function<void(QPainter&)>& paint, std::initializer_list<int> scales = {1, 2, 3})
{
    QIcon made;
    for (const int scale : scales) {
        QPixmap pixmap(kGrid * scale, kGrid * scale);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setRenderHint(QPainter::TextAntialiasing);
        painter.scale(scale, scale);
        paint(painter);
        painter.end();
        pixmap.setDevicePixelRatio(scale);
        made.addPixmap(pixmap);
    }
    return made;
}

}  // namespace

QIcon icon(Icon id)
{
    return rendered([id](QPainter& p) { draw(p, id); });
}

QIcon toggleIcon(Icon id)
{
    QIcon made = icon(id);
    const QPalette look = QApplication::palette();
    for (const int scale : {1, 2, 3}) {
        QPixmap pixmap(kGrid * scale, kGrid * scale);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.scale(scale, scale);
        painter.save();
        draw(painter, id);
        painter.restore();
        // The tick, in the corner, on a disc of the text's colour.
        const QColor mark = readable(look.color(QPalette::Text), look.color(QPalette::Window));
        painter.setPen(outline(look.color(QPalette::Window), 1.2));
        painter.setBrush(mark);
        painter.drawEllipse(QPointF(15, 15), 4.8, 4.8);
        painter.setPen(outline(look.color(QPalette::Window), 1.8));
        painter.drawPolyline(QPolygonF({{12.6, 15.1}, {14.4, 16.9}, {17.4, 13.3}}));
        painter.end();
        pixmap.setDevicePixelRatio(scale);
        made.addPixmap(pixmap, QIcon::Normal, QIcon::On);
        made.addPixmap(pixmap, QIcon::Active, QIcon::On);
    }
    return made;
}

void setIcon(QAbstractButton* button, Icon id, bool toggle)
{
    button->setProperty(kIconProperty, static_cast<int>(id));
    button->setProperty(kToggleProperty, toggle);
    button->setIcon(toggle ? toggleIcon(id) : icon(id));
}

void setIcon(QAction* action, Icon id, bool toggle)
{
    action->setProperty(kIconProperty, static_cast<int>(id));
    action->setProperty(kToggleProperty, toggle);
    action->setIcon(toggle ? toggleIcon(id) : icon(id));
}

void refreshIcons(QWidget* window)
{
    const auto redraw = [](QObject* object) -> std::optional<QIcon> {
        const QVariant id = object->property(kIconProperty);
        if (!id.isValid())
            return std::nullopt;
        const Icon which = static_cast<Icon>(id.toInt());
        return object->property(kToggleProperty).toBool() ? toggleIcon(which) : icon(which);
    };
    for (QAction* action : window->findChildren<QAction*>())
        if (const auto made = redraw(action))
            action->setIcon(*made);
    for (QAbstractButton* button : window->findChildren<QAbstractButton*>())
        if (const auto made = redraw(button))
            button->setIcon(*made);
}

namespace {

// TuxDSK's own: the case, a corner cut off; the shutter at the top and the
// label under it, two lines on it, the files it lists.
void drawDisc(QPainter& painter)
{
    const QColor colour = ink();
    QPen pen(colour, 1.5);
    pen.setJoinStyle(Qt::MiterJoin);
    painter.setPen(pen);
    painter.drawPolygon(QPolygonF({{3.5, 2.5}, {14.0, 2.5}, {16.5, 5.0}, {16.5, 17.5}, {3.5, 17.5}}));
    painter.drawRect(QRectF(6.5, 2.5, 6.0, 4.5));
    painter.drawRect(QRectF(6.0, 10.5, 8.0, 7.0));
    painter.drawLine(QPointF(8.0, 13.0), QPointF(12.0, 13.0));
    painter.drawLine(QPointF(8.0, 15.2), QPointF(12.0, 15.2));
    painter.setBrush(colour);
    painter.setPen(Qt::NoPen);
    painter.drawRect(QRectF(10.0, 3.5, 1.5, 2.5));
}

}  // namespace

QIcon discIcon()
{
    return rendered(drawDisc, {1, 2, 3, 4});
}

QPixmap discPicture(int size, qreal pixelRatio)
{
    QPixmap pixmap(QSize(size, size) * pixelRatio);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(size * pixelRatio / kGrid, size * pixelRatio / kGrid);
    drawDisc(painter);
    painter.end();
    pixmap.setDevicePixelRatio(pixelRatio);
    return pixmap;
}

}  // namespace tuxdsk
