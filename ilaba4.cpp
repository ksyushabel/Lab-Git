#include <iostream>
#include <fstream>
#include <cmath>
#include <iomanip>
#include <vector>
#include <string>
#include <sstream>

using namespace std;

void checkValidInput() {
    if (cin.fail()) {
        throw "Incorrect input";
    }
}

void checkValidParams(int n) {
    if (n < 1) {
        throw "Error: n < 1";
    }
}

double calculate(double x, int n) {
    checkValidParams(n);

    if (x <= 0) {
        double y = 1.0;
        for (int i = 0; i < n; i++) {
            y *= (double(i) * i + i);
        }
        return y;
    }

    double y = 0.0;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (i + j == 0) {
                throw "Error: division by zero";
            }
            y += x / (i + j);
        }
    }
    return y;
}

// Нове: структура для збереження статистики по інтервалу
struct CalculationStats {
    int total;
    int success;
    int errors;
    bool hasSuccess;
    double minY;
    double maxY;
};

// Нове: оновлення статистики після кожного кроку
void updateStats(CalculationStats& stats, bool isSuccess, double y) {
    stats.total++;
    if (isSuccess) {
        stats.success++;
        if (!stats.hasSuccess) {
            stats.minY = y;
            stats.maxY = y;
            stats.hasSuccess = true;
        } else {
            if (y < stats.minY) stats.minY = y;
            if (y > stats.maxY) stats.maxY = y;
        }
    } else {
        stats.errors++;
    }
}

// Нове: форматування рядка результату для TXT або CSV
string formatResultLine(int k, double x, bool isSuccess, double y, const string& errorMsg, bool csvFormat) {
    ostringstream out;
    out << fixed << setprecision(6);
    if (csvFormat) {
        out << k << ";" << x << ";";
        if (isSuccess) out << "OK;" << y;
        else out << "ERROR;" << errorMsg;
    } else {
        out << "k = " << k << "; x = " << x << "; ";
        if (isSuccess) out << "y = " << y;
        else out << errorMsg;
    }
    return out.str();
}

// Нове: форматування підсумкової статистики
string formatSummaryLine(const CalculationStats& stats, bool csvFormat) {
    ostringstream out;
    out << fixed << setprecision(6);
    if (csvFormat) {
        out << "Summary;total=" << stats.total
            << ";success=" << stats.success
            << ";errors=" << stats.errors << ";";
        if (stats.hasSuccess) out << "min_y=" << stats.minY << ";max_y=" << stats.maxY;
        else out << "min_y=N/A;max_y=N/A";
    } else {
        out << "Summary: total = " << stats.total
            << ", success = " << stats.success
            << ", errors = " << stats.errors;
        if (stats.hasSuccess) out << ", min y = " << stats.minY << ", max y = " << stats.maxY;
        else out << ", min y = N/A, max y = N/A";
    }
    return out.str();
}

#ifndef UNIT_TEST

int main() {
    double a, b, h;
    int n;
    ofstream fout;

    try {
        cout << "Lab 4 (Variant 4) - Enter interval (a, b): ";
        cin >> a >> b;
        checkValidInput();

        cout << "Enter step h: ";
        cin >> h;
        checkValidInput();

        cout << "Enter integer n: ";
        cin >> n;
        checkValidInput();

        if (a > b || h <= 0) {
            throw "Error: invalid interval or step";
        }
        checkValidParams(n);

        // Змінено: перевірка відповіді як рядка, щоб відсікати зайві символи (наприклад yes)
        cout << "Save results to file? (y/n): ";
        string save;
        cin >> save;
        checkValidInput();
        if (save != "y" && save != "Y" && save != "n" && save != "N") {
            throw "Incorrect input: enter y or n";
        }
        bool saveToFile = (save == "y" || save == "Y");

        // Нове: вибір формату, режиму запису та імені файлу
        bool csvFormat = false;
        bool appendMode = false;
        string filename;

        if (saveToFile) {
            cout << "Choose file format (t = txt, c = csv): ";
            string format;
            cin >> format;
            checkValidInput();
            if (format != "t" && format != "T" && format != "c" && format != "C") {
                throw "Incorrect input: enter t or c";
            }
            csvFormat = (format == "c" || format == "C");

            cout << "Choose write mode (w = overwrite, a = append): ";
            string mode;
            cin >> mode;
            checkValidInput();
            if (mode != "w" && mode != "W" && mode != "a" && mode != "A") {
                throw "Incorrect input: enter w or a";
            }
            appendMode = (mode == "a" || mode == "A");

            cin.ignore(1000, '\n');
            string defaultName = csvFormat ? "results.csv" : "results.txt";
            cout << "Enter file name (Enter for default " << defaultName << "): ";
            getline(cin, filename);

            while (!filename.empty() && (filename.front() == ' ' || filename.front() == '\t')) {
                filename.erase(0, 1);
            }
            while (!filename.empty() && (filename.back() == ' ' || filename.back() == '\t' || filename.back() == '\r')) {
                filename.pop_back();
            }
            if (filename.empty()) {
                filename = defaultName;
            }
        }

        // Нове: буфер рядків результатів і статистика
        vector<string> resultLines;
        CalculationStats stats = {0, 0, 0, false, 0.0, 0.0};

        double eps = h * 1e-9;
        for (int k = 0; a + k * h <= b + eps; k++) {
            double x = a + k * h;
            if (fabs(x) < eps) x = 0.0;

            try {
                double y = calculate(x, n);

                // Змінено: оновлення статистики та збереження рядка в пам'яті
                updateStats(stats, true, y);
                string consoleLine = formatResultLine(k, x, true, y, "", false);
                resultLines.push_back(csvFormat ? formatResultLine(k, x, true, y, "", true) : consoleLine);
                cout << consoleLine << endl;
            }
            catch (const char* ex) {
                // Змінено: запис помилки в статистику і буфер без зупинки циклу
                updateStats(stats, false, 0.0);
                string consoleLine = formatResultLine(k, x, false, 0.0, ex, false);
                resultLines.push_back(csvFormat ? formatResultLine(k, x, false, 0.0, ex, true) : consoleLine);
                cout << consoleLine << endl;
            }
        }

        // Нове: вивід підсумкової статистики в консоль
        cout << formatSummaryLine(stats, false) << endl;

        // Змінено: запис заголовка, рядків з буфера та статистики у файл
        if (saveToFile) {
            bool isEmpty = true;
            if (appendMode) {
                ifstream fin(filename);
                char ch;
                if (fin.is_open() && fin.get(ch)) {
                    isEmpty = false;
                }
                fin.close();
            }

            if (appendMode) {
                fout.open(filename, ios::app);
            } else {
                fout.open(filename);
            }
            if (!fout.is_open()) {
                throw "Error: cannot open file";
            }

            fout << fixed << setprecision(6);

            if (appendMode && !isEmpty && !csvFormat) {
                fout << endl;
            }

            if (csvFormat) {
                fout << "Session;a=" << a << ";b=" << b << ";h=" << h << ";n=" << n << endl;
                if (!appendMode || isEmpty) {
                    fout << "k;x;status;result" << endl;
                }
            } else {
                fout << "a = " << a << ", b = " << b << ", h = " << h << ", n = " << n << endl;
            }

            for (size_t i = 0; i < resultLines.size(); i++) {
                fout << resultLines[i] << endl;
            }

            fout << formatSummaryLine(stats, csvFormat) << endl;

            fout.close();
            if (!fout) {
                throw "Error: writing to file failed";
            }
            cout << "Results saved to " << filename << endl;
        }
    }
    catch (const char* ex) {
        if (fout.is_open()) fout.close();
        cout << ex << endl;
        return -1;
    }
    catch (...) {
        if (fout.is_open()) fout.close();
        cout << "Unknown error" << endl;
        return -2;
    }

    return 0;
}

#endif