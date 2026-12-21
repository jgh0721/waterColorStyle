#include "fmstyle/Glyphs.h"

#include "fmstyle/ThemeColors.h"
#include "fmstyle/ThemeManager.h"

#include <QCache>
#include <QIconEngine>
#include <QPainter>
#include <QPixmap>
#include <QPointer>
#include <QSvgRenderer>
#include <QWidget>

#include <array>

using namespace Qt::StringLiterals;

namespace fm::style {

namespace {

// %1 = 첫 번째 색, %2 = 두 번째 색. 선 아이콘은 <g>의 stroke가 %1이다.
struct Def
{
    int viewBox;
    const char *body;
};

constexpr const char kFolderPath[] =
    "M1.5 4.2c0-.9.7-1.6 1.6-1.6h3.2l1.6 1.6h5c.9 0 1.6.7 1.6 1.6v6.4c0 .9-.7 1.6-1.6 1.6H3.1c-.9 0-1.6-.7-1.6-1.6z";

#define FM_STROKE(width) "<g fill='none' stroke='%1' stroke-width='" width "' stroke-linecap='round' stroke-linejoin='round'>"

const std::array<Def, std::size_t(Glyph::Count)> &defs()
{
    static const std::array<Def, std::size_t(Glyph::Count)> table{{
        {16, ""},  // None
        {16, "<rect x='1' y='2.5' width='6.2' height='11' rx='1.6' fill='%1'/>"
             "<rect x='8.8' y='2.5' width='6.2' height='11' rx='1.6' fill='%2'/>"},
        {16, "<path d='M8 1.2l5.8 2.1v4.3c0 3.4-2.4 6-5.8 7.2-3.4-1.2-5.8-3.8-5.8-7.2V3.3z' fill='%1'/>"
             "<path d='M8 1.2v13.6c3.4-1.2 5.8-3.8 5.8-7.2V3.3z' fill='%2'/>"},
        {16, FM_STROKE("1.3") "<rect x='5' y='5' width='8.5' height='8.5' rx='1.5'/>"
             "<path d='M11 5V3.5A1.5 1.5 0 0 0 9.5 2h-6A1.5 1.5 0 0 0 2 3.5v6A1.5 1.5 0 0 0 3.5 11H5'/></g>"},
        {16, FM_STROKE("1.3") "<path d='M10.5 2.5l3 3L5.5 13.5H2.5v-3z'/><path d='M9 4l3 3'/></g>"},
        {16, FM_STROKE("1.3") "<path d='M2.5 4h11M6 4V2.5h4V4M4 4l.7 9.5h6.6L12 4'/><path d='M6.8 6.5v4.5M9.2 6.5v4.5'/></g>"},
        {16, FM_STROKE("1.3") "<path d='M3.5 1.5h5.6l3.4 3.4v9.6h-9z'/><path d='M8 7v5M5.5 9.5h5'/></g>"},
        {16, nullptr},  // NewFolder — 폴더 경로를 끼워 만든다(아래)
        {16, FM_STROKE("1.6") "<path d='M5.5 3.5v9M10.5 3.5v9'/></g>"},
        {16, "<path d='M5 3l8 5-8 5z' fill='%1'/>"},
        {16, FM_STROKE("1.4") "<circle cx='8' cy='8' r='6'/><path d='M8 4.5V8l2.5 1.5'/></g>"},
        {16, "<g fill='%1'><circle cx='3.5' cy='8' r='1.2'/><circle cx='8' cy='8' r='1.2'/><circle cx='12.5' cy='8' r='1.2'/></g>"},
        {16, FM_STROKE("1.4") "<path d='M2.5 8h11M9.5 4l4 4-4 4'/></g>"},
        {16, FM_STROKE("2") "<path d='M3 8.5l3 3 7-7'/></g>"},
        {16, FM_STROKE("1.4") "<circle cx='8' cy='8' r='6.5'/><path d='M8 7.5v3.5M8 5v.2'/></g>"},
        {16, FM_STROKE("1.4") "<path d='M8 2L14.5 13.5h-13z'/><path d='M8 6.5v3.2M8 11.4v.2'/></g>"},
        {16, FM_STROKE("1.2") "<path d='M3.5 1.5h5.6l3.4 3.4v9.6h-9z'/><path d='M9 1.6v3.4h3.4'/></g>"
             "<rect x='5' y='8.6' width='6' height='3.6' rx='0.6' fill='%2'/>"},
        {16, nullptr},  // Folder
        {16, nullptr},  // FolderOutline
        {12, FM_STROKE("1.6") "<path d='M6 2v8M2 6h8'/></g>"},
        {10, FM_STROKE("1.3") "<path d='M2.5 4L5 6.5L7.5 4'/></g>"},
        {12, FM_STROKE("1.4") "<path d='M3 7.5L6 4.5L9 7.5'/></g>"},
        {16, FM_STROKE("1.4") "<path d='M5.5 3L2.5 6l3 3'/><path d='M2.5 6h7a4 4 0 0 1 0 8h-2'/></g>"},
        {16, FM_STROKE("1.4") "<path d='M4 3v5a2 2 0 0 0 2 2h7M10.5 7.5L13 10l-2.5 2.5'/></g>"},
        {10, "<g fill='none' stroke='%1' stroke-width='1'><path d='M0.5 0.5l9 9M9.5 0.5l-9 9'/></g>"},
        // 메인 창 도구 모음(선 1.4) · 찾기(1.5) · 드라이브(1.3) · 경로 꺾쇠(1.3) · 보기 세그먼트(1.4)
        {16, FM_STROKE("1.4") "<path d='M10 3L5 8l5 5'/></g>"},
        {16, FM_STROKE("1.4") "<path d='M6 3l5 5-5 5'/></g>"},
        {16, FM_STROKE("1.4") "<path d='M8 13V3.5M4.5 7L8 3.5L11.5 7'/></g>"},
        {16, FM_STROKE("1.4") "<path d='M13 8a5 5 0 1 1-1.5-3.6'/><path d='M13 2.5V5h-2.5'/></g>"},
        {16, FM_STROKE("1.4") "<path d='M2 8h9.5M8.5 4.5L12 8l-3.5 3.5'/><path d='M14 3v10'/></g>"},
        {16, FM_STROKE("1.4") "<path d='M2 3.5h7M2 7h5M2 10.5h3.5'/><path d='M11.5 6.5l2 2L9 13H7v-2z'/></g>"},
        {16, FM_STROKE("1.5") "<circle cx='7' cy='7' r='4.5'/><path d='M10.5 10.5L14 14'/></g>"},
        {16, FM_STROKE("1.3") "<rect x='1.5' y='4.5' width='13' height='7' rx='1.5'/></g>"
             "<circle cx='11.5' cy='8' r='0.9' fill='%1'/>"},
        {12, FM_STROKE("1.3") "<path d='M4.5 2.5L8 6L4.5 9.5'/></g>"},
        {16, FM_STROKE("1.4") "<path d='M2.5 4h11M2.5 8h11M2.5 12h11'/></g>"},
        {16, FM_STROKE("1.4") "<path d='M2.5 3h11M2.5 6h6.5M2.5 10h11M2.5 13h6.5'/></g>"},
        {16, FM_STROKE("1.4") "<rect x='2' y='2' width='5' height='5' rx='1'/><rect x='9' y='2' width='5' height='5' rx='1'/>"
             "<rect x='2' y='9' width='5' height='5' rx='1'/><rect x='9' y='9' width='5' height='5' rx='1'/></g>"},
        // 권한 대화상자: 자물쇠 · 열쇠 구멍 자물쇠
        {16, FM_STROKE("1.4") "<rect x='3' y='7' width='10' height='7' rx='1.5'/><path d='M5.5 7V5a2.5 2.5 0 0 1 5 0v2'/></g>"},
        {16, FM_STROKE("1.3") "<rect x='3' y='7' width='10' height='7' rx='1.5'/><path d='M5.5 7V5a2.5 2.5 0 0 1 5 0v2'/>"
             "<path d='M8 9.5v2'/></g>"},
        // 패널 탭 위치 종류: 네트워크 위치 — 화면(드라이브와 같은 선 1.3) + 받침
        {16, FM_STROKE("1.3") "<rect x='2' y='2.5' width='12' height='7' rx='1.6'/><path d='M8 9.5v3M4 13.5h8'/></g>"},
        {16, "<path d='M2 2.5h5.5l6.5 6.5-5 5-6.5-6.5z' fill='#DCE6F7' stroke='#2F63BD' stroke-width='1.2'/><circle cx='5' cy='5.3' r='1.2' fill='#2F63BD'/>"},
        {16, "<path d='M2.5 2.5h9l2 2v9h-11z' fill='#fff' stroke='#45443B'/><rect x='5' y='2.5' width='5' height='3.5' fill='#2F63BD'/><rect x='4.5' y='9' width='7' height='4.5' fill='#E3E2D8' stroke='#45443B' stroke-width='.7'/>"},
        {16, "<path d='M2 5h10l-2.5-2.5M14 11H4l2.5 2.5' fill='none' stroke='#7B4FC2' stroke-width='1.4'/>"},
        {16, "<path d='M4 3v10M7 6h7M7 10h7M2.5 4.5L4 3' fill='none' stroke='#45443B' stroke-width='1.3'/>"},
        {16, "<rect x='2.5' y='1.5' width='11' height='13' rx='1.5' fill='#fff' stroke='#8C8B7C'/><path d='M7 11.5V5.5l4-1v5.5' fill='none' stroke='#7B4FC2' stroke-width='1.2'/><circle cx='6' cy='11.5' r='1.4' fill='#7B4FC2'/><circle cx='10' cy='10' r='1.4' fill='#7B4FC2'/>"},
        {16, "<rect x='1.5' y='2.5' width='13' height='11' rx='1.5' fill='#fff' stroke='#8C8B7C'/><path d='M3 12l3.5-4 2.5 3 1.5-1.5L13 12z' fill='#3E7FA0'/><circle cx='11' cy='5.5' r='1.3' fill='#E0A21C'/>"},
        {16, "<rect x='1.5' y='3' width='13' height='10' rx='1.5' fill='#fff' stroke='#8C8B7C'/><path d='M6.5 5.8v4.4L10.5 8z' fill='#C2452F'/>"},
        {16, "<path d='M8 3.5 14 12H2z' fill='%1'/>"},
        {16, "<path d='M8 12.5 14 4H2z' fill='%1'/>"},
        {16, FM_STROKE("1.4") "<circle cx='8' cy='8' r='6.6'/><path d='m4.8 8 2.1 2.1 4.3-4.4'/></g>"},
        {16, FM_STROKE("1.4") "<path d='M8 2.5l1.7 3.5 3.8.5-2.8 2.7.7 3.8L8 11.2 4.6 13l.7-3.8L2.5 6.5l3.8-.5z'/></g>"},
        {16, FM_STROKE("1.4") "<path d='M7 2.5l1.5 3.1 3.3.4-2.4 2.3.6 3.3L7 10.1 4 11.6l.6-3.3-2.4-2.3 3.3-.4zM12.5 10v4M10.5 12h4'/></g>"},
        {16, FM_STROKE("1.3") "<path d='M2 3h12l-4.5 5.2V13l-3-1.5V8.2z'/></g>"},
        {16, FM_STROKE("1.3") "<path d='M1.5 8s2.5-4.5 6.5-4.5S14.5 8 14.5 8 12 12.5 8 12.5 1.5 8 1.5 8z'/><circle cx='8' cy='8' r='2'/></g>"},
    }};
    return table;
}

#undef FM_STROKE

QString bodyOf(Glyph glyph)
{
    switch (glyph) {
    case Glyph::NewFolder:
        return u"<g fill='none' stroke='%1' stroke-width='1.3' stroke-linecap='round' stroke-linejoin='round'>"
               "<path d='"_s + QLatin1StringView(kFolderPath) + u"'/><path d='M8 6.5v4.5M5.8 8.7h4.4'/></g>"_s;
    case Glyph::Folder:
        return u"<path d='"_s + QLatin1StringView(kFolderPath) + u"' fill='%1'/>"_s;
    case Glyph::FolderOutline:
        return u"<path d='"_s + QLatin1StringView(kFolderPath)
             + u"' fill='none' stroke='%1' stroke-width='1.3' stroke-linejoin='round'/>"_s;
    default:
        return QString::fromLatin1(defs()[std::size_t(glyph)].body);
    }
}

QColor defaultSecondary(Glyph glyph, const QColor &primary)
{
    QColor c = primary;
    if (glyph == Glyph::App)
        c.setAlphaF(primary.alphaF() * 0.5);
    return c;
}

// QtSvg(SVG Tiny 1.2)는 rgba()를 읽지 않으므로 #rrggbb + *-opacity 속성으로 바꿔 넣는다.
void putColor(QString &svg, const QString &slot, const QColor &c)
{
    const QString hex = c.name(QColor::HexRgb);
    const QString alpha = QString::number(c.alphaF(), 'f', 3);
    for (const QString attr : {u"fill"_s, u"stroke"_s})
        svg.replace(u"%1='%2'"_s.arg(attr, slot), u"%1='%2' %1-opacity='%3'"_s.arg(attr, hex, alpha));
}

QSvgRenderer *renderer(Glyph glyph, const QColor &primary, const QColor &secondary)
{
    static QCache<QString, QSvgRenderer> cache(256);
    const QString key = u"%1|%2|%3"_s.arg(int(glyph)).arg(primary.rgba()).arg(secondary.rgba());
    if (QSvgRenderer *r = cache.object(key))
        return r;
    const int vb = glyphViewBox(glyph);
    QString body = bodyOf(glyph);
    putColor(body, u"%1"_s, primary);
    putColor(body, u"%2"_s, secondary);
    const QString svg = u"<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 %1 %1'>"_s.arg(vb) + body + u"</svg>"_s;
    auto *r = new QSvgRenderer(svg.toUtf8());
    cache.insert(key, r);
    return r;
}

} // namespace

int glyphViewBox(Glyph glyph) noexcept
{
    if (glyph == Glyph::Count)
        return 16;
    return defs()[std::size_t(glyph)].viewBox;
}

void paintGlyph(QPainter *painter, Glyph glyph, const QRectF &rect, const QColor &primary, const QColor &secondary)
{
    if (glyph == Glyph::None || glyph == Glyph::Count || !painter)
        return;
    const QColor second = secondary.isValid() ? secondary : defaultSecondary(glyph, primary);
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    renderer(glyph, primary, second)->render(painter, rect);
    painter->restore();
}

QIcon glyphIcon(Glyph glyph, const QColor &primary, int px, const QColor &secondary)
{
    QIcon icon;
    if (glyph == Glyph::None || glyph == Glyph::Count)
        return icon;
    for (const qreal dpr : {1.0, 2.0}) {
        QPixmap pm(QSize(px, px) * dpr);
        pm.setDevicePixelRatio(dpr);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        paintGlyph(&p, glyph, QRectF(0, 0, px, px), primary, secondary);
        p.end();
        icon.addPixmap(pm);
    }
    return icon;
}

QIcon glyphIcon(Glyph glyph, const GlyphStateColors &colors, int px)
{
    QIcon icon;
    if (glyph == Glyph::None || glyph == Glyph::Count)
        return icon;
    auto add = [&](const QColor &color, QIcon::Mode mode, QIcon::State state) {
        if (!color.isValid())
            return;
        for (const qreal dpr : {1.0, 2.0}) {
            QPixmap pm(QSize(px, px) * dpr);
            pm.setDevicePixelRatio(dpr);
            pm.fill(Qt::transparent);
            QPainter p(&pm);
            paintGlyph(&p, glyph, QRectF(0, 0, px, px), color);
            p.end();
            icon.addPixmap(pm, mode, state);
        }
    };
    add(colors.normal, QIcon::Normal, QIcon::Off);
    add(colors.active, QIcon::Active, QIcon::Off);
    add(colors.disabled, QIcon::Disabled, QIcon::Off);
    add(colors.on, QIcon::Normal, QIcon::On);
    add(colors.on, QIcon::Active, QIcon::On);
    return icon;
}

QIcon shieldIcon(const ThemeColors &colors, int px)
{
    return glyphIcon(Glyph::Shield, colors[Token::Shield], px, colors[Token::Shield2]);
}

namespace {

/// 그릴 때 위젯(없으면 앱)의 테마 색을 읽는 글리프 아이콘.
class ThemedGlyphEngine final : public QIconEngine
{
public:
    /// Ui: 메뉴 · 도구 단추(보통 Fg2 · 마우스 올림 Fg). Tab: 패널 탭(비활성 Fg3 · 선택 Fg2 · 폴더는 --folder).
    enum class Palette : std::uint8_t { Ui, Tab };

    ThemedGlyphEngine(Glyph glyph, const QWidget *widget, Palette palette = Palette::Ui)
        : m_glyph(glyph)
        , m_widget(const_cast<QWidget *>(widget))
        , m_hasWidget(widget != nullptr)
        , m_palette(palette)
    {
    }

    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State state) override
    {
        const ThemeColors &tc = m_hasWidget && m_widget ? themeColorsFor(m_widget) : ThemeManager::instance().colors();
        if (m_glyph == Glyph::Shield) {
            paintGlyph(painter, m_glyph, QRectF(rect), tc[Token::Shield], tc[Token::Shield2]);
            return;
        }
        if (m_palette == Palette::Tab) {
            const QColor color = m_glyph == Glyph::Folder   ? tc[Token::Folder]
                               : mode == QIcon::Disabled    ? tc[Token::Fg3]
                               : state == QIcon::On         ? tc[Token::Fg2]
                                                            : tc[Token::Fg3];
            paintGlyph(painter, m_glyph, QRectF(rect), color);
            return;
        }
        const QColor color = mode == QIcon::Disabled                              ? tc[Token::Fg3]
                           : (mode == QIcon::Active || mode == QIcon::Selected) ? tc[Token::Fg]
                                                                                 : tc[Token::Fg2];
        paintGlyph(painter, m_glyph, QRectF(rect), color);
    }

    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override
    {
        return scaledPixmap(size, mode, state, 1.0);
    }

    QPixmap scaledPixmap(const QSize &size, QIcon::Mode mode, QIcon::State state, qreal scale) override
    {
        QPixmap pm(QSize(qRound(size.width() * scale), qRound(size.height() * scale)));
        pm.setDevicePixelRatio(scale);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        paint(&p, QRect(QPoint(0, 0), size), mode, state);
        return pm;
    }

    QIconEngine *clone() const override { return new ThemedGlyphEngine(*this); }
    QString key() const override { return u"fm.glyph"_s; }

private:
    Glyph m_glyph;
    QPointer<QWidget> m_widget;
    bool m_hasWidget;
    Palette m_palette;
};

} // namespace

QIcon themedGlyphIcon(Glyph glyph, const QWidget *widget)
{
    if (glyph == Glyph::None || glyph == Glyph::Count)
        return {};
    return QIcon(new ThemedGlyphEngine(glyph, widget));
}

QIcon tabGlyphIcon(Glyph glyph, const QWidget *widget)
{
    if (glyph == Glyph::None || glyph == Glyph::Count)
        return {};
    return QIcon(new ThemedGlyphEngine(glyph, widget, ThemedGlyphEngine::Palette::Tab));
}

} // namespace fm::style
