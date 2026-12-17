
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <stdexcept>
#include <cmath>
#include <regex>

using namespace std;

string read(string prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s))
        throw runtime_error("End of input");
    return s;
}

double number(string prompt, bool positive = false) {
    string s = read(prompt);
    size_t pos;
    double v = stod(s, &pos);
    if (pos != s.size() || !isfinite(v) ||
        (positive && v <= 0))
        throw runtime_error("Invalid number");
    return v;
}

int integer(string prompt) {
    double v = number(prompt, true);
    if (v != floor(v) || v > 100000)
        throw runtime_error("Invalid integer");
    return static_cast<int>(v);
}

string color(string prompt, string def = "",
             bool hexOnly = false) {
    string s = read(prompt);
    if (s.empty()) s = def;

    if (regex_match(s, regex("#[0-9a-fA-F]{6}")))
        return s;

    if (!hexOnly && regex_match(s, regex(
        "none|black|white|red|green|blue|yellow|"
        "orange|purple|gray|grey|pink|brown|cyan|"
        "magenta|lime|navy|teal|silver|aqua|olive")))
        return s;

    throw runtime_error("Invalid color");
}

string interpolate(string a, string b, double t) {
    stringstream result;
    result << "#" << hex << setfill('0');

    for (int i = 1; i <= 5; i += 2) {
        int x = stoi(a.substr(i, 2), nullptr, 16);
        int y = stoi(b.substr(i, 2), nullptr, 16);
        result << setw(2)
               << int(round(x + (y - x) * t));
    }
    return result.str();
}

string rect(double x, double y, double w,
            double h, string fill,
            string stroke = "none", double sw = 1) {
    ostringstream s;
    s << "<rect x=\"" << x
      << "\" y=\"" << y
      << "\" width=\"" << w
      << "\" height=\"" << h
      << "\" fill=\"" << fill
      << "\" stroke=\"" << stroke
      << "\" stroke-width=\"" << sw
      << "\"/>\n";
    return s.str();
}

void saveSVG(int w, int h, string elements) {
    string name = read("File name: ");

    if (name.empty())
        throw runtime_error("Empty file name");

    if (name.size() < 4 ||
        name.substr(name.size() - 4) != ".svg")
        name += ".svg";

    ofstream file(name);
    if (!file)
        throw runtime_error("Cannot open file");

    file << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
         << "<svg xmlns=\"http://www.w3.org/2000/svg\""
         << " width=\"" << w
         << "\" height=\"" << h
         << "\" viewBox=\"0 0 " << w << " " << h
         << "\" overflow=\"hidden\">\n"
         << elements << "</svg>\n";

    if (!file)
        throw runtime_error("Write error");

    cout << "Saved: " << name << "\n";
}

void square(int w, int h) {
    double cx = number("Center X: ");
    double cy = number("Center Y: ");
    double side = number("Side: ", true);
    string stroke = color("Stroke color: ");
    string fill = color("Fill color: ");
    double sw = number("Stroke width: ", true);

    saveSVG(w, h, rect(cx - side / 2,
        cy - side / 2, side, side, fill, stroke, sw));
}

void nestedSquares(int w, int h) {
    double cx = number("Center X: ");
    double cy = number("Center Y: ");
    double side = number("Outer side: ", true);
    int n = integer("Number of squares: ");
    double d = number("Step: ", true);

    string a = color("Start color (#RRGGBB): ", "", true);
    string b = color("End color (#RRGGBB): ", "", true);
    double sw = number("Stroke width: ", true);

    string elements;

    for (int i = 0; i < n; i++) {
        double s = side - 2 * i * d;
        if (s <= 0) break;

        double t = n == 1 ? 0.0 : double(i) / (n - 1);

        elements += rect(cx - s / 2, cy - s / 2,
            s, s, "none", interpolate(a, b, t), sw);
    }

    saveSVG(w, h, elements);
}

void lineShape(int w, int h) {
    string mode = read("1 - Line, 2 - Polyline: ");
    ostringstream s;

    if (mode == "1") {
        double x1 = number("X1: ");
        double y1 = number("Y1: ");
        double x2 = number("X2: ");
        double y2 = number("Y2: ");

        s << "<line x1=\"" << x1
          << "\" y1=\"" << y1
          << "\" x2=\"" << x2
          << "\" y2=\"" << y2 << "\"";
    } else if (mode == "2") {
        s << "<polyline points=\"";
        int count = 0;

        while (true) {
            string p = read("Point X Y (empty to finish): ");
            if (p.empty()) break;

            istringstream input(p);
            double x, y;
            string extra;

            if (!(input >> x >> y) ||
                (input >> extra) ||
                !isfinite(x) || !isfinite(y))
                throw runtime_error("Invalid point");

            s << x << "," << y << " ";
            count++;
        }

        if (count < 2)
            throw runtime_error("Need at least two points");

        s << "\"";
    } else {
        throw runtime_error("Invalid mode");
    }

    string c = color("Line color: ");
    double sw = number("Stroke width: ", true);
    string style = read("Style (solid/dashed/dotted): ");

    s << " fill=\"none\" stroke=\"" << c
      << "\" stroke-width=\"" << sw << "\"";

    if (style == "dashed")
        s << " stroke-dasharray=\"10 5\"";
    else if (style == "dotted")
        s << " stroke-dasharray=\"1 5\""
          << " stroke-linecap=\"round\"";
    else if (style != "solid")
        throw runtime_error("Invalid style");

    s << "/>\n";
    saveSVG(w, h, s.str());
}

void chessboard(int w, int h) {
    int cell = integer("Cell size: ");
    string a = color("Color 1 (Enter = black): ", "#000000");
    string b = color("Color 2 (Enter = white): ", "#FFFFFF");

    string inv = read("Invert colors (0/1): ");

    if (inv != "0" && inv != "1")
        throw runtime_error("Invalid inversion mode");

    int inversion = inv == "1" ? 1 : 0;

    long long rows = (h + cell - 1) / cell;
    long long cols = (w + cell - 1) / cell;

    if (rows * cols > 1000000)
        throw runtime_error("Too many cells");

    string elements;

    for (int y = 0; y < h; y += cell) {
        for (int x = 0; x < w; x += cell) {
            int index = (x / cell + y / cell + inversion) % 2;
            elements += rect(x, y, cell, cell,
                             index == 0 ? a : b);
        }
    }

    saveSVG(w, h, elements);
}

int main() {
    while (true) {
        cout << "\n=== SVG Generator ===\n"
             << "1. Square\n"
             << "2. Nested squares\n"
             << "3. Line and polyline\n"
             << "4. Chessboard (Variant 2)\n"
             << "0. Exit\n";

        try {
            string choice = read("Choose: ");

            if (choice == "0") break;

            if (choice != "1" && choice != "2" &&
                choice != "3" && choice != "4")
                throw runtime_error("Invalid menu option");

            int w = integer("Canvas width: ");
            int h = integer("Canvas height: ");

            if (choice == "1") square(w, h);
            if (choice == "2") nestedSquares(w, h);
            if (choice == "3") lineShape(w, h);
            if (choice == "4") chessboard(w, h);
        }
        catch (const exception& e) {
            cout << "Error: " << e.what() << "\n";
            if (!cin) break;
        }
    }

    return 0;
}
