
#include <iostream>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <cmath>

#include <opencv2/opencv.hpp>


// find: |grad(u)|^2

cv::Mat compute_gradient_squared(const cv::Mat& u) {

    cv::Mat gradient_squared(
        u.size(),
        CV_64F,
        cv::Scalar(0)
    );

    int rows = u.rows;
    int cols = u.cols;

    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < cols; x++) {

            int xm = std::max(x - 1, 0);
            int xp = std::min(x + 1, cols - 1);

            int ym = std::max(y - 1, 0);
            int yp = std::min(y + 1, rows - 1);

            double gx =
                (u.at<double>(y, xp) -
                 u.at<double>(y, xm)) / 2.0;

            double gy =
                (u.at<double>(yp, x) -
                 u.at<double>(ym, x)) / 2.0;

            gradient_squared.at<double>(y, x) =
                gx * gx + gy * gy;
        }
    }

    return gradient_squared;
}


// Solve for u
//
// u - alpha * div(v^2 * grad(u)) = f
//
// Uses Gauss-Seidel iteration

void solve_u(
    const cv::Mat& f,
    cv::Mat& u,
    const cv::Mat& v,
    double alpha,
    int iterations
) {

    int rows = f.rows;
    int cols = f.cols;

    const int dx[4] = {-1, 1, 0, 0};
    const int dy[4] = {0, 0, -1, 1};

    for (int iter = 0; iter < iterations; iter++) {

        for (int y = 0; y < rows; y++) {
            for (int x = 0; x < cols; x++) {

                double vi = v.at<double>(y, x);
                double vi2 = vi * vi;

                double weighted_sum = 0.0;
                double weight_sum = 0.0;

                for (int k = 0; k < 4; k++) {

                    int nx = x + dx[k];
                    int ny = y + dy[k];

                    if (nx < 0 || nx >= cols ||
                        ny < 0 || ny >= rows) {
                        continue;
                    }

                    double vn = v.at<double>(ny, nx);
                    double vn2 = vn * vn;

                    double weight =
                        (vi2 + vn2) / 2.0;

                    weighted_sum +=
                        weight * u.at<double>(ny, nx);

                    weight_sum += weight;
                }

                double numerator =
                    f.at<double>(y, x) +
                    alpha * weighted_sum;

                double denominator =
                    1.0 + alpha * weight_sum;

                u.at<double>(y, x) =
                    numerator / denominator;
            }
        }
    }
}


// Solve for v
//
// -2*beta*epsilon*Laplacian(v)
// + (2*alpha*|grad(u)|^2
//    + beta/(2*epsilon))*v
// = beta/(2*epsilon)
//
// Uses Gauss-Seidel iteration


void solve_v(
    cv::Mat& v,
    const cv::Mat& gradient_squared,
    double alpha,
    double beta,
    double epsilon,
    int iterations
) {

    int rows = v.rows;
    int cols = v.cols;

    double gamma =
        2.0 * beta * epsilon;

    double constant_term =
        beta / (2.0 * epsilon);

    const int dx[4] = {-1, 1, 0, 0};
    const int dy[4] = {0, 0, -1, 1};

    for (int iter = 0; iter < iterations; iter++) {

        for (int y = 0; y < rows; y++) {
            for (int x = 0; x < cols; x++) {

                double grad2 =
                    gradient_squared.at<double>(y, x);

                double q =
                    2.0 * alpha * grad2 +
                    constant_term;

                double neighbor_sum = 0.0;
                int neighbor_count = 0;

                for (int k = 0; k < 4; k++) {

                    int nx = x + dx[k];
                    int ny = y + dy[k];

                    if (nx < 0 || nx >= cols ||
                        ny < 0 || ny >= rows) {
                        continue;
                    }

                    neighbor_sum +=
                        v.at<double>(ny, nx);

                    neighbor_count++;
                }

                double numerator =
                    constant_term +
                    gamma * neighbor_sum;

                double denominator =
                    q + gamma * neighbor_count;

                double new_value =
                    numerator / denominator;

                v.at<double>(y, x) =
                    std::clamp(new_value, 0.0, 1.0);
            }
        }
    }
}


// Ambrosio-Tortorelli algorithm
//
// Alternates between solving u and v


void ambrosio_tortorelli(
    const cv::Mat& f,
    cv::Mat& u,
    cv::Mat& v,
    double alpha,
    double beta,
    double epsilon,
    int outer_iterations,
    int u_iterations,
    int v_iterations
) {

    for (int iter = 0;
         iter < outer_iterations;
         iter++) {

        // Step 1: Solve for u
        solve_u(
            f,
            u,
            v,
            alpha,
            u_iterations
        );

        // Step 2: Calculate |grad(u)|^2
        cv::Mat gradient_squared =
            compute_gradient_squared(u);

        // Step 3: Solve for v
        solve_v(
            v,
            gradient_squared,
            alpha,
            beta,
            epsilon,
            v_iterations
        );

        std::cout
            << "Iteration "
            << iter + 1
            << " / "
            << outer_iterations
            << "\n";
    }
}


// Convert normalized double image to 8-bit image


cv::Mat convert_to_display(const cv::Mat& image) {

    cv::Mat result;

    image.convertTo(
        result,
        CV_8U,
        255.0
    );

    return result;
}


// Generate edge image from v
//
// Low v = potential boundary


cv::Mat compute_edge_image(const cv::Mat& v) {

    cv::Mat edges = 1.0 - v;

    cv::Mat normalized_edges;

    cv::normalize(
        edges,
        normalized_edges,
        0,
        255,
        cv::NORM_MINMAX
    );

    cv::Mat result;

    normalized_edges.convertTo(
        result,
        CV_8U
    );

    return result;
}


// Main


int main() {

    try {

        // Load grayscale image
        cv::Mat image = cv::imread(
            "input.png",
            cv::IMREAD_GRAYSCALE
        );

        if (image.empty()) {
            throw std::runtime_error(
                "Could not load input image"
            );
        }

        // Convert image to double precision [0,1]
        cv::Mat f;

        image.convertTo(
            f,
            CV_64F,
            1.0 / 255.0
        );

        // ------------------------------------------------
        // Define algorithm parameters
        // ------------------------------------------------

        double alpha = 2.0;
        double beta = 0.02;
        double epsilon = 1.5;

        int outer_iterations = 30;
        int u_iterations = 40;
        int v_iterations = 40;

        // ------------------------------------------------
        // Initialize u and v
        // ------------------------------------------------

        cv::Mat u = f.clone();

        cv::Mat v(
            image.size(),
            CV_64F,
            cv::Scalar(1.0)
        );

        // ------------------------------------------------
        // Run Ambrosio-Tortorelli
        // ------------------------------------------------

        std::cout
            << "\nStarting Ambrosio-Tortorelli...\n\n";

        ambrosio_tortorelli(
            f,
            u,
            v,
            alpha,
            beta,
            epsilon,
            outer_iterations,
            u_iterations,
            v_iterations
        );

        // ------------------------------------------------
        // Generate output images
        // ------------------------------------------------

        cv::Mat segmented =
            convert_to_display(u);

        cv::Mat edge_function =
            convert_to_display(v);

        cv::Mat edges =
            compute_edge_image(v);

        // ------------------------------------------------
        // Save results
        // ------------------------------------------------

        cv::imwrite(
            "segmented.png",
            segmented
        );

        cv::imwrite(
            "edge_function_v.png",
            edge_function
        );

        cv::imwrite(
            "edge_indicator.png",
            edges
        );

        // ------------------------------------------------
        // Display results
        // ------------------------------------------------

        cv::imshow(
            "Original Image",
            image
        );

        cv::imshow(
            "Segmented Image",
            segmented
        );

        cv::imshow(
            "Edge Function v",
            edge_function
        );

        cv::imshow(
            "Edge Indicator",
            edges
        );

        cv::waitKey(0);

    }

    catch (const std::exception& e) {

        std::cout
            << "Error: "
            << e.what()
            << "\n";

        return 1;
    }

    return 0;
}
