#pragma once

#include <QString>
#include <QStringList>

// 轻量多语言支持：以简体中文原文作为键，运行时按当前语言返回译文
namespace I18n {

// 读取设置中的语言（--lang 参数优先），无有效值则跟随系统语言
void init();

// 当前语言代码：zh / en / ja / ko
QString language();

// 语言代码对应的界面显示名（如「English」「日本語」）
QString nameOf(const QString& code);

// 支持的语言代码列表
QStringList available();

// 翻译：找不到对应条目时原样返回中文
QString t(const char* zh);

} // namespace I18n

// 单实例互斥体由 main.cpp 持有；重启生效前需要先释放，否则新进程会直接退出
namespace InstanceGuard {
void release();
}