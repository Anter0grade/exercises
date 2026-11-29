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

    /*
    test cases: 
    input: 6x^2 + 3x + 4 = 0
        root 1: -0.2500 + 0.7773i
        root 2: -0.2500 - 0.7773i
        vertex: (-0.2500, 3.6250)
        axis of symmetry: x = -0.2500
    input: x^2 -5x + 6 = 0
        root 1: 3.0000
        root 2: 2.0000
        vertex: (2.5000, -0.2500)
        axis of symmetry: x = 2.5000

    input: x^2 - 9 = 0
        root 1: 3.0000
        root 2: -3.0000
        vertex: (-0.0000, -9.0000)
        axis of symmetry: x = -0.0000
    */

    a = 1;
    b = 0;
    c = -9;

    quadratic_solution result = solve_quadratic(a, b, c);

    if (!result.valid) {
        std::cout << "Invalid equation: a cannot equal zero."
                  << std::endl;
        return 1;
    }

    std::cout << std::fixed << std::setprecision(4);

    std::cout << "\n" << a << "x^2 + " << b << "x + " << c<< std::endl;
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