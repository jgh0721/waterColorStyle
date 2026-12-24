// 메뉴 아이콘 — 시안 12차 메뉴 단색 그림(MenuIcons.h). Glyphs.cpp 처럼 SVG 본문을 색별 QSvgRenderer 로 캐시하고,
// 아이콘 엔진이 그릴 때 테마 색을 읽는다(ThemedGlyphEngine 과 같은 방식).

#include "fmstyle/MenuIcons.h"

#include "fmstyle/ThemeColors.h"
#include "fmstyle/ThemeManager.h"

#include <QCache>
#include <QColor>
#include <QHash>
#include <QIconEngine>
#include <QPainter>
#include <QPixmap>
#include <QPointer>
#include <QRectF>
#include <QSvgRenderer>
#include <QWidget>

#include <iterator>

using namespace Qt::StringLiterals;

namespace fm::style {

namespace {

struct Entry
{
    const char *key;
    const char *body;  // viewBox 0 0 16 16 의 <g fill="none" stroke="currentColor"> 안쪽
};

// 본문의 currentColor 는 그릴 색, var(--err)(삭제)는 Danger 색으로 바꿔 넣는다.
constexpr Entry kIcons[] = {
    // menu_icons.py 사전 I (12-19 12차) — 키 · 본문 그대로
    {"open", R"svg(<path d="M3.5 1.5h6l3 3v10h-9z M9.5 1.5v3h3 M5.5 8.5h5M5.5 11h5"/>)svg"},
    {"copy", R"svg(<rect x="5.5" y="5.5" width="8" height="8" rx="1"/><path d="M10.5 3.5v-1h-8v8h1"/>)svg"},
    {"move", R"svg(<path d="M1.5 8h10M8 4.5l3.5 3.5-3.5 3.5M14.5 3v10"/>)svg"},
    {"rename", R"svg(<path d="M2.5 13.5l1-3.5 7.5-7.5 2.5 2.5-7.5 7.5z M9.5 4l2.5 2.5"/>)svg"},
    {"link", R"svg(<path d="M3.5 2.5v5a2 2 0 0 0 2 2h8M10.5 6.5l3 3-3 3"/>)svg"},
    {"newfile", R"svg(<path d="M3.5 1.5h6l3 3v10h-9z"/><path d="M8 7v5M5.5 9.5h5"/>)svg"},
    {"newfolder", R"svg(<path d="M1.5 4.5v8h7 M1.5 4.5v-1h4l1.5 1.5h7v3"/><path d="M12 9.5v5M9.5 12h5"/>)svg"},
    {"delete", R"svg(<path d="M2.5 4.5h11M6 4.5v-2h4v2M4 4.5l1 9h6l1-9M6.5 7v4M9.5 7v4" stroke="var(--err)"/>)svg"},
    {"trash", R"svg(<path d="M2.5 4.5h11M6 4.5v-2h4v2M4 4.5l1 9h6l1-9M6.5 7v4M9.5 7v4"/>)svg"},
    {"cut", R"svg(<circle cx="4.5" cy="11.5" r="2"/><circle cx="11.5" cy="11.5" r="2"/><path d="M6 10l6-8M10 10L4 2"/>)svg"},
    {"paste", R"svg(<path d="M5.5 2.5h5v2h-5z M5.5 3.5h-2v10h9v-10h-2"/>)svg"},
    {"selectall", R"svg(<rect x="2.5" y="2.5" width="11" height="11" stroke-dasharray="2 1.5"/><path d="M5 6h6M5 8h6M5 10h6"/>)svg"},
    {"find", R"svg(<circle cx="7" cy="7" r="4.5"/><path d="M10.5 10.5l3.5 3.5"/>)svg"},
    {"refresh", R"svg(<path d="M13 8a5 5 0 1 1-1.5-3.5M13 2.5v3h-3"/>)svg"},
    {"reset", R"svg(<path d="M3 8a5 5 0 1 0 1.5-3.5M3 2.5v2.5h2.5"/>)svg"},
    {"history", R"svg(<path d="M3.5 8a4.5 4.5 0 1 0 1.3-3.2M3.5 2.5v2.5H6"/><path d="M8 5.5V8l2 1.5"/>)svg"},
    {"undo", R"svg(<path d="M6 4L2.5 7.5 6 11M3 7.5h6.5a3.5 3.5 0 0 1 0 7H8"/>)svg"},
    {"save", R"svg(<path d="M2.5 2.5h9l2 2v9h-11z M5 2.5v4h5v-4 M5 13.5v-4h6v4"/>)svg"},
    {"folderout", R"svg(<path d="M1.5 4.5v8h7M1.5 4.5v-1h4l1 1h7v3"/><path d="M10 12h4.5M12.5 10l2 2-2 2"/>)svg"},
    {"info", R"svg(<circle cx="8" cy="8" r="6.5"/><path d="M8 7v4.5"/><circle cx="8" cy="4.75" r="0.75" fill="currentColor" stroke="none"/>)svg"},
    {"drive", R"svg(<rect x="1.5" y="4.5" width="13" height="7" rx="1"/><path d="M4 9h3"/><circle cx="11.5" cy="9" r="0.75" fill="currentColor" stroke="none"/>)svg"},
    {"gear", R"svg(<circle cx="8" cy="8" r="2.5"/><path d="M8 1.5v2M8 12.5v2M1.5 8h2M12.5 8h2M3.4 3.4l1.4 1.4M11.2 11.2l1.4 1.4M3.4 12.6l1.4-1.4M11.2 4.8l1.4-1.4"/>)svg"},
    {"font", R"svg(<path d="M2.5 13.5l4-11h1l4 11M4 9.5h6"/><path d="M11.5 9.5h3M13 8v3"/>)svg"},
    {"locate", R"svg(<circle cx="8" cy="8" r="4.5"/><circle cx="8" cy="8" r="1.5" fill="currentColor" stroke="none"/><path d="M8 1v2.5M8 12.5V15M1 8h2.5M12.5 8H15"/>)svg"},
    {"layout", R"svg(<rect x="1.5" y="3.5" width="13" height="9"/><path d="M5.5 3.5v9"/>)svg"},
    {"tabnext", R"svg(<path d="M6 4l4 4-4 4"/>)svg"},
    {"tabprev", R"svg(<path d="M10 4l-4 4 4 4"/>)svg"},
    {"tag", R"svg(<path d="M1.5 2.5v5l7 7 6-6-7-7h-5z"/><circle cx="5" cy="5.5" r="1"/>)svg"},
    {"view", R"svg(<path d="M1.5 8s2.5-4.5 6.5-4.5 6.5 4.5 6.5 4.5-2.5 4.5-6.5 4.5S1.5 8 1.5 8z"/><circle cx="8" cy="8" r="2"/>)svg"},
    {"viewoff", R"svg(<path d="M1.5 8s2.5-4.5 6.5-4.5 6.5 4.5 6.5 4.5-2.5 4.5-6.5 4.5S1.5 8 1.5 8z"/><circle cx="8" cy="8" r="2"/><path d="M2.5 13.5l11-11"/>)svg"},
    {"edit", R"svg(<path d="M8.5 1.5h-5v13h9v-5"/><path d="M7.5 10.5l.5-2 5-5 1.5 1.5-5 5z"/>)svg"},
    {"compare", R"svg(<rect x="1.5" y="2.5" width="5" height="11"/><rect x="9.5" y="2.5" width="5" height="11"/><path d="M3 6h2M11 6h2M3 8.5h2M11 8.5h2"/>)svg"},
    {"multirename", R"svg(<path d="M1.5 3.5h6M1.5 6.5h4M1.5 9.5h3"/><path d="M6.5 13.5l.7-2.5 5.3-5.3 1.8 1.8-5.3 5.3z"/>)svg"},
    {"shieldok", R"svg(<path d="M8 1.5l5.5 2v4c0 3.5-2.5 6-5.5 7-3-1-5.5-3.5-5.5-7v-4z"/><path d="M5.5 8l2 2 3-3.5"/>)svg"},
    {"shield", R"svg(<path d="M8 1.5l5.5 2v4c0 3.5-2.5 6-5.5 7-3-1-5.5-3.5-5.5-7v-4z"/>)svg"},
    {"archive", R"svg(<rect x="1.5" y="2.5" width="13" height="3"/><path d="M2.5 5.5v8h11v-8M6.5 8.5h3"/>)svg"},
    {"compress", R"svg(<rect x="1.5" y="2.5" width="13" height="3"/><path d="M2.5 5.5v8h11v-8"/><path d="M8 7v4.5M6 9.5l2 2 2-2"/>)svg"},
    {"extract", R"svg(<rect x="1.5" y="2.5" width="13" height="3"/><path d="M2.5 5.5v8h11v-8"/><path d="M8 12V7.5M6 9.5l2-2 2 2"/>)svg"},
    {"convert", R"svg(<path d="M13 6.5a5 5 0 0 0-9.2-1.8M3 9.5a5 5 0 0 0 9.2 1.8M3.5 2v2.8h2.8M12.5 14v-2.8H9.7"/>)svg"},
    {"gauge", R"svg(<path d="M2.5 12.5a5.5 5.5 0 1 1 11 0"/><path d="M8 12.5l3-4M2.5 12.5h11"/>)svg"},
    {"power", R"svg(<path d="M8 1.5v6"/><path d="M4.5 3.8a5.5 5.5 0 1 0 7 0"/>)svg"},
    {"selplus", R"svg(<path d="M2.5 3.5h7M2.5 6.5h5M2.5 9.5h4M2.5 12.5h4"/><path d="M12 8v5M9.5 10.5h5"/>)svg"},
    {"selminus", R"svg(<path d="M2.5 3.5h7M2.5 6.5h5M2.5 9.5h4M2.5 12.5h4"/><path d="M9.5 10.5h5"/>)svg"},
    {"selnone", R"svg(<rect x="2.5" y="2.5" width="11" height="11" stroke-dasharray="2 1.5"/>)svg"},
    {"selinvert", R"svg(<rect x="2.5" y="2.5" width="11" height="11"/><path d="M3 13L13 3"/><path d="M2.5 2.5h11L2.5 13.5z" fill="currentColor" stroke="none" opacity=".35"/>)svg"},
    {"selext", R"svg(<path d="M4.5 2v5M2.3 3.3l4.4 2.4M2.3 5.7l4.4-2.4"/><circle cx="8.5" cy="12.5" r="1"/><path d="M10.5 11l1.5 1.5 3-3.5"/>)svg"},
    {"unselext", R"svg(<path d="M4.5 2v5M2.3 3.3l4.4 2.4M2.3 5.7l4.4-2.4"/><circle cx="8.5" cy="12.5" r="1"/><path d="M10.5 12.5h4"/>)svg"},
    {"bookmark", R"svg(<path d="M4.5 1.5h7v13l-3.5-3-3.5 3z"/>)svg"},
    {"bookmarkin", R"svg(<path d="M4.5 1.5h7v13l-3.5-3-3.5 3z"/><path d="M8 4v4M6.5 6.5L8 8l1.5-1.5"/>)svg"},
    {"togglenext", R"svg(<rect x="1.5" y="2.5" width="7" height="7" rx="1"/><path d="M3 6l1.5 1.5L7 4.5"/><path d="M12 4.5v9M10 11.5l2 2 2-2"/>)svg"},
    {"back", R"svg(<path d="M13.5 8h-11M6.5 4l-4 4 4 4"/>)svg"},
    {"forward", R"svg(<path d="M2.5 8h11M9.5 4l4 4-4 4"/>)svg"},
    {"findindex", R"svg(<circle cx="6.5" cy="6.5" r="4.5"/><path d="M10 10l4.5 4.5"/><path d="M4.5 5.5h4M4.5 7.5h4"/>)svg"},
    {"searchwindow", R"svg(<path d="M2 3.5h12v9H2zM2 6h12M8.5 8a1.6 1.6 0 1 0 0 3.2a1.6 1.6 0 1 0 0-3.2zM9.7 10.2l1.6 1.6"/>)svg"},
    {"findrange", R"svg(<circle cx="8" cy="7" r="3.5"/><path d="M10.5 9.5L13 12"/><path d="M3 2.5H1.5v11H3M13 2.5h1.5v11H13"/>)svg"},
    {"path", R"svg(<path d="M1.5 5.5h13v5h-13z"/><path d="M4.5 7l1 1-1 1M8.5 7l1 1-1 1"/>)svg"},
    {"parent", R"svg(<path d="M1.5 4.5v8h13v-7h-7l-1.5-1.5h-4.5z"/><path d="M8 11V7.5M6.3 9.2L8 7.5l1.7 1.7"/>)svg"},
    {"stop", R"svg(<rect x="3.5" y="3.5" width="9" height="9" rx="1"/>)svg"},
    {"star", R"svg(<path d="M8 1.8l1.9 3.9 4.3.6-3.1 3 .7 4.3L8 11.6l-3.8 2 .7-4.3-3.1-3 4.3-.6z"/>)svg"},
    {"plug", R"svg(<path d="M5.5 1.5v4M10.5 1.5v4M3.5 5.5h9v2.5a4.5 4.5 0 0 1-9 0z M8 12.5v2"/>)svg"},
    {"enter", R"svg(<path d="M5.5 1.5h6l3 3v10h-9v-3"/><path d="M1.5 8h7M6 5.5L8.5 8 6 10.5"/>)svg"},
    {"puzzle", R"svg(<path d="M2.5 5.5h3a1.5 1.5 0 1 1 3 0h3v3a1.5 1.5 0 1 1 0 3v2.5h-9z"/>)svg"},
    {"bolt", R"svg(<path d="M9 1.5L3.5 9h4l-1 5.5L12.5 7h-4z"/>)svg"},
    {"music", R"svg(<path d="M6 11.5V3.5l7-1.5v8"/><circle cx="4.5" cy="11.5" r="1.5"/><circle cx="11.5" cy="10" r="1.5"/>)svg"},
    {"wrench", R"svg(<path d="M9.5 2a3.5 3.5 0 0 0-3.3 4.6L1.8 11a1.4 1.4 0 0 0 2 2l4.4-4.4A3.5 3.5 0 0 0 12.8 5l-2 2-1.8-.2-.2-1.8 2-2A3.5 3.5 0 0 0 9.5 2z"/>)svg"},
    {"chip", R"svg(<rect x="4.5" y="4.5" width="7" height="7"/><path d="M6.5 2v2.5M9.5 2v2.5M6.5 11.5V14M9.5 11.5V14M2 6.5h2.5M2 9.5h2.5M11.5 6.5H14M11.5 9.5H14"/>)svg"},
    {"service", R"svg(<rect x="2.5" y="2.5" width="11" height="11" rx="1"/><circle cx="8" cy="8" r="2"/><path d="M8 4.5V6M8 10v1.5M4.5 8H6M10 8h1.5"/>)svg"},
    {"env", R"svg(<path d="M5.5 2.5c-1.5 0-2 .5-2 2v1.5c0 1-.5 2-1.5 2 1 0 1.5 1 1.5 2v1.5c0 1.5.5 2 2 2M10.5 2.5c1.5 0 2 .5 2 2v1.5c0 1 .5 2 1.5 2-1 0-1.5 1-1.5 2v1.5c0 1.5-.5 2-2 2"/><path d="M6.5 6.5l3 3M9.5 6.5l-3 3"/>)svg"},
    {"registry", R"svg(<rect x="2.5" y="2.5" width="4" height="4"/><rect x="9.5" y="2.5" width="4" height="4"/><rect x="9.5" y="9.5" width="4" height="4"/><path d="M4.5 6.5v5h5M6.5 4.5h3"/>)svg"},
    {"run", R"svg(<rect x="1.5" y="2.5" width="13" height="11" rx="1"/><path d="M6.5 5.5v5l4-2.5z"/>)svg"},
    {"tagedit", R"svg(<path d="M1.5 2.5v4.5l5.5 5.5 4.5-4.5-5.5-5.5z"/><circle cx="4.5" cy="5" r="1"/><path d="M10 14.5l.5-2 3.5-3.5 1 1-3.5 3.5z"/>)svg"},
    {"twopanel", R"svg(<rect x="1.5" y="3.5" width="13" height="9"/><path d="M8 3.5v9"/>)svg"},
    {"chain", R"svg(<path d="M6.5 9.5l3-3"/><path d="M7 4.5l1.5-1.5a2.5 2.5 0 0 1 3.5 3.5L10.5 8M9 11.5l-1.5 1.5a2.5 2.5 0 0 1-3.5-3.5L5.5 8"/>)svg"},
    {"globe", R"svg(<circle cx="8" cy="8" r="6"/><path d="M2 8h12M8 2c2 1.8 2.8 3.8 2.8 6S10 12.2 8 14C6 12.2 5.2 10.2 5.2 8S6 3.800 8 2z"/>)svg"},
    {"disc", R"svg(<circle cx="8" cy="8" r="6.5"/><circle cx="8" cy="8" r="2"/>)svg"},
    {"organize", R"svg(<path d="M1.5 4.5v8h13v-7h-7l-1.5-1.5h-4.5z"/><path d="M4.5 8h7M4.5 10.5h4"/>)svg"},
    {"image", R"svg(<rect x="1.5" y="2.5" width="13" height="11" rx="1"/><circle cx="5.5" cy="6" r="1.5"/><path d="M1.5 11.5l4-3.5 3 2.5 2.5-2 3.5 3"/>)svg"},
    {"isonew", R"svg(<circle cx="7" cy="8" r="5.5"/><circle cx="7" cy="8" r="1.5"/><path d="M13 10.5v4M11 12.5h4"/>)svg"},
    {"isoinspect", R"svg(<circle cx="7" cy="7" r="5.5"/><circle cx="7" cy="7" r="1.5"/><circle cx="12" cy="12" r="2"/><path d="M13.4 13.4l1.6 1.6"/>)svg"},
    {"previewother", R"svg(<rect x="1.5" y="2.5" width="13" height="11"/><path d="M8 2.5v11M10 6h2.5M10 8.5h2.5M10 11h2.5"/>)svg"},
    {"previewclose", R"svg(<rect x="1.5" y="2.5" width="13" height="11"/><path d="M8 2.5v11M9.8 6.3l3.4 3.4M13.2 6.3l-3.4 3.4"/>)svg"},
    {"flat", R"svg(<path d="M2.5 3.5h11M2.5 6.5h11M2.5 9.5h11M2.5 12.5h11"/>)svg"},
    {"tabnew", R"svg(<path d="M1.5 13.5V4.5h5.5l1 2h6.5v7z"/><path d="M11 8.5v4M9 10.5h4"/>)svg"},
    {"tabclose", R"svg(<path d="M1.5 13.5V4.5h5.5l1 2h6.5v7z"/><path d="M9.3 8.8l3.4 3.4M12.7 8.8l-3.4 3.4"/>)svg"},
    {"script", R"svg(<path d="M5.5 4.5L2 8l3.5 3.5M10.5 4.5L14 8l-3.5 3.5M9 3l-2 10"/>)svg"},
    {"playpause", R"svg(<path d="M2.5 3.5v9l5-4.5z"/><path d="M10.5 3.5v9M13.5 3.5v9"/>)svg"},
    {"prevtrack", R"svg(<path d="M3.5 3.5v9M13 3.5v9L5.5 8z"/>)svg"},
    {"nexttrack", R"svg(<path d="M12.5 3.5v9M3 3.5v9L10.5 8z"/>)svg"},
    {"rewind", R"svg(<path d="M8 3.5L3.5 8 8 12.5zM14 3.5L9.5 8l4.5 4.5z"/>)svg"},
    {"ffwd", R"svg(<path d="M8 3.5l4.5 4.5L8 12.5zM2 3.5L6.5 8 2 12.5z"/>)svg"},
    {"menufile", R"svg(<path d="M3.5 1.5h6l3 3v10h-9z M9.5 1.5v3h3"/><path d="M5.5 7.5h5M5.5 10h5M5.5 12.5h3"/>)svg"},
    {"pathcopy", R"svg(<rect x="5.5" y="5.5" width="8" height="8" rx="1"/><path d="M10.5 3.5v-1h-8v8h1"/><path d="M7.5 9.5h4"/>)svg"},
    {"wsclose", R"svg(<path d="M1.5 4.5v8h7M1.5 4.5v-1h4l1.5 1.5h7v2"/><path d="M10 9l4 4M14 9l-4 4"/>)svg"},
    {"clock", R"svg(<circle cx="8" cy="8" r="6"/><path d="M8 4.5V8l2.5 1.5"/>)svg"},
    {"eraser", R"svg(<path d="M6.5 13.5h7M2.5 10l6-6.5 4.5 4.5-5.5 5.5H5z"/>)svg"},
    {"findfiles", R"svg(<path d="M1.5 4.5v8h6M1.5 4.5v-1h4l1.5 1.5h7v2"/><circle cx="11" cy="10.5" r="2.5"/><path d="M12.8 12.3l1.7 1.7"/>)svg"},
    {"replacefiles", R"svg(<path d="M1.5 4.5v8h6M1.5 4.5v-1h4l1.5 1.5h7v2"/><path d="M9 9.5h5l-1.5-1.5M14.5 12.5h-5l1.5 1.5"/>)svg"},
    {"zoomin", R"svg(<circle cx="7" cy="7" r="4.5"/><path d="M10.5 10.5l3.5 3.5M5 7h4M7 5v4"/>)svg"},
    {"zoomout", R"svg(<circle cx="7" cy="7" r="4.5"/><path d="M10.5 10.5l3.5 3.5M5 7h4"/>)svg"},
    {"zoomreset", R"svg(<circle cx="7" cy="7" r="4.5"/><path d="M10.5 10.5l3.5 3.5M5 6h4M5 8h4"/>)svg"},
    {"wrap", R"svg(<path d="M2.5 4h11M2.5 8h9a2 2 0 0 1 0 4H8M9.5 10.5L8 12l1.5 1.5M2.5 12h3"/>)svg"},
    {"fold", R"svg(<rect x="2.5" y="2.5" width="11" height="11"/><path d="M5.5 8h5"/>)svg"},
    {"minimap", R"svg(<rect x="2.5" y="1.5" width="11" height="13"/><path d="M4.5 4h4M4.5 6h6M4.5 8h3M4.5 10h5M4.5 12h3"/>)svg"},
    {"foldall", R"svg(<path d="M4 2.5l4 3 4-3M4 13.5l4-3 4 3M2.5 8h11"/>)svg"},
    {"unfoldall", R"svg(<path d="M4 5.5l4-3 4 3M4 10.5l4 3 4-3M2.5 8h11"/>)svg"},
    {"layoutsave", R"svg(<rect x="1.5" y="3.5" width="13" height="9"/><path d="M5.5 3.5v9M10 6.5v4M8 8.5h4"/>)svg"},
    {"layoutdel", R"svg(<rect x="1.5" y="3.5" width="13" height="9"/><path d="M5.5 3.5v9M8 8.5h4"/>)svg"},
    {"language", R"svg(<path d="M5.5 4.5L2 8l3.5 3.5M10.5 4.5L14 8l-3.5 3.5M9 3l-2 10"/>)svg"},
    {"encoding", R"svg(<rect x="1.5" y="3.5" width="13" height="9" rx="1"/><path d="M4 6.5v3M6 6.5v3M9 6.5h2v3H9z"/>)svg"},
    {"eol", R"svg(<path d="M13.5 3.5v5h-10M6 6L3.5 8.5 6 11"/>)svg"},
    {"indent", R"svg(<path d="M2.5 3h11M6.5 6.5h7M6.5 9.5h7M2.5 13h11M2.5 6l2 2-2 2"/>)svg"},
    {"indentspace", R"svg(<path d="M2.5 3h11M2.5 13h11M8.5 8h5"/><path d="M2.5 7v2h4V7"/>)svg"},
    {"indenttab", R"svg(<path d="M2.5 3h11M2.5 13h11M9.5 8h4"/><path d="M2 8h4.5M5 6.5L6.5 8 5 9.5M7 6.5v3"/>)svg"},
    {"keyboard", R"svg(<rect x="1.5" y="4.5" width="13" height="7" rx="1"/><path d="M3.5 6.8h1M6 6.8h1M8.5 6.8h1M11 6.8h1M5 9.2h6"/>)svg"},
    // HyperCompare 메뉴 시안 조각(cp-02-menu-file · cp-03-menu-2 · cp-m-05)의 그림 — 조각 본문 그대로
    {"hex", R"svg(<path d="M2.5 3.5h11v9h-11z M5 6.5h1.5M8 6.5h1.5M5 9.5h1.5M8 9.5h1.5M11 6.5h0.5" fill="none" stroke="currentColor"></path>)svg"},
    {"file", R"svg(<path d="M3.5 1.5h6l3 3v10h-9z M9.5 1.5v3h3" fill="none" stroke="currentColor"></path>)svg"},
    {"folder", R"svg(<path d="M1.5 4.5v8h13v-7h-7l-1.5-1.5h-4.5z" fill="none" stroke="currentColor"></path>)svg"},
    {"git", R"svg(<circle cx="4.5" cy="3.5" r="1.5" fill="none" stroke="currentColor"></circle><circle cx="4.5" cy="12.5" r="1.5" fill="none" stroke="currentColor"></circle><circle cx="11.5" cy="6.5" r="1.5" fill="none" stroke="currentColor"></circle><path d="M4.5 5v6M11.5 8c0 2.5-7 1.5-7 3" fill="none" stroke="currentColor"></path>)svg"},
    {"redo", R"svg(<path d="M10 4l3.5 3.5L10 11M13 7.5H6.5a3.5 3.5 0 0 0 0 7H8" fill="none" stroke="currentColor"></path>)svg"},
    {"review", R"svg(<path d="M2.5 2.5h11v11h-11z M5 5.5h6M5 8h6M5 10.5h3" fill="none" stroke="currentColor"></path>)svg"},
    {"table", R"svg(<path d="M1.5 2.5h13v11h-13z M1.5 6h13M1.5 9.5h13M6 2.5v11" fill="none" stroke="currentColor"></path>)svg"},
};

const QHash<QString, QByteArray> &table()
{
    static const QHash<QString, QByteArray> icons = [] {
        QHash<QString, QByteArray> map;
        map.reserve(qsizetype(std::size(kIcons)));
        for (const Entry &entry : kIcons)
            map.insert(QString::fromLatin1(entry.key), QByteArray(entry.body));
        return map;
    }();
    return icons;
}

QSvgRenderer *renderer(const QString &key, const QColor &color)
{
    static QCache<QString, QSvgRenderer> cache(512);
    const QString id = key + u'|' + QString::number(color.rgba(), 16);
    if (QSvgRenderer *r = cache.object(id))
        return r;
    const auto found = table().constFind(key);
    if (found == table().cend())
        return nullptr;
    // QtSvg(SVG Tiny 1.2)는 currentColor · CSS 변수 · rgba()를 읽지 않으므로 #rrggbb 로 바꾸고 알파는 묶음 opacity 로 준다.
    const QByteArray hex = color.name(QColor::HexRgb).toLatin1();
    QByteArray body = found.value();
    body.replace("var(--err)", hex).replace("currentColor", hex);
    const QByteArray svg = "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'><g fill='none' stroke='" + hex
        + "' opacity='" + QByteArray::number(color.alphaF(), 'f', 3) + "'>" + body + "</g></svg>";
    auto *r = new QSvgRenderer(svg);
    cache.insert(id, r);
    return r;
}

QColor colorFor(const ThemeColors &tc, const QString &key, QIcon::Mode mode)
{
    if (mode == QIcon::Disabled)
        return tc[Token::Fg3];
    return key == u"delete"_s ? tc[Token::Danger] : tc[Token::Fg];
}

/// 그릴 때 위젯(없으면 앱)의 테마 색을 읽는 메뉴 아이콘.
class MenuIconEngine final : public QIconEngine
{
public:
    MenuIconEngine(QString key, const QWidget *widget)
        : m_key(std::move(key))
        , m_widget(const_cast<QWidget *>(widget))
        , m_hasWidget(widget != nullptr)
    {
    }

    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State) override
    {
        const ThemeColors &tc = m_hasWidget && m_widget ? themeColorsFor(m_widget) : ThemeManager::instance().colors();
        paintMenuIcon(painter, m_key, QRectF(rect), colorFor(tc, m_key, mode));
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
        paint(&p, QRect(QPoint(0, 0), size), mode, state);
        return pm;
    }

    QIconEngine *clone() const override { return new MenuIconEngine(*this); }
    QString key() const override { return u"fm.menuIcon"_s; }
    QString iconName() override { return m_key; }

private:
    QString m_key;
    QPointer<QWidget> m_widget;
    bool m_hasWidget;
};

} // namespace

QIcon menuIcon(QStringView key, const QWidget *widget)
{
    QString name = key.toString();
    if (!table().contains(name))
        return {};
    return QIcon(new MenuIconEngine(std::move(name), widget));
}

bool hasMenuIcon(QStringView key)
{
    return table().contains(key.toString());
}

QStringList menuIconKeys()
{
    QStringList keys;
    keys.reserve(qsizetype(std::size(kIcons)));
    for (const Entry &entry : kIcons)
        keys.append(QString::fromLatin1(entry.key));
    return keys;
}

void paintMenuIcon(QPainter *painter, QStringView key, const QRectF &rect, const QColor &color)
{
    if (!painter)
        return;
    QSvgRenderer *r = renderer(key.toString(), color);
    if (!r)
        return;
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    r->render(painter, rect);
    painter->restore();
}

} // namespace fm::style
