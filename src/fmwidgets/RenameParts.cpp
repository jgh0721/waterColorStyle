#include "fmwidgets/RenameParts.h"

#include <fmstyle/ThemeManager.h>

namespace fm::ui {

QColor renameToneColor(RenameTone tone)
{
    using fm::style::Token;
    // 파일 아이콘 색은 라이트 · 다크 · 디자인마다 바탕과 대비가 맞춰져 있어 토큰 출처를 가르는 데 쓴다.
    const auto &colors = fm::style::ThemeManager::instance().colors();
    switch (tone) {
    case RenameTone::Name: return colors[Token::Accent];
    case RenameTone::Folder: return colors[Token::Folder];
    case RenameTone::Counter: return colors[Token::Ok];
    case RenameTone::Date: return colors[Token::Warn];
    case RenameTone::Case: return colors[Token::Fg3];
    case RenameTone::Meta: return colors[Token::KImg];
    case RenameTone::Function: return colors[Token::KCode];
    case RenameTone::String: return colors[Token::KDoc];
    case RenameTone::Escape: return colors[Token::Fg2];
    case RenameTone::Replace: return colors[Token::KExe];
    case RenameTone::Error: return colors[Token::Danger];
    case RenameTone::Plain:
    case RenameTone::Manual: break;
    }
    return colors[Token::Fg];
}

} // namespace fm::ui
