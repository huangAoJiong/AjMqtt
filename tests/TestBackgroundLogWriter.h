#ifndef TESTBACKGROUNDLOGWRITER_H
#define TESTBACKGROUNDLOGWRITER_H

#include <QObject>

class TestBackgroundLogWriter : public QObject
{
    Q_OBJECT

private slots:
    void writesTextAndRotatesFiles();
};

#endif // TESTBACKGROUNDLOGWRITER_H
