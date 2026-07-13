#ifndef CONNECTIONEDITDIALOG_H
#define CONNECTIONEDITDIALOG_H

#include <QDialog>

#include "domain/ConnectionProfile.h"

namespace Ui
{
class ConnectionEditDialog;
}

/**
 * @brief 连接配置编辑对话框。
 *
 * 用于新建或编辑一条 MQTT 连接配置，包括 Broker、认证信息、默认 QoS
 * 和默认订阅主题等内容。
 */
class ConnectionEditDialog : public QDialog
{
    Q_OBJECT

public:
    /**
     * @brief 构造连接编辑对话框。
     *
     * @param parent Qt 父对象。
     */
    explicit ConnectionEditDialog(QWidget *parent = nullptr);

    /**
     * @brief 析构对话框并释放界面资源。
     */
    ~ConnectionEditDialog() override;

    /**
     * @brief 设置待编辑的连接配置。
     *
     * @param profile 连接配置。
     */
    void setProfile(const ConnectionProfile &profile);

    /**
     * @brief 获取用户编辑后的连接配置。
     *
     * @return 当前对话框内容对应的连接配置。
     */
    ConnectionProfile profile() const;

private:
    // 连接编辑对话框界面对象。
    Ui::ConnectionEditDialog *m_ui;
};

#endif // CONNECTIONEDITDIALOG_H
