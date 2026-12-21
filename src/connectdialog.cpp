#include "connectdialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QVBoxLayout>

ConnectDialog::ConnectDialog(QSettings* settings, QWidget* parent)
    : QDialog(parent), m_settings(settings)
{
    setWindowTitle(QStringLiteral("连接到服务器"));
    setMinimumWidth(420);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(22, 20, 22, 18);
    layout->setSpacing(14);

    auto* title = new QLabel(QStringLiteral("SSH / SFTP 连接"), this);
    title->setObjectName("dialogTitle");
    layout->addWidget(title);

    auto* form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(12);
    form->setVerticalSpacing(10);

    m_hostEdit = new QLineEdit(settings->value("profile/host").toString(), this);
    m_hostEdit->setPlaceholderText(QStringLiteral("服务器 IP 或域名，例如 192.168.1.100"));

    m_portSpin = new QSpinBox(this);
    m_portSpin->setRange(1, 65535);
    int port = settings->value("profile/port", 22).toInt();
    m_portSpin->setValue(port > 0 ? port : 22);

    m_userEdit = new QLineEdit(settings->value("profile/user").toString(), this);
    m_userEdit->setPlaceholderText(QStringLiteral("登录用户名，例如 root"));

    const bool remembered = settings->value("profile/rememberPassword", false).toBool();
    m_passwordEdit = new QLineEdit(remembered ? settings->value("profile/password").toString() : QString(), this);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setPlaceholderText(QStringLiteral("登录密码"));

    m_rememberCheck = new QCheckBox(QStringLiteral("记住密码（仅保存在本机配置文件中）"), this);
    m_rememberCheck->setChecked(remembered);

    form->addRow(QStringLiteral("主机地址"), m_hostEdit);
    form->addRow(QStringLiteral("端口"), m_portSpin);
    form->addRow(QStringLiteral("用户名"), m_userEdit);
    form->addRow(QStringLiteral("密码"), m_passwordEdit);
    form->addRow(QString(), m_rememberCheck);
    layout->addLayout(form);

    auto* hint = new QLabel(
        QStringLiteral("提示：连接成功后，把本地文件/文件夹拖到右侧面板即可上传，\n"
                       "把远程文件拖到左侧面板即可下载，支持整个目录递归传输。"),
        this);
    hint->setObjectName("dialogHint");
    hint->setWordWrap(true);
    layout->addWidget(hint);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(QStringLiteral("连接"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    connect(buttons, &QDialogButtonBox::accepted, this, &ConnectDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &ConnectDialog::reject);
    layout->addWidget(buttons);
}

QString ConnectDialog::host() const
{
    return m_hostEdit->text().trimmed();
}

int ConnectDialog::port() const
{
    return m_portSpin->value();
}

QString ConnectDialog::user() const
{
    return m_userEdit->text().trimmed();
}

QString ConnectDialog::password() const
{
    return m_passwordEdit->text();
}

void ConnectDialog::accept()
{
    if (host().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请填写服务器地址"));
        return;
    }
    if (user().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请填写登录用户名"));
        return;
    }

    m_settings->setValue("profile/host", host());
    m_settings->setValue("profile/port", port());
    m_settings->setValue("profile/user", user());
    m_settings->setValue("profile/rememberPassword", m_rememberCheck->isChecked());
    if (m_rememberCheck->isChecked())
        m_settings->setValue("profile/password", password());
    else
        m_settings->remove("profile/password");

    QDialog::accept();
}