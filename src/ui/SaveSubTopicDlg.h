#ifndef SAVESUBTOPICDLG_H
#define SAVESUBTOPICDLG_H

#include <QDialog>

namespace Ui {
class SaveSubTopicDlg;
}

class SaveSubTopicDlg : public QDialog
{
    Q_OBJECT

public:
    explicit SaveSubTopicDlg(QWidget *parent = nullptr);
    ~SaveSubTopicDlg();

    void setName(const QString &name);
    QString getName() const;

private slots:
    void sltBtnOk();
    void sltBtnNo();

private:
    Ui::SaveSubTopicDlg *ui;
};

#endif // SAVESUBTOPICDLG_H
