#include <QCoreApplication>
#include <QTextStream>
#include <QStringList>
#include <QFile>
#include <windows.h>
#include "calculator.h"
#include "parser.h"

// Справка для командного режима
void printCommandHelp(QTextStream& out) {
    out << "Доступные команды (Режим 1):\n";
    out << "  add <a> <b>   - сложение\n";
    out << "  sub <a> <b>   - вычитание\n";
    out << "  mul <a> <b>   - умножение\n";
    out << "  div <a> <b>   - деление\n";
    out << "  pow <a> <b> - степень\n";
    out << "  mode          - переключить режим (команды / выражения)\n";
    out << "  reset         - сброс\n";
    out << "  help          - эта справка\n";
    out << "  quit          - выход\n";
}

// Справка для режима выражений
void printExprHelp(QTextStream& out) {
    out << "Доступные команды (Режим 2):\n";
    out << "  <выражение>   - вычислить (например: 5 + 3 * 2)\n";
    out << "  mode          - переключить режим (команды / выражения)\n";
    out << "  reset         - сброс\n";
    out << "  help          - эта справка\n";
    out << "  quit          - выход\n";
}

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    QCoreApplication app(argc, argv);
    QTextStream in(stdin);
    QTextStream out(stdout);

    Calculator calc;
    Parser parser(&calc);

    // Переменная для хранения текущего режима:
    // false = ввод по командам, true = ввод выражений
    bool isExpressionMode = false;

    // 1. Вывод результата (показываем только в командном режиме,
    // чтобы в режиме выражений не дублировать промежуточные вычисления)
    QObject::connect(&calc, &Calculator::resultReady,
                     [&out, &isExpressionMode](double result) {
                         if (!isExpressionMode) {
                             out << "Результат: " << result << "\n";
                             out.flush();
                         }
                     });

    // 2. Вывод ошибок калькулятора (деление на ноль и т.д.)
    QObject::connect(&calc, &Calculator::errorOccurred,
                     [&out](const QString& msg) {
                         out << "Ошибка: " << msg << "\n";
                         out.flush();
                     });

    // 3. Вывод ошибок парсера
    QObject::connect(&parser, &Parser::parseError,
                     [&out](const QString& msg) {
                         out << "Ошибка синтаксиса: " << msg << "\n";
                         out.flush();
                     });

    out << "=== Консольный калькулятор на Qt ===\n";
    out << "Выберите начальный режим работы:\n";
    out << "  1 - Ввод по командам (add 5 3)\n";
    out << "  2 - Ввод выражений (5 + 3 * 2)\n";
    out << "Ваш выбор (1 или 2): ";
    out.flush();

    QString choice;
    if (in.readLineInto(&choice) && choice.trimmed() == "2") {
        isExpressionMode = true;
        out << "\nВыбран режим: Ввод выражений.\n";
        printExprHelp(out);
    } else {
        isExpressionMode = false;
        out << "\nВыбран режим: Ввод по командам.\n";
        printCommandHelp(out);
    }

    out << "\n> ";
    out.flush();

    QString line;
    while (in.readLineInto(&line)) {
        line = line.trimmed();

        if (line.isEmpty()) {
            out << "> ";
            out.flush();
            continue;
        }

        QString lowerLine = line.toLower();

        // Общие команды для обоих режимов
        if (lowerLine == "quit" || lowerLine == "exit") {
            out << "До свидания!\n";
            break;
        }
        if (lowerLine == "help") {
            if (isExpressionMode) printExprHelp(out);
            else printCommandHelp(out);
            out << "> ";
            out.flush();
            continue;
        }
        if (lowerLine == "reset") {
            calc.reset();
            if (isExpressionMode) {
                out << "Результат: " << calc.result() << "\n";
            }
            out << "> ";
            out.flush();
            continue;
        }
        if (lowerLine == "mode") {
            isExpressionMode = !isExpressionMode;
            out << "Режим переключён на: "
                << (isExpressionMode ? "Ввод выражений (5 + 3 * 2)\n" : "Ввод по командам (add 5 3)\n");
            out << "> ";
            out.flush();
            continue;
        }

        // --- ЛОГИКА ДЛЯ РЕЖИМА ВЫРАЖЕНИЙ ---
        if (isExpressionMode) {
            bool hadSyntaxError = false;
            auto conn = QObject::connect(&parser, &Parser::parseError, [&hadSyntaxError]() {
                hadSyntaxError = true;
            });

            parser.evaluate(line);
            QObject::disconnect(conn);

            if (!hadSyntaxError && !calc.hasError()) {
                out << "Результат: " << calc.result() << "\n";
            }
        }
        // --- ЛОГИКА ДЛЯ КОМАНДНОГО РЕЖИМА ---
        else {
            QStringList parts = line.split(' ', Qt::SkipEmptyParts);
            QString command = parts.value(0).toLower();

            if (parts.size() != 3) {
                out << "Ошибка: неверный формат. Используйте: <команда> <a> <b>\n> ";
                out.flush();
                continue;
            }

            bool ok1, ok2;
            double a = parts[1].toDouble(&ok1);
            double b = parts[2].toDouble(&ok2);

            if (!ok1 || !ok2) {
                out << "Ошибка: не удалось преобразовать операнды в числа\n> ";
                out.flush();
                continue;
            }

            if (command == "add") calc.add(a, b);
            else if (command == "sub") calc.subtract(a, b);
            else if (command == "mul") calc.multiply(a, b);
            else if (command == "div") calc.divide(a, b);
            else if (command == "pow") calc.power(a, b);
            else out << "Неизвестная команда: " << command << "\n";
        }

        out << "> ";
        out.flush();
    }

    return 0;
}