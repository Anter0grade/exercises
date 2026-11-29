#include <iostream>
#include <cmath>
#include <complex>
#include <iomanip>

struct quadratic_solution {
    double discriminant;
    std::complex<double> x1;
    std::complex<double> x2;
    double vertex_x;
    double vertex_y;
    bool valid;
};

double discriminant(double a, double b, double c) {
    return (b * b) - (4 * a * c);
}

quadratic_solution solve_quadratic(double a, double b, double c) {
    if (a == 0) {
        return {0, {}, {}, 0, 0, false};
    }

    double d = discriminant(a, b, c);

    std::complex<double> sqrt_d = std::sqrt(
        std::complex<double>(d, 0)
    );

    std::complex<double> x1 = (-b + sqrt_d) / (2 * a);
    std::complex<double> x2 = (-b - sqrt_d) / (2 * a);

    double vertex_x = -b / (2 * a);
    double vertex_y = a * vertex_x * vertex_x
                    + b * vertex_x + c;

    return {
        d,
        x1,
        x2,
        vertex_x,
        vertex_y,
        true
    };
}

void display_root(std::complex<double> root) {
    double real = root.real();
    double imag = root.imag();

    if (std::abs(imag) < 1e-10) {
        std::cout << real;
    } else if (std::abs(real) < 1e-10) {
        std::cout << imag << "i";
    } else {
        std::cout << real
                  << (imag < 0 ? " - " : " + ")
                  << std::abs(imag) << "i";
    }
}

int main() {
    double a, b, c;

    // 6x^2 + 3x + 4 two complex roots
    a = 6;
    b = 3;
    c = 4;

    quadratic_solution result = solve_quadratic(a, b, c);

    if (!result.valid) {
        std::cout << "Invalid equation: a cannot equal zero."
                  << std::endl;
        return 1;
    }

    std::cout << std::fixed << std::setprecision(4);

    std::cout << "\nroot 1: ";
    display_root(result.x1);

    std::cout << "\nroot 2: ";
    display_root(result.x2);

    std::cout << "\nvertex: ("
              << result.vertex_x << ", "
              << result.vertex_y << ")";

    std::cout << "\naxis of symmetry: x = "
              << result.vertex_x << std::endl;

    return 0;
}