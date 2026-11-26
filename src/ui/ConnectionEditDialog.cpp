#include "ui/ConnectionEditDialog.h"

#include "ui_ConnectionEditDialog.h"

ConnectionEditDialog::ConnectionEditDialog(QWidget *parent)
    : QDialog(parent)
    , m_ui(new Ui::ConnectionEditDialog)
{
    m_ui->setupUi(this);
    connect(m_ui->btnOk, &QPushButton::clicked, this, &QDialog::accept);
    connect(m_ui->btnCancel, &QPushButton::clicked, this, &QDialog::reject);
}

ConnectionEditDialog::~ConnectionEditDialog()
{
    delete m_ui;
}

void ConnectionEditDialog::setProfile(const ConnectionProfile &profile)
{
    m_ui->nameEdit->setText(profile.m_name);
    m_ui->hostEdit->setText(profile.m_host);
    m_ui->portSpin->setValue(profile.m_port);
    m_ui->userNameEdit->setText(profile.m_userName);
    m_ui->passwordEdit->setText(profile.m_password);
    m_ui->clientIdEdit->setText(profile.m_clientId);
    m_ui->qosCombo->setCurrentIndex(profile.m_defaultQoS);
    m_ui->autoConnectCheck->setChecked(profile.m_autoConnect);
    m_ui->cleanSessionCheck->setChecked(profile.m_cleanSession);
    m_ui->keepAliveSpin->setValue(profile.m_keepAlive);
    m_ui->subscriptionsEdit->setText(profile.m_defaultSubscriptions.join(", "));
}

ConnectionProfile ConnectionEditDialog::profile() const
{
    ConnectionProfile p;
    p.m_name                = m_ui->nameEdit->text().trimmed();
    p.m_host                = m_ui->hostEdit->text().trimmed();
    p.m_port                = static_cast<quint16>(m_ui->portSpin->value());
    p.m_userName            = m_ui->userNameEdit->text().trimmed();
    p.m_password            = m_ui->passwordEdit->text();
    p.m_clientId            = m_ui->clientIdEdit->text().trimmed();
    p.m_defaultQoS          = m_ui->qosCombo->currentIndex();
    p.m_autoConnect         = m_ui->autoConnectCheck->isChecked();
    p.m_cleanSession        = m_ui->cleanSessionCheck->isChecked();
    p.m_keepAlive           = m_ui->keepAliveSpin->value();

    QStringList subs;
    QString subsText = m_ui->subscriptionsEdit->text().trimmed();
    if (!subsText.isEmpty())
    {
        subs = subsText.split(",", QString::SkipEmptyParts);
        for (auto &s : subs)
        {
            s = s.trimmed();
        }
    }
    p.m_defaultSubscriptions = subs;

    return p;
}



