#include "fmstyle/ThemeManager.h"

#include "fmstyle/FmStyle.h"
#include "fmstyle/PaperFluentChrome.h"
#include "fmstyle/PaperFluentStyle.h"
#include "fmstyle/WatercolorChrome.h"
#include "fmstyle/WatercolorStyle.h"

#include <QApplication>
#include <QEvent>
#include <QFont>
#include <QHash>
#include <QSettings>
#include <QStyleHints>
#include <QWidget>

#include <algorithm>
#include <memory>

#ifdef Q_OS_WIN
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#  include <dwmapi.h>
#endif

using namespace Qt::StringLiterals;

namespace fm::style {

namespace {

// 시안1에는 남색이 없으므로 남색 요청은 다크 칸을 쓴다.
constexpr int variantIndex(Design d, Variant v)
{
    switch (v) {
    case Variant::Light: return 0;
    case Variant::Dark:  return 1;
    case Variant::Navy:  return hasNavyVariant(d) ? 2 : 1;
    }
    return 0;
}

struct ScopeEntry
{
    std::shared_ptr<const ThemeColors> colors;
    bool palette = true;
};

QHash<const QWidget *, ScopeEntry> &scopes()
{
    static QHash<const QWidget *, ScopeEntry> table;
    return table;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// ThemeManager

ThemeManager &ThemeManager::instance()
{
    static ThemeManager manager;
    return manager;
}

ThemeManager::ThemeManager()
{
    // 시스템 구성표는 QApplication이 있어야 읽을 수 있으므로 install()에서 정한다.
    rebuild();
}

void ThemeManager::install(QApplication &app)
{
    if (m_installed)
        return;
    m_installed = true;

    // 목업의 기본 글꼴: 13 px. 픽셀 크기는 장치 독립 픽셀이라 배율에 따라 커진다.
    QFont font = QApplication::font();
    font.setFamilies({u"Segoe UI Variable Text"_s, u"Segoe UI"_s, u"Malgun Gothic"_s,
                      u"Noto Sans CJK KR"_s});
    font.setPixelSize(13);
    QApplication::setFont(font);

    QApplication::setStyle(makeStyle());  // QApplication이 소유
    app.installEventFilter(this);

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this,
            [this](Qt::ColorScheme) {
                if (m_scheme == Scheme::System)
                    apply();
            });
#endif
    apply();
}

void ThemeManager::setDesign(Design design)
{
    if (m_design == design)
        return;
    m_design = design;
    if (m_installed)
        QApplication::setStyle(makeStyle());  // 이전 스타일은 QApplication이 지운다
    apply();
}

void ThemeManager::setScheme(Scheme scheme)
{
    if (m_scheme == scheme)
        return;
    m_scheme = scheme;
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    // 네이티브 대화상자와 제목 표시줄도 같은 구성표를 쓰게 한다.
    // 시스템으로 되돌릴 때 Unknown을 넣어야 colorScheme()이 다시 OS 값을 돌려준다.
    const Qt::ColorScheme qtScheme = scheme == Scheme::Light ? Qt::ColorScheme::Light
                                   : scheme == Scheme::Dark  ? Qt::ColorScheme::Dark
                                                             : Qt::ColorScheme::Unknown;
    QGuiApplication::styleHints()->setColorScheme(qtScheme);
#endif
    apply();
}

void ThemeManager::setDarkTone(DarkTone tone)
{
    if (m_darkTone == tone)
        return;
    m_darkTone = tone;
    apply();
}

void ThemeManager::setUiFontPx(int px)
{
    px = std::clamp(px, 10, 32);
    if (m_uiPx == px) return;
    m_uiPx = px;
    Q_EMIT fontsChanged();
    if (m_installed)
        for (QWidget *w : QApplication::topLevelWidgets()) w->update();
}

void ThemeManager::setMonoFont(const QString &family, int px)
{
    const QString name = family.trimmed().isEmpty() ? u"Cascadia Mono"_s : family.trimmed();
    px = std::clamp(px, 8, 32);
    if (m_monoFamily == name && m_monoPx == px)
        return;
    m_monoFamily = name;
    m_monoPx = px;
    if (m_installed) {
        for (QWidget *w : QApplication::topLevelWidgets())
            w->update();  // 그리기 때 monoFont()를 고르는 곳
    }
    Q_EMIT fontsChanged();
}

void ThemeManager::setAlwaysShowMnemonics(bool on)
{
    if (m_alwaysMnemonics == on)
        return;
    m_alwaysMnemonics = on;
    if (!m_installed)
        return;
    // 다른 프록시 스타일이 감쌀 수 있다(Qtitan 그리드는 앱 스타일을 CommonStyle로 감싼다) — 사슬을 따라간다.
    for (QStyle *s = QApplication::style(); s;) {
        if (auto *fm = qobject_cast<FmStyle *>(s)) {
            fm->setAlwaysShowMnemonics(on);
            break;
        }
        if (auto *wc = qobject_cast<WatercolorStyle *>(s)) {
            wc->setAlwaysShowMnemonics(on);
            break;
        }
        auto *proxy = qobject_cast<QProxyStyle *>(s);
        s = proxy ? proxy->baseStyle() : nullptr;
    }
}

QStyle *ThemeManager::makeStyle() const
{
    QStyle *style = createStyle(m_design);
    if (auto *fm = qobject_cast<FmStyle *>(style))
        fm->setAlwaysShowMnemonics(m_alwaysMnemonics);
    else if (auto *wc = qobject_cast<WatercolorStyle *>(style))
        wc->setAlwaysShowMnemonics(m_alwaysMnemonics);
    return style;
}

const ThemeColors &ThemeManager::colors(Design design, Variant variant) const noexcept
{
    return m_colors[designIndex(design)][variantIndex(design, variant)];
}

void ThemeManager::setSeeds(const ThemeSeeds &seeds)
{
    if (m_seeds == seeds)
        return;
    m_seeds = seeds;
    rebuild();
    apply();
}

void ThemeManager::setOverride(Variant variant, Token token, std::optional<QColor> color)
{
    setOverride(m_design, variant, token, std::move(color));
}

void ThemeManager::setOverride(Design design, Variant variant, Token token, std::optional<QColor> color)
{
    m_overrides[designIndex(design)][variantIndex(design, variant)][indexOf(token)] = std::move(color);
    rebuild();
    apply();
}

void ThemeManager::clearOverrides()
{
    for (auto &perDesign : m_overrides) {
        for (auto &table : perDesign)
            table = {};
    }
    rebuild();
    apply();
}

const TokenOverrides &ThemeManager::overrides(Design design, Variant variant) const noexcept
{
    return m_overrides[designIndex(design)][variantIndex(design, variant)];
}

void ThemeManager::setDarkTitleBar(bool on)
{
    if (m_darkTitleBar == on)
        return;
    m_darkTitleBar = on;
    if (m_installed) {
        const auto windows = QApplication::topLevelWidgets();
        for (QWidget *w : windows)
            applyTitleBar(w);
    }
}

void ThemeManager::setColoredTitleBar(bool on)
{
    if (m_coloredTitleBar == on)
        return;
    m_coloredTitleBar = on;
    if (m_installed) {
        const auto windows = QApplication::topLevelWidgets();
        for (QWidget *w : windows)
            applyTitleBar(w);
    }
}

void ThemeManager::rebuild()
{
    ThemeSeeds seeds = m_seeds;
    if (seeds.useSystemAccent) {
        if (const auto accent = systemAccent())
            seeds.accent = *accent;
    }
    for (const Design d : {Design::Standard, Design::Watercolor, Design::PaperFluent}) {
        for (const Variant v : {Variant::Light, Variant::Dark, Variant::Navy}) {
            if (!hasNavyVariant(d) && v == Variant::Navy)
                continue;  // 다크 칸을 같이 쓴다(variantIndex)
            const int vi = variantIndex(d, v);
            m_colors[designIndex(d)][vi] = deriveColors(v, seeds, m_overrides[designIndex(d)][vi], d);
        }
    }
}

ColorScheme ThemeManager::colorScheme() const
{
    ColorScheme scheme;
    scheme.id = m_schemeId;
    scheme.name = m_schemeName;
    scheme.seeds = m_seeds;
    for (std::size_t d = 0; d < kDesignCount; ++d) {
        for (std::size_t v = 0; v < kVariantCount; ++v)
            scheme.overrides[d][v] = m_overrides[d][v];
    }
    return scheme;
}

void ThemeManager::setColorScheme(const ColorScheme &scheme)
{
    m_schemeId = scheme.id;
    m_schemeName = scheme.name;
    bool same = m_seeds == scheme.seeds;
    for (std::size_t d = 0; d < kDesignCount; ++d) {
        for (std::size_t v = 0; v < kVariantCount; ++v) {
            same = same && m_overrides[d][v] == scheme.overrides[d][v];
            m_overrides[d][v] = scheme.overrides[d][v];
        }
    }
    if (same)
        return;
    m_seeds = scheme.seeds;
    rebuild();
    apply();
}

std::optional<QColor> ThemeManager::systemAccent()
{
#ifdef Q_OS_WIN
    // DWM AccentColor = 0xAABBGGRR
    const QSettings dwm(u"HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\DWM"_s, QSettings::NativeFormat);
    bool ok = false;
    const uint value = dwm.value(u"AccentColor"_s).toUInt(&ok);
    if (ok && value != 0)
        return QColor(int(value & 0xFF), int((value >> 8) & 0xFF), int((value >> 16) & 0xFF));
#endif
    return std::nullopt;
}

ThemeManager::Batch::Batch(ThemeManager &manager)
    : m_manager(manager)
{
    ++m_manager.m_batch;
}

ThemeManager::Batch::~Batch()
{
    if (--m_manager.m_batch == 0 && m_manager.m_batchDirty) {
        m_manager.m_batchDirty = false;
        m_manager.apply();
    }
}

void ThemeManager::apply()
{
    if (m_batch > 0) {
        m_batchDirty = true;
        return;
    }
    const Variant base = m_scheme == Scheme::Light ? Variant::Light
                       : m_scheme == Scheme::Dark  ? Variant::Dark
                                                   : systemVariant();
    // 남색은 시안2 · 시안3 전용 — 시안1로 바꾸면 다크로, 다시 돌아오면 남색으로 돌아간다.
    m_effective = isDarkVariant(base) && hasNavyVariant(m_design) && m_darkTone == DarkTone::Navy
                      ? Variant::Navy
                      : base;
    if (m_installed) {
        QApplication::setPalette(colors().toPalette());
        const auto windows = QApplication::topLevelWidgets();
        for (QWidget *w : windows) {
            applyTitleBar(w);
            w->update();
        }
    }
    Q_EMIT changed();
}

Variant ThemeManager::systemVariant() const
{
    if (!qApp)
        return Variant::Light;
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    return QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark ? Variant::Dark
                                                                                 : Variant::Light;
#elif defined(Q_OS_WIN)
    const QSettings personalize(
        u"HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"_s,
        QSettings::NativeFormat);
    return personalize.value(u"AppsUseLightTheme"_s, 1).toInt() == 0 ? Variant::Dark
                                                                      : Variant::Light;
#else
    return Variant::Light;
#endif
}

bool ThemeManager::eventFilter(QObject *watched, QEvent *event)
{
    // ActivationChange: 시안3의 네이티브 제목 표시줄은 활성 · 비활성 색이 다르다(applyTitleBar).
    const QEvent::Type type = event->type();
    if ((type == QEvent::Show || type == QEvent::WinIdChange || type == QEvent::ActivationChange)
        && watched->isWidgetType()) {
        auto *w = static_cast<QWidget *>(watched);
        if (w->isWindow())
            applyTitleBar(w);
    }
    return false;
}

void ThemeManager::applyTitleBar(QWidget *window) const
{
#ifdef Q_OS_WIN
    if (!window || !window->isWindow())
        return;
    const Qt::WindowType type = window->windowType();
    // Qt::Desktop은 Qt 6에서 쓰이지 않는 값이라(C4996) 비교하지 않는다.
    if (type == Qt::Popup || type == Qt::ToolTip || type == Qt::SplashScreen)
        return;
    const WId id = window->internalWinId();  // 네이티브 창을 새로 만들지 않도록 winId() 대신
    if (!id)
        return;
    const HWND hwnd = reinterpret_cast<HWND>(id);
    constexpr DWORD kUseImmersiveDarkMode = 20;  // DWMWA_USE_IMMERSIVE_DARK_MODE (Windows 10 20H1+)
    constexpr DWORD kBorderColor = 34;           // DWMWA_BORDER_COLOR   (Windows 11 22000+)
    constexpr DWORD kCaptionColor = 35;          // DWMWA_CAPTION_COLOR
    constexpr DWORD kTextColor = 36;             // DWMWA_TEXT_COLOR
    constexpr COLORREF kColorDefault = 0xFFFFFFFF;  // DWMWA_COLOR_DEFAULT — 시스템 색으로 되돌림

    // 워터컬러: 창 틀과 같은 파란색 제목 표시줄 + 흰 글자. 단추 기호도 흰색이 되도록 어두운 모드를 켠다.
    // Paper Fluent: 활성 창은 제목 워시의 위쪽 색 + 흰 글자. 비활성 창은 중립 — 종이(--surface) + 보조 글자(--fg2) +
    // 구분선(--line) 테두리(12-18 결정, WindowChrome 과 같은 모양). DWM 은 지정한 색을 활성 · 비활성 모두에 쓰므로
    // 활성이 바뀔 때마다(eventFilter ActivationChange) 다시 칠한다. 단추 기호는 바탕에 맞춰 어두운 모드로 고른다.
    const bool tinted = hasNavyVariant(m_design) && m_coloredTitleBar;
    const bool neutral = tinted && m_design == Design::PaperFluent && !window->isActiveWindow();
    const BOOL dark = (neutral ? isDarkVariant(m_effective)
                               : (tinted || (isDarkVariant(m_effective) && m_darkTitleBar))) ? TRUE : FALSE;
    ::DwmSetWindowAttribute(hwnd, kUseImmersiveDarkMode, &dark, sizeof(dark));

    const auto colorRef = [](const QColor &c) { return COLORREF(RGB(c.red(), c.green(), c.blue())); };
    COLORREF caption = kColorDefault;
    COLORREF text = kColorDefault;
    COLORREF border = kColorDefault;
    if (neutral) {
        const ThemeColors &tc = themeColorsFor(window);
        caption = colorRef(tc[Token::Surface]);
        text = colorRef(tc[Token::Fg2]);
        border = colorRef(tc[Token::Line]);
    } else if (tinted) {
        const QColor frame = m_design == Design::Watercolor ? watercolorChrome(m_effective).frame
                                                            : paperFluentTitleColor(m_effective);
        caption = border = colorRef(frame);
        text = RGB(0xFF, 0xFF, 0xFF);
    }
    // Windows 10에서는 실패하고 아무 일도 일어나지 않는다.
    ::DwmSetWindowAttribute(hwnd, kCaptionColor, &caption, sizeof(caption));
    ::DwmSetWindowAttribute(hwnd, kTextColor, &text, sizeof(text));
    ::DwmSetWindowAttribute(hwnd, kBorderColor, &border, sizeof(border));
#else
    Q_UNUSED(window)
#endif
}

// ---------------------------------------------------------------------------------------------

QStyle *createStyle(Design design)
{
    switch (design) {
    case Design::Watercolor:  return new WatercolorStyle;
    case Design::PaperFluent: return new PaperFluentStyle;
    case Design::Standard:    break;
    }
    return new FmStyle;
}

const ThemeColors &themeColorsFor(const QWidget *widget)
{
    if (const ThemeColors *scoped = ThemeScope::find(widget))
        return *scoped;
    return ThemeManager::instance().colors();
}

// ---------------------------------------------------------------------------------------------
// ThemeScope

void ThemeScope::set(QWidget *root, const ThemeColors &colors, bool applyPalette)
{
    if (!root)
        return;
    auto &table = scopes();
    const bool fresh = !table.contains(root);
    table.insert(root, {std::make_shared<const ThemeColors>(colors), applyPalette});
    if (fresh)
        QObject::connect(root, &QObject::destroyed, [root] { scopes().remove(root); });
    if (applyPalette)
        root->setPalette(colors.toPalette());
    root->update();
}

void ThemeScope::clear(QWidget *root)
{
    auto &table = scopes();
    const auto it = table.find(root);
    if (it == table.end())
        return;
    const bool palette = it->palette;
    table.erase(it);
    if (palette)
        root->setPalette(QPalette());
    root->update();
}

const ThemeColors *ThemeScope::find(const QWidget *widget)
{
    const auto &table = scopes();
    if (table.isEmpty())
        return nullptr;
    for (const QWidget *w = widget; w; w = w->parentWidget()) {
        const auto it = table.constFind(w);
        if (it != table.constEnd())
            return it->colors.get();
    }
    return nullptr;
}

} // namespace fm::style
