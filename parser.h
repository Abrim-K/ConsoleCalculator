#ifndef PARSER_H
#define PARSER_H

#include <QObject>
#include <QString>
#include "calculator.h"

class Parser : public QObject {
    Q_OBJECT

public:
    explicit Parser(Calculator *calc, QObject *parent = nullptr);

public slots:
    // Основной слот для разбора и вычисления выражения
    void evaluate(const QString &expression);

signals:
    // Сигнал об ошибке разбора строки (синтаксис, скобки и т.д.)
    void parseError(const QString &message);

private:
    Calculator *m_calc;
};

#endif // PARSER_H

