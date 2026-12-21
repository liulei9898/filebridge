#pragma once

#include <QIcon>
#include <QString>

// 主题支持：默认浅色，加 --dark 参数（或设置 ui/theme=dark）切换为深色专业风
namespace Theme {
void init();
bool isDark();
void setDark(bool dark);   // 运行时切换皮肤（同时写入设置）
QString styleSheet();      // 当前主题的完整样式表
QString darkStyleSheet();
QIcon icon(const QString& name);
} // namespace Theme