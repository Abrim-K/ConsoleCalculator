#include "parser.h"
#include <QStringList>
#include <QRegularExpression>

Parser::Parser(Calculator *calc, QObject *parent)
    : QObject(parent), m_calc(calc)
{
}

void Parser::evaluate(const QString &expression) {
    QString expr = expression.trimmed();
    if (expr.isEmpty()) {
        emit parseError("Пустое выражение!");
        return;
    }

    // Разбиваем строку на токены (числа и знаки +, -, *, /)
    QStringList tokens;
    QString currentNumber;

    for (int i = 0; i < expr.length(); ++i) {
        QChar ch = expr[i];

        if (ch.isSpace()) {
            continue;
        }

        // Проверяем, является ли символ частью числа (цифра, точка или унарный минус)
        bool isUnaryMinus = (ch == '-' && ((tokens.isEmpty() && currentNumber.isEmpty()) ||
                                           (!tokens.isEmpty() && currentNumber.isEmpty() && QString("+-*/").contains(tokens.last()))));

        if (ch.isDigit() || ch == '.' || isUnaryMinus) {
            currentNumber.append(ch);
        } else if (QString("+-*/").contains(ch)) {
            if (currentNumber.isEmpty()) {
                emit parseError("Лишний оператор '" + QString(ch) + "'");
                return;
            }
            tokens.append(currentNumber);
            currentNumber.clear();
            tokens.append(QString(ch));
        } else {
            emit parseError("Недопустимый символ в выражении: '" + QString(ch) + "'");
            return;
        }
    }

    if (currentNumber.isEmpty()) {
        emit parseError("Выражение не может заканчиваться оператором!");
        return;
    }
    tokens.append(currentNumber);

    // Проверяем корректность всех чисел
    for (int i = 0; i < tokens.size(); i += 2) {
        bool ok = false;
        tokens[i].toDouble(&ok);
        if (!ok) {
            emit parseError("Некорректное число: " + tokens[i]);
            return;
        }
    }

    // Если введено просто одно число (например, "42")
    if (tokens.size() == 1) {
        m_calc->add(tokens[0].toDouble(), 0.0);
        return;
    }

    // Проход 1: Вычисляем приоритетные операции (* и /)
    for (int i = 1; i < tokens.size(); i += 2) {
        QString op = tokens[i];
        if (op == "*" || op == "/") {
            double left = tokens[i - 1].toDouble();
            double right = tokens[i + 1].toDouble();

            if (op == "*") {
                m_calc->multiply(left, right);
            } else {
                m_calc->divide(left, right);
                if (m_calc->hasError()) {
                    return; // Ошибка (деление на ноль) уже излучена калькулятором
                }
            }

            // Заменяем три токена (a * b) на результат вычисления
            tokens[i - 1] = QString::number(m_calc->result(), 'g', 15);
            tokens.removeAt(i); // удаляем оператор
            tokens.removeAt(i); // удаляем правый операнд
            i -= 2;
        }
    }

    // Проход 2: Вычисляем оставшиеся операции (+ и -)
    for (int i = 1; i < tokens.size(); i += 2) {
        QString op = tokens[i];
        double left = tokens[i - 1].toDouble();
        double right = tokens[i + 1].toDouble();

        if (op == "+") {
            m_calc->add(left, right);
        } else if (op == "-") {
            m_calc->subtract(left, right);
        }

        tokens[i - 1] = QString::number(m_calc->result(), 'g', 15);
        tokens.removeAt(i);
        tokens.removeAt(i);
        i -= 2;
    }
}
