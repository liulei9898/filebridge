#pragma once

#include <QDialog>

class QCheckBox;
class QLineEdit;
class QSettings;
class QSpinBox;

// 连接参数对话框（保存到本机配置，下次自动带出）
class ConnectDialog : public QDialog {
    Q_OBJECT
public:
    explicit ConnectDialog(QSettings* settings, QWidget* parent = nullptr);

    QString host() const;
    int port() const;
    QString user() const;
    QString password() const;

public slots:
    void accept() override;

private:
    QSettings* m_settings;
    QLineEdit* m_hostEdit;
    QSpinBox* m_portSpin;
    QLineEdit* m_userEdit;
    QLineEdit* m_passwordEdit;
    QCheckBox* m_rememberCheck;
};