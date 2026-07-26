#include "SaveSubTopicDlg.h"
#include "ui_SaveSubTopicDlg.h"

SaveSubTopicDlg::SaveSubTopicDlg(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::SaveSubTopicDlg)
{
    ui->setupUi(this);
    setWindowTitle("请输入保存数据的名称");

    connect(ui->btnNo, &QPushButton::clicked, this, &SaveSubTopicDlg::sltBtnNo);
    connect(ui->btnOk, &QPushButton::clicked, this, &SaveSubTopicDlg::sltBtnOk);
}

SaveSubTopicDlg::~SaveSubTopicDlg()
{
    delete ui;
}

void SaveSubTopicDlg::setName(const QString &name)
{
    ui->lineEdit->setText(name);
}

QString SaveSubTopicDlg::getName() const
{
    return ui->lineEdit->text();
}

void SaveSubTopicDlg::sltBtnOk()
{
    this->accept();
}

void SaveSubTopicDlg::sltBtnNo()
{
    this->reject();
}
