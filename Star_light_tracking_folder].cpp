////#include <opencv2/opencv.hpp>
//#include <iostream>
//#include <vector>
//#include <cmath>
//#include <algorithm>
//#include <tuple>
//#include <unordered_map>
//#include <set>
//#include <fstream>
//#include <sstream>
//#include <iomanip>
//#include <map>
//#include <string>
//#include <unordered_set>
//#include <cctype>
//#include<opencv2/opencv.hpp>
//
//#include <Eigen>
//#include <fitsio.h>   // CFITSIO
//
//#include <filesystem>   // NEW: for folder iteration
//namespace fs = std::filesystem;
//
//using namespace std;
//using namespace cv;
//using namespace Eigen;
//
//// ======================================================
//// CONSTANTS
//// ======================================================
//const double f = 0.1349794;           // Focal length in meters
//const double pixel_size = 4.54e-6;    // Pixel size in meters
//const double focal_length = 0.1349794;
//const double fov = 6.78;
//int window_padding_tracking = 3;
//
//// Threshold params for centroiding (tracking)
//double kt1 = 0.9;
//double kt2 = 0.9;
//double kt3 = 0;
//
//// lisa threshold (LIS stage)
//double k1 = 1.5;
//double k2 = 1.5;
//double k3 = 0;
//
//// ======================================================
//// STRUCTS
//// ======================================================
//struct Star {
//    cv::Point2d centroid;
//    double B_00;
//    double B_11;
//    int index;
//};
//
//struct StarData {
//    double angle;
//    int base_id;
//    int ostar_id;
//};
//
//struct StarData2 {
//    double angle;   // unused but safe to keep
//    int base_id;
//    double base_ra;
//    double base_dec;
//};
//
//struct StarDataN {
//    int baseID;
//    float interAngle;
//    int oStarID;
//    double baseRA;
//    double baseDEC;
//    double oStarRA;
//    double oStarDEC;
//};
//
//// ======================================================
//// EXTERNAL ATTITUDE → GEO CONVERSION
//// ======================================================
//extern "C" {
//    void quatTimeToLatLon(const char* timestring, double quaternion[4],
//        double* latitude, double* longitude);
//}
//
//// ======================================================
//// HELPERS
//// ======================================================
//
//bool ends_with(const std::string& s, const std::string& suffix) {
//    if (s.size() < suffix.size()) return false;
//    return std::equal(suffix.rbegin(), suffix.rend(), s.rbegin(),
//        [](char a, char b) { return std::tolower(a) == std::tolower(b); });
//}
//
//// ------------------------------------------------------
//// Load FITS → 8-bit grayscale Mat
//// ------------------------------------------------------
//bool loadFITSAsMat(const std::string& filename, cv::Mat& img_og)
//{
//    fitsfile* fptr = nullptr;
//    int status = 0;
//
//    if (fits_open_file(&fptr, filename.c_str(), READONLY, &status)) {
//        fits_report_error(stderr, status);
//        return false;
//    }
//
//    int bitpix = 0, naxis = 0;
//    long naxes[3] = { 1,1,1 };
//
//    if (fits_get_img_param(fptr, 3, &bitpix, &naxis, naxes, &status)) {
//        fits_report_error(stderr, status);
//        fits_close_file(fptr, &status);
//        return false;
//    }
//
//    if (naxis < 2) {
//        std::cerr << "Error: FITS image has less than 2 dimensions.\n";
//        fits_close_file(fptr, &status);
//        return false;
//    }
//
//    long width = naxes[0];
//    long height = naxes[1];
//    long nelements = width * height;
//
//    std::vector<float> buffer(nelements);
//    long fpixel[3] = { 1,1,1 };
//    int anynul = 0;
//
//    if (fits_read_pix(fptr, TFLOAT, fpixel, nelements, nullptr,
//        buffer.data(), &anynul, &status)) {
//        fits_report_error(stderr, status);
//        fits_close_file(fptr, &status);
//        return false;
//    }
//
//    fits_close_file(fptr, &status);
//
//    cv::Mat img32f(height, width, CV_32F, buffer.data());
//    img32f = img32f.clone(); // own memory
//
//    double minVal, maxVal;
//    cv::minMaxLoc(img32f, &minVal, &maxVal);
//    if (maxVal - minVal < 1e-12) {
//        img_og = cv::Mat::zeros(height, width, CV_8U);
//        return true;
//    }
//
//    cv::Mat img_norm;
//    img32f.convertTo(img_norm, CV_32F, 1.0 / (maxVal - minVal),
//        -minVal / (maxVal - minVal));
//    img_norm.convertTo(img_og, CV_8U, 255.0);
//
//    return true;
//}
//
//// ------------------------------------------------------
//// CSV – RA/DEC loader for NarrowFOV_StarCatalog.csv
//// Columns: interAngle,BaseID,OStarID,BaseRA,BaseDEC,OStarRA,OStarDEC,RotationAngle
//// ------------------------------------------------------
//std::vector<StarData2> load_dataset(const std::string& file_path) {
//    std::vector<StarData2> dataset;
//    std::ifstream file(file_path);
//    if (!file.is_open()) {
//        std::cerr << "Error: cannot open " << file_path << "\n";
//        return dataset;
//    }
//
//    std::string line;
//    std::getline(file, line);  // skip header
//
//    while (std::getline(file, line)) {
//        std::stringstream ss(line);
//        std::string cell;
//        StarData2 data;
//
//        // interAngle
//        std::getline(ss, cell, ',');
//        if (cell.empty()) continue;
//        data.angle = std::stod(cell);
//
//        // BaseID
//        std::getline(ss, cell, ',');
//        if (cell.empty()) continue;
//        data.base_id = std::stoi(cell);
//
//        // OStarID
//        std::getline(ss, cell, ','); // skip
//        // BaseRA
//        std::getline(ss, cell, ',');
//        data.base_ra = std::stod(cell);
//        // BaseDEC
//        std::getline(ss, cell, ',');
//        data.base_dec = std::stod(cell);
//        // OStarRA
//        std::getline(ss, cell, ','); // ignore
//        // OStarDEC
//        std::getline(ss, cell, ','); // ignore
//
//        dataset.push_back(data);
//    }
//    return dataset;
//}
//
//std::vector<StarData2> find_ra_dec(const std::vector<int>& star_ids,
//    const std::vector<StarData2>& database) {
//    std::vector<StarData2> ra_dec;
//    for (const auto& id : star_ids) {
//        for (const auto& d : database) {
//            if (d.base_id == id) {
//                ra_dec.push_back(d);
//                break;
//            }
//        }
//    }
//    return ra_dec;
//}
//
//// ------------------------------------------------------
//// CSV – basic angle + IDs loader
//// ------------------------------------------------------
//std::vector<StarData> readCSV(const std::string& filename)
//{
//    std::vector<StarData> data;
//    std::ifstream file(filename);
//    if (!file.is_open()) {
//        std::cerr << "Error opening CSV: " << filename << "\n";
//        return data;
//    }
//
//    std::string line;
//    std::getline(file, line);  // skip header
//
//    while (std::getline(file, line))
//    {
//        std::stringstream ss(line);
//        std::string temp;
//        StarData s;
//
//        // interAngle
//        std::getline(ss, temp, ',');
//        if (temp.empty()) continue;
//        s.angle = std::stod(temp);
//
//        // BaseID
//        std::getline(ss, temp, ',');
//        if (temp.empty()) continue;
//        s.base_id = std::stoi(temp);
//
//        // OStarID
//        std::getline(ss, temp, ',');
//        if (temp.empty()) continue;
//        s.ostar_id = std::stoi(temp);
//
//        // Skip RA/DEC/OStar stuff & rotation
//        std::getline(ss, temp, ',');
//        std::getline(ss, temp, ',');
//        std::getline(ss, temp, ',');
//        std::getline(ss, temp, ',');
//
//        data.push_back(s);
//    }
//    return data;
//}
//
//// ------------------------------------------------------
//// Filter pairs by angle ± tolerance (cached catalog)
//// ------------------------------------------------------
//std::vector<std::pair<int, int>> fetch_data_from_csv(
//    const std::string& filename, double angle, double tol)
//{
//    static std::vector<StarData> cache;
//    static std::string cached_name;
//
//    if (filename != cached_name) {
//        cache = readCSV(filename);
//        cached_name = filename;
//    }
//
//    std::vector<std::pair<int, int>> out;
//    for (const auto& s : cache) {
//        if (std::abs(s.angle - angle) <= tol) {
//            out.emplace_back(s.base_id, s.ostar_id);
//        }
//    }
//    return out;
//}
//
//// ------------------------------------------------------
//// coordinate transforms
//// ------------------------------------------------------
//std::pair<double, double> convert_to_pixels(
//    const std::pair<double, double>& centroid,
//    double camera_pixel_width_meters,
//    const std::pair<int, int>& camera_pixels_length)
//{
//    // centroid = (col, row)
//    double hrz = centroid.first;
//    double vrt = centroid.second;
//    hrz = (hrz - camera_pixels_length.first / 2.0 + 0.5) * camera_pixel_width_meters;
//    vrt = (vrt - camera_pixels_length.second / 2.0 + 0.5) * camera_pixel_width_meters;
//    return { hrz, vrt };
//}
//
//// used when coordinates are already in a centered coordinate system (u,v)
//std::pair<double, double> convert_to_pixels_sc(
//    const std::pair<double, double>& centroid,
//    double camera_pixel_width_meters,
//    const std::pair<int, int>& /*camera_pixels_length*/)
//{
//    double u = centroid.first * camera_pixel_width_meters;
//    double v = centroid.second * camera_pixel_width_meters;
//    return { u, v };
//}
//
//// ------------------------------------------------------
//// angles / unit vectors
//// ------------------------------------------------------
//std::vector<double> calculate_unit_vector_uvf(double u, double v, double f) {
//    double mag = std::sqrt(u * u + v * v + f * f);
//    return { u / mag, v / mag, f / mag };
//}
//
//std::array<double, 3> calculate_unit_vector_uvf2(double u, double v, double f) {
//    double mag = std::sqrt(u * u + v * v + f * f);
//    return { u / mag, v / mag, f / mag };
//}
//
//double calculate_angle_between_vectors(const std::vector<double>& a,
//    const std::vector<double>& b)
//{
//    double dot = a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
//    double maga = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
//    double magb = std::sqrt(b[0] * b[0] + b[1] * b[1] + b[2] * b[2]);
//    double cosang = dot / (maga * magb);
//    cosang = std::max(-1.0, std::min(1.0, cosang));
//    return std::acos(cosang) * (180.0 / CV_PI);
//}
//
//std::array<double, 3> calculateUnitVector(double ra_deg, double dec_deg) {
//    double ra = ra_deg * CV_PI / 180.0;
//    double dec = dec_deg * CV_PI / 180.0;
//    double x = std::cos(ra) * std::cos(dec);
//    double y = std::sin(ra) * std::cos(dec);
//    double z = std::sin(dec);
//    return { x,y,z };
//}
//
//void sort_by_first_element(std::vector<std::pair<int, int>>& v) {
//    std::sort(v.begin(), v.end(),
//        [](auto& a, auto& b) { return a.first < b.first; });
//}
//
//// ------------------------------------------------------
//// Generate combinations from set_12 & set_13
//// ------------------------------------------------------
//std::vector<std::vector<int>> generate_combinations(
//    const std::vector<std::pair<int, int>>& set_12,
//    const std::vector<std::pair<int, int>>& set_13)
//{
//    std::vector<std::vector<int>> combos;
//    for (const auto& p12 : set_12) {
//        for (const auto& p13 : set_13) {
//            if (p12.first == p13.first || p12.first == p13.second) {
//                int n = (p12.first == p13.first) ? p13.second : p13.first;
//                combos.push_back({ p12.first, p12.second, n });
//            }
//            else if (p12.second == p13.first || p12.second == p13.second) {
//                int n = (p12.second == p13.first) ? p13.second : p13.first;
//                combos.push_back({ p12.second, p12.first, n });
//            }
//        }
//    }
//    return combos;
//}
//
//// ------------------------------------------------------
//// QUEST implementation
//// ------------------------------------------------------
//std::tuple<std::vector<double>, Matrix3d, double>
//my_quest(const VectorXd& ai, const MatrixXd& bi, const MatrixXd& ri)
//{
//    int N = static_cast<int>(std::min<long long>(
//        ai.size(),
//        std::min<long long>(bi.cols(), ri.cols())
//    ));
//
//    if (N <= 0) {
//        throw std::runtime_error("my_quest: no valid vector pairs (N <= 0)");
//    }
//
//    MatrixXd B = MatrixXd::Zero(3, 3);
//
//    for (int k = 0; k < N; ++k) {
//        B += ai[k] * bi.col(k) * ri.col(k).transpose();
//    }
//
//    double landazero = 0.0;
//    for (int k = 0; k < N; ++k) landazero += ai[k];
//
//    double landamax = landazero;
//    double To = landamax + B.trace();
//
//    MatrixXd S = B + B.transpose();
//
//    Vector3d Z(
//        B(1, 2) - B(2, 1),
//        B(2, 0) - B(0, 2),
//        B(0, 1) - B(1, 0)
//    );
//
//    MatrixXd identity = MatrixXd::Identity(3, 3);
//    MatrixXd tempMatrix = To * identity - S;
//
//    MatrixXd adjugate_matrix =
//        tempMatrix.determinant() *
//        tempMatrix.inverse().transpose();
//
//    Vector3d X = adjugate_matrix * Z;
//    double gama = tempMatrix.determinant();
//
//    VectorXd qopt(4);
//    double norm_X = X.norm();
//    double sum_gama_X = gama * gama + norm_X * norm_X;
//
//    if (sum_gama_X < 1e-10) {
//        qopt.head<3>() = Vector3d::Zero();
//        qopt(3) = 0.0;
//    }
//    else {
//        double factor = 1.0 / std::sqrt(sum_gama_X);
//        qopt.head<3>() = factor * X;
//        qopt(3) = factor * gama;
//    }
//
//    Vector3d q = qopt.head<3>();
//    double q4 = qopt(3);
//
//    Matrix3d qx;
//    qx << 0, -q(2), q(1),
//        q(2), 0, -q(0),
//        -q(1), q(0), 0;
//
//    Matrix3d R =
//        (q4 * q4 - q.dot(q)) * Matrix3d::Identity()
//        + 2.0 * q * q.transpose()
//        - 2.0 * q4 * qx;
//
//    double J = 0.0;
//    for (int p = 0; p < N; ++p) {
//        J += ai[p] * std::pow((bi.col(p) - R * ri.col(p)).norm(), 2);
//    }
//
//    return { { qopt(0), qopt(1), qopt(2), qopt(3) }, R, J };
//}
//
//MatrixXd convertToMatrixXd(const std::vector<std::array<double, 3>>& v)
//{
//    MatrixXd M(3, static_cast<int>(v.size()));
//    for (size_t i = 0; i < v.size(); ++i) {
//        M(0, i) = v[i][0];
//        M(1, i) = v[i][1];
//        M(2, i) = v[i][2];
//    }
//    return M;
//}
//
//// ------------------------------------------------------
//// CSV parse for neighbour star search
//// ------------------------------------------------------
//std::vector<StarDataN> parseCSV(const std::string& filename)
//{
//    std::vector<StarDataN> database;
//    std::ifstream file(filename);
//
//    if (!file.is_open()) {
//        std::cerr << "Error opening: " << filename << "\n";
//        return database;
//    }
//
//    std::string line;
//    getline(file, line); // skip header
//
//    while (getline(file, line)) {
//        if (line.empty()) continue;
//
//        std::stringstream ss(line);
//        std::string cell;
//        StarDataN row;
//
//        // Column 0: interAngle
//        getline(ss, cell, ',');
//        if (cell.empty()) continue;
//        row.interAngle = std::stof(cell);
//
//        // Column 1: BaseID
//        getline(ss, cell, ',');
//        if (cell.empty()) continue;
//        row.baseID = std::stoi(cell);
//
//        // Column 2: OStarID
//        getline(ss, cell, ',');
//        if (cell.empty()) continue;
//        row.oStarID = std::stoi(cell);
//
//        // Column 3: BaseRA
//        getline(ss, cell, ',');
//        if (cell.empty()) continue;
//        row.baseRA = std::stod(cell);
//
//        // Column 4: BaseDEC
//        getline(ss, cell, ',');
//        if (cell.empty()) continue;
//        row.baseDEC = std::stod(cell);
//
//        // Column 5: OStarRA
//        getline(ss, cell, ',');
//        if (cell.empty()) continue;
//        row.oStarRA = std::stod(cell);
//
//        // Column 6: OStarDEC
//        getline(ss, cell, ',');
//        if (cell.empty()) continue;
//        row.oStarDEC = std::stod(cell);
//
//        // Column 7: RotationAngle → safe skip
//        getline(ss, cell, ',');
//
//        database.push_back(row);
//    }
//
//    return database;
//}
//
//
//std::tuple<int, double, double> findNeighborStar(const StarDataN& row, int starID)
//{
//    if (row.baseID == starID) {
//        return { row.oStarID, row.oStarRA, row.oStarDEC };
//    }
//    else if (row.oStarID == starID) {
//        return { row.baseID, row.baseRA, row.baseDEC };
//    }
//    return { -1,-1.0,-1.0 };
//}
//
//Eigen::VectorXd convertMatToEigenVector(const cv::Mat& mat) {
//    int size = mat.rows > 1 ? mat.rows : mat.cols;
//    Eigen::VectorXd v(size);
//    if (mat.rows > 1) {
//        for (int i = 0; i < size; ++i)
//            v(i) = mat.at<double>(i, 0);
//    }
//    else {
//        for (int i = 0; i < size; ++i)
//            v(i) = mat.at<double>(0, i);
//    }
//    return v;
//}
//
//// ------------------------------------------------------
//// Great-circle distance
//// ------------------------------------------------------
//double calculateDistance(double lat1, double lon1,
//    double lat2, double lon2)
//{
//    double lat1Rad = lat1 * CV_PI / 180.0;
//    double lon1Rad = lon1 * CV_PI / 180.0;
//    double lat2Rad = lat2 * CV_PI / 180.0;
//    double lon2Rad = lon2 * CV_PI / 180.0;
//
//    double dLat = lat2Rad - lat1Rad;
//    double dLon = lon2Rad - lon1Rad;
//
//    double a = sin(dLat / 2) * sin(dLat / 2) +
//        cos(lat1Rad) * cos(lat2Rad) * sin(dLon / 2) * sin(dLon / 2);
//    double c = 2 * atan2(sqrt(a), sqrt(1 - a));
//    return 6371000.0 * c;
//}
//
//// ------------------------------------------------------
//// Moment B_kl
//// ------------------------------------------------------
//double calculate_moments_and_bkl(const cv::Mat& win, int k, int l)
//{
//    double B_kl = 0.0;
//    int h = win.rows, w = win.cols;
//    for (int y = 0; y < h; ++y) {
//        const uchar* rowp = win.ptr<uchar>(y);
//        for (int x = 0; x < w; ++x) {
//            B_kl += std::pow(x, k) * std::pow(y, l) * rowp[x];
//        }
//    }
//    return B_kl;
//}
//
//std::string extractTimestamp(const std::string& image_path)
//{
//    // Find last slash or backslash
//    size_t lastSlash = image_path.find_last_of("/\\");
//    std::string filename = (lastSlash == std::string::npos)
//        ? image_path
//        : image_path.substr(lastSlash + 1);
//
//    // Remove extension
//    size_t dot = filename.find_last_of('.');
//    if (dot != std::string::npos)
//        filename = filename.substr(0, dot);
//
//    return filename;   // <-- timestamp only
//}
//
//std::string buildTimeStringFromFITSPath(const std::string& image_path)
//{
//    // Extract file name
//    size_t pos = image_path.find_last_of("\\/");
//    std::string filename = (pos == std::string::npos)
//        ? image_path
//        : image_path.substr(pos + 1);
//
//    // Strip extension
//    size_t dot = filename.find_last_of('.');
//    std::string raw = (dot == std::string::npos)
//        ? filename
//        : filename.substr(0, dot);
//
//    // Basic safety
//    if (raw.size() < 15) {
//        // Fallback: return as-is
//        return raw;
//    }
//
//    std::string day = raw.substr(0, 2);
//    std::string month = raw.substr(2, 2);
//    std::string year = raw.substr(4, 4);
//    std::string rest = raw.substr(8);   // "T..."
//
//    return year + month + day + rest;    // YYYYMMDDTHHMMSSmmm
//}
//
//// ======================================================
//// MAIN
//// ======================================================
//int main()
//{
//    // --------------------------------------------------
//    // 0) Folder + CSV setup
//    // --------------------------------------------------
//    std::string folder_path =
//        R"(C:\Users\AnamArif\Desktop\cellnav\home_project\home_project\20251117T172622Z\)"; // TODO: change if needed
//
//    std::string csv_output_path = "results_star_light.csv";
//    std::ofstream csv(csv_output_path);
//    if (!csv.is_open()) {
//        std::cerr << "Error: cannot open CSV output file: " << csv_output_path << "\n";
//        return -1;
//    }
//
//    // Header: FileName, Latitude, Longitude, Distance, Q0, Q1, Q2, Q3, StarIDs
//    csv << "FileName,Latitude,Longitude,Distance,Q0,Q1,Q2,Q3,StarIDs\n";
//
//    // --------------------------------------------------
//    // Loop over all FITS files in folder
//    // --------------------------------------------------
//    // Loop over all FITS files in ALL subfolders
//    for (const auto& entry : fs::recursive_directory_iterator(folder_path))
//    {
//        if (!entry.is_regular_file())
//            continue;
//
//        std::string image_path = entry.path().string();
//
//        // Filter FITS
//        if (!(ends_with(image_path, ".fits") || ends_with(image_path, ".fit")))
//            continue;
//
//        std::string file_name_only = entry.path().filename().string();
//
//        std::cout << "\n====================================================\n";
//        std::cout << "PROCESSING FILE: " << image_path << "\n";
//        std::cout << "====================================================\n";
//
//        // (rest of your processing code)
//    
//
//
//        // --------------------------------------------------
//        // 1) Load FITS image
//        // --------------------------------------------------
//        cv::Mat img_og;
//        if (!loadFITSAsMat(image_path, img_og)) {
//            std::cerr << "Failed to load FITS image: " << image_path << std::endl;
//            continue;
//        }
//
//        std::pair<int, int> pixels_length = { img_og.cols, img_og.rows };
//        std::cout << "Image size: " << pixels_length.first << " x " << pixels_length.second << "\n";
//
//        // --------------------------------------------------
//        // 2) LIS: Threshold & connected components (star detection)
//        // --------------------------------------------------
//        cv::Scalar mean, stddev;
//        cv::meanStdDev(img_og, mean, stddev);
//        double threshold_value = (k1 * mean[0] + k2 * stddev[0] + k3);
//
//        cv::Mat img_thr = img_og.clone();
//        for (int y = 0; y < img_og.rows; ++y) {
//            uchar* rowp = img_thr.ptr<uchar>(y);
//            const uchar* origp = img_og.ptr<uchar>(y);
//            for (int x = 0; x < img_og.cols; ++x) {
//                if (origp[x] < threshold_value)
//                    rowp[x] = 0;
//            }
//        }
//
//        cv::Mat labels, stats, centroids;
//        int num_labels = cv::connectedComponentsWithStats(img_thr, labels, stats, centroids);
//
//        std::vector<int> counts(num_labels, 0);
//        for (int i = 0; i < img_og.rows; ++i) {
//            const int* rowp = labels.ptr<int>(i);
//            for (int j = 0; j < img_og.cols; ++j) {
//                int label = rowp[j];
//                if (label >= 0 && label < num_labels)
//                    counts[label]++;
//            }
//        }
//
//        int pixel_threshold_value = 7;
//        std::vector<cv::Point2d> approx_centroids;
//        std::vector<int> grouping;
//        for (int i = 1; i < num_labels; ++i) {
//            if (counts[i] > pixel_threshold_value && counts[i] < 550) {
//                approx_centroids.emplace_back(
//                    centroids.at<double>(i, 0),
//                    centroids.at<double>(i, 1)
//                );
//                grouping.push_back(i);
//            }
//        }
//
//        std::vector<Star> stars;
//        for (size_t i = 0; i < approx_centroids.size(); ++i) {
//            int cx = std::round(approx_centroids[i].x);
//            int cy = std::round(approx_centroids[i].y);
//
//            cv::Mat mask = (labels == grouping[i]);
//            std::vector<cv::Point> pts;
//            cv::findNonZero(mask, pts);
//            if (pts.empty()) continue;
//            cv::Rect bbox = cv::boundingRect(pts);
//
//            int padding = 1;
//            int window_size = std::max(bbox.height, bbox.width) + 2 * padding;
//            int half = window_size / 2;
//
//            int x1 = std::max(0, cx - half);
//            int y1 = std::max(0, cy - half);
//            int x2 = std::min(img_og.cols - 1, cx + half);
//            int y2 = std::min(img_og.rows - 1, cy + half);
//
//            if (x2 <= x1 || y2 <= y1) continue;
//            cv::Rect roi(x1, y1, x2 - x1, y2 - y1);
//            cv::Mat window = img_og(roi);
//
//            double B_00 = calculate_moments_and_bkl(window, 0, 0);
//            if (B_00 == 0.0) continue;
//
//            double B_10 = calculate_moments_and_bkl(window, 1, 0) / B_00;
//            double B_01 = calculate_moments_and_bkl(window, 0, 1) / B_00;
//            double B_11 = calculate_moments_and_bkl(window, 1, 1);
//
//            double cX = B_10 + (cx - half);
//            double cY = B_01 + (cy - half);
//            stars.push_back({ cv::Point2d(cX,cY), B_00, B_11, (int)i });
//        }
//
//        std::sort(stars.begin(), stars.end(),
//            [](const Star& a, const Star& b) { return a.B_00 > b.B_00; });
//
//        std::cout << "\nALL SORTED CENTROIDS (" << stars.size() << "):\n";
//        for (size_t i = 0; i < stars.size(); ++i) {
//            const Star& s = stars[i];
//            std::cout << i + 1 << ". Centroid: ("
//                << std::fixed << std::setprecision(13)
//                << s.centroid.x << ", " << s.centroid.y
//                << ")  |  B_00: " << s.B_00
//                << " | B_11: " << s.B_11
//                << " | Index: " << s.index << "\n";
//        }
//        std::cout << "--------------------------------------------------\n";
//
//        if (stars.size() < 4) {
//            std::cerr << "Not enough stars detected (need at least 4). Skipping.\n";
//            continue;
//        }
//
//        std::vector<Star> top4Stars(stars.begin(), stars.begin() + 4);
//        std::vector<std::pair<double, double>> centroid_real;
//
//        std::cout << "Top 4 Stars Sorted by B_00:\n";
//        for (size_t i = 0; i < top4Stars.size(); ++i) {
//            const Star& s = top4Stars[i];
//            std::cout << " | Centroid: " << std::fixed << std::setprecision(13)
//                << s.centroid.x << ", " << s.centroid.y
//                << " | B_11: " << s.B_11 << " | Index: " << s.index << "\n";
//            centroid_real.emplace_back(s.centroid.x, s.centroid.y);
//        }
//
//        // --------------------------------------------------
//        // 3) Compute inter-star angles between top-4 stars
//        // --------------------------------------------------
//        std::vector<std::tuple<double, double>> shifted_centroid;
//        for (auto& c : centroid_real) {
//            double col = c.first;
//            double row = c.second;
//            double col_shifted = (img_og.cols / 2.0) - col;
//            double row_shifted = row - (img_og.rows / 2.0);
//            shifted_centroid.emplace_back(col_shifted, row_shifted);
//        }
//
//        std::cout << "\nShifted Centroids:\n";
//        for (auto& [c, r] : shifted_centroid) {
//            std::cout << std::fixed << std::setprecision(12)
//                << "Col_Shifted: " << c << ", Row_Shifted: " << r << "\n";
//        }
//
//        std::unordered_map<std::string, double> angleMap;
//        std::vector<double> angles;
//        std::vector<std::string> names = { "12","13","14","23","24","34" };
//
//        for (size_t i = 0; i < centroid_real.size(); ++i) {
//            for (size_t j = i + 1; j < centroid_real.size(); ++j) {
//                auto [x1, y1] = centroid_real[i];
//                auto [x2, y2] = centroid_real[j];
//
//                auto [u1, v1] = convert_to_pixels({ x1,y1 }, pixel_size, pixels_length);
//                auto [u2, v2] = convert_to_pixels({ x2,y2 }, pixel_size, pixels_length);
//
//                auto uv1 = calculate_unit_vector_uvf(u1, v1, f);
//                auto uv2 = calculate_unit_vector_uvf(u2, v2, f);
//
//                double ang = calculate_angle_between_vectors(uv1, uv2);
//                angles.push_back(ang);
//
//                std::string key = std::to_string(i + 1) + std::to_string(j + 1);
//                angleMap[key] = ang;
//                std::cout << "Angle " << key << ": " << ang << " deg\n";
//            }
//        }
//
//        // --------------------------------------------------
//        // 4) Match these angles to catalog (LIS matching)
//        // --------------------------------------------------
//        std::string csvFile =
//            R"(C:\Users\AnamArif\Downloads\NarrowFOV_StarCatalog.csv)";
//        double angle_tolerance = 0.04;
//
//        std::unordered_map<std::string, std::vector<std::pair<int, int>>> angle_tables;
//        for (size_t i = 0; i < angles.size(); ++i) {
//            auto data_pairs = fetch_data_from_csv(csvFile, angles[i], angle_tolerance);
//            angle_tables[names[i]] = data_pairs;
//        }
//        for (auto& [key, v] : angle_tables) sort_by_first_element(v);
//
//        auto& set_12 = angle_tables["12"];
//        auto& set_13 = angle_tables["13"];
//        auto& set_14 = angle_tables["14"];
//        auto& set_23 = angle_tables["23"];
//        auto& set_24 = angle_tables["24"];
//        auto& set_34 = angle_tables["34"];
//
//        // triple from 12 & 13
//        auto comb_1f_2c_3c = generate_combinations(set_12, set_13);
//
//        // filter with 23
//        std::vector<std::vector<int>> comb_1f_2cr_3cr;
//        for (const auto& p23 : set_23) {
//            for (const auto& c : comb_1f_2c_3c) {
//                if ((p23.first == c[1] && p23.second == c[2]) ||
//                    (p23.first == c[2] && p23.second == c[1])) {
//                    comb_1f_2cr_3cr.push_back(c);
//                }
//            }
//        }
//
//        // add star4 using 24
//        std::vector<std::vector<int>> comb_1f_2f_3cr_4c;
//        for (const auto& c : comb_1f_2cr_3cr) {
//            for (const auto& p24 : set_24) {
//                if (c[1] == p24.first || c[1] == p24.second) {
//                    int n = (c[1] == p24.first) ? p24.second : p24.first;
//                    comb_1f_2f_3cr_4c.push_back({ c[0], c[1], c[2], n });
//                }
//            }
//        }
//
//        // filter with 34
//        std::vector<std::vector<int>> comb_1f_2f_3crcr_4cr;
//        for (const auto& p34 : set_34) {
//            for (const auto& c : comb_1f_2f_3cr_4c) {
//                if ((p34.first == c[2] && p34.second == c[3]) ||
//                    (p34.first == c[3] && p34.second == c[2])) {
//                    comb_1f_2f_3crcr_4cr.push_back(c);
//                }
//            }
//        }
//
//        // final check with 14
//        std::vector<int> common_elements;
//        for (const auto& p14 : set_14) {
//            for (const auto& c : comb_1f_2f_3crcr_4cr) {
//                if ((p14.first == c[0] && p14.second == c[3]) ||
//                    (p14.first == c[3] && p14.second == c[0])) {
//                    common_elements = { c[0],c[1],c[2],c[3] };
//                    break;
//                }
//            }
//            if (!common_elements.empty()) break;
//        }
//
//        if (!common_elements.empty()) {
//            std::cout << "Common Elements (4-star IDs): [";
//            for (size_t i = 0; i < common_elements.size(); ++i) {
//                std::cout << common_elements[i];
//                if (i + 1 < common_elements.size()) std::cout << ", ";
//            }
//            std::cout << "]\n";
//        }
//        else {
//            std::cout << "No common elements found (4-star IDs).\n";
//            // can't solve this frame → skip
//            continue;
//        }
//
//        // --------------------------------------------------
//        // 5) RA/DEC for these 4 stars
//        // --------------------------------------------------
//        std::vector<StarData2> db_ra = load_dataset(csvFile);
//        auto ra_dec = find_ra_dec(common_elements, db_ra);
//
//        std::cout << "\nMatched Base RA/DEC:\n";
//        for (const auto& d : ra_dec) {
//            std::cout << "BaseID=" << d.base_id
//                << "  RA=" << d.base_ra
//                << "  DEC=" << d.base_dec << "\n";
//        }
//
//        if (ra_dec.size() < 3) {
//            std::cerr << "Not enough RA/DEC matches for QUEST.\n";
//            continue;
//        }
//
//        // --------------------------------------------------
//        // 6) QUEST (initial attitude) with 4 stars (LIS)
//        // --------------------------------------------------
//        std::vector<std::array<double, 3>> reference_vectors;
//        for (const auto& d : ra_dec)
//            reference_vectors.push_back(calculateUnitVector(d.base_ra, d.base_dec));
//
//        // Observed from centroid_real (top4Stars)
//        std::vector<std::array<double, 3>> observed_vectors;
//        for (const auto& [col_shift, row_shift] : shifted_centroid) {
//            auto [u, v] = convert_to_pixels_sc({ row_shift,col_shift }, pixel_size, pixels_length);
//            observed_vectors.push_back(calculate_unit_vector_uvf2(u, v, focal_length));
//        }
//
//        MatrixXd refM = convertToMatrixXd(reference_vectors);
//        MatrixXd obsM = convertToMatrixXd(observed_vectors);
//
//        VectorXd ai_init(refM.cols());
//        ai_init.setConstant(1.0 / (double)refM.cols());
//
//        auto [qopt, R, J] = my_quest(ai_init, obsM, refM);
//
//        std::cout << "\nInitial QUEST qopt: "
//            << qopt[0] << ", " << qopt[1] << ", "
//            << qopt[2] << ", " << qopt[3] << "\n";
//        std::cout << "Rotation Matrix R:\n" << R << "\n";
//
//        // --------------------------------------------------
//        // 7) Boundary for tracking
//        // --------------------------------------------------
//        std::pair<double, double> px_center =
//            convert_to_pixels_sc({ (double)pixels_length.first / 2.0,
//                                  (double)pixels_length.second / 2.0 },
//                pixel_size, pixels_length);
//
//        double row_edge = px_center.first;
//        double col_edge = px_center.second;
//
//        Eigen::Vector3d b1(col_edge, row_edge, focal_length);
//        Eigen::Vector3d b2(-col_edge, row_edge, focal_length);
//        Eigen::Vector3d b3(-col_edge, -row_edge, focal_length);
//        Eigen::Vector3d b4(col_edge, -row_edge, focal_length);
//
//        Eigen::Vector3d n21 = (b2.cross(b1)).normalized();
//        Eigen::Vector3d n32 = (b3.cross(b2)).normalized();
//        Eigen::Vector3d n43 = (b4.cross(b3)).normalized();
//        Eigen::Vector3d n14 = (b1.cross(b4)).normalized();
//
//        std::cout << "Boundary normals:\n";
//        std::cout << "n21: " << n21.transpose() << "\n";
//        std::cout << "n32: " << n32.transpose() << "\n";
//        std::cout << "n43: " << n43.transpose() << "\n";
//        std::cout << "n14: " << n14.transpose() << "\n";
//
//        // --------------------------------------------------
//        // 8) Neighbour stars around base star a1 (reference side)
//        // --------------------------------------------------
//        int a1 = common_elements[0];
//        int starID = a1;
//
//        std::vector<StarData2> database = load_dataset(csvFile);
//
//        for (const auto& data : ra_dec) {
//            std::cout << "Base ID: " << data.base_id << ", RA: " << data.base_ra << ", Dec: " << data.base_dec << std::endl;
//        }
//
//        if (database.empty()) {
//            std::cerr << "Error: Database is empty or failed to load.\n";
//            continue;
//        }
//
//        std::cout << endl << endl;
//        std::vector<StarDataN> database1 = parseCSV(csvFile);
//
//        std::vector<StarDataN> pivotStarVector;
//
//        double a1_ra = 0.0, a1_dec = 0.0;
//        bool a1_found = false;
//
//        for (const auto& row : database1) {
//            if (row.baseID == a1) {
//                a1_ra = row.baseRA;
//                a1_dec = row.baseDEC;
//
//                StarDataN baseStarData;
//                baseStarData.baseID = a1;
//                baseStarData.oStarID = a1;
//                baseStarData.baseRA = a1_ra;
//                baseStarData.baseDEC = a1_dec;
//                baseStarData.oStarRA = a1_ra;
//                baseStarData.oStarDEC = a1_dec;
//
//                pivotStarVector.push_back(baseStarData);
//                a1_found = true;
//                break;
//            }
//        }
//
//        if (!a1_found) {
//            std::cerr << "Error: Base star (a1) with ID " << a1 << " not found in the dataset.\n";
//            continue;
//        }
//
//        int neighborCount = 0;
//        for (const auto& row : database1) {
//            auto [neighborID, neighborRA, neighborDEC] = findNeighborStar(row, starID);
//
//            if (neighborID != -1) {
//                StarDataN starData;
//                starData.baseID = starID;
//                starData.oStarID = neighborID;
//                starData.baseRA = a1_ra;
//                starData.baseDEC = a1_dec;
//                starData.oStarRA = neighborRA;
//                starData.oStarDEC = neighborDEC;
//
//                pivotStarVector.push_back(starData);
//                neighborCount++;
//            }
//        }
//
//        if (neighborCount == 0) {
//            std::cout << "No neighbors found for Base ID: " << starID << std::endl;
//        }
//
//        std::cout << "\nStored Neighboring Stars:\n";
//        int index = 1;
//        for (const auto& star : pivotStarVector) {
//            std::cout
//                << index++ << ". "
//                << "ID = " << star.oStarID
//                << ", RA = " << star.oStarRA
//                << ", DEC = " << star.oStarDEC << "\n";
//        }
//
//        std::cout << "\nReference Vectors (Column-Major):\n";
//        std::cout << "Vx\tVy\tVz\n";
//        for (size_t j = 0; j < 3; ++j) {
//            for (size_t i = 0; i < reference_vectors.size(); ++i) {
//                std::cout << std::fixed << std::setprecision(7) << reference_vectors[i][j] << "\t";
//            }
//            std::cout << "\n";
//        }
//
//        std::vector<std::array<double, 3>> Neighbour_reference_vectors;
//        for (const auto& data : pivotStarVector) {
//            auto unit_vector = calculateUnitVector(data.oStarRA, data.oStarDEC);
//            Neighbour_reference_vectors.push_back(unit_vector);
//        }
//
//        std::cout << "\nNeighbour_reference_vectors:\n";
//        int indexx = 0;
//        for (const auto& vec : Neighbour_reference_vectors) {
//            std::cout << indexx++ << ". ["
//                << vec[0] << ", " << vec[1] << ", " << vec[2] << "]\n";
//        }
//        std::pair<double, double> pixel_coords = convert_to_pixels_sc(
//            { static_cast<double>(pixels_length.first) / 2.0,
//              static_cast<double>(pixels_length.second) / 2.0 },
//            pixel_size,
//            pixels_length
//        );
//
//        std::cout << "col_edge: " << col_edge << ", row_edge: " << row_edge << std::endl;
//
//        std::cout << "n21: " << n21.transpose() << std::endl;
//        std::cout << "n32: " << n32.transpose() << std::endl;
//        std::cout << "n43: " << n43.transpose() << std::endl;
//        std::cout << "n14: " << n14.transpose() << std::endl;
//
//        std::vector<std::vector<double>> reference_vector2;
//        std::map<int, std::tuple<std::vector<double>, double, double>> star_data;
//
//        std::cout << "All vectors are working........" << endl;
//
//        for (int v = 0; v < (int)Neighbour_reference_vectors.size(); v++) {
//            Eigen::Vector3d candidate_vector(
//                Neighbour_reference_vectors[v][0],
//                Neighbour_reference_vectors[v][1],
//                Neighbour_reference_vectors[v][2]
//            );
//
//            double result1 = R.transpose().col(0).dot(candidate_vector);
//            double result2 = R.transpose().col(1).dot(candidate_vector);
//            double result3 = R.transpose().col(2).dot(candidate_vector);
//            candidate_vector << result1, result2, result3;
//
//            double dot_n21 = candidate_vector.dot(n21.transpose());
//            double dot_n32 = candidate_vector.dot(n32.transpose());
//            double dot_n43 = candidate_vector.dot(n43.transpose());
//            double dot_n14 = candidate_vector.dot(n14.transpose());
//
//            if (dot_n21 <= 0 && dot_n32 <= 0 && dot_n43 <= 0 && dot_n14 <= 0) {
//                int star_neighbour = pivotStarVector[v].oStarID;
//
//                std::vector<double> reference_vector2_local;
//                reference_vector2_local.assign(Neighbour_reference_vectors[v].begin(), Neighbour_reference_vectors[v].end());
//
//                double centroid_col = (focal_length / pixel_size) * candidate_vector(0) / candidate_vector(2);
//                double centroid_row = (focal_length / pixel_size) * candidate_vector(1) / candidate_vector(2);
//
//                star_data[star_neighbour] = std::make_tuple(
//                    reference_vector2_local,
//                    centroid_row,
//                    centroid_col
//                );
//            }
//        }
//
//        std::ofstream outfile("star_neighbour_data1.txt");
//
//        if (outfile.is_open()) {
//            for (const auto& entrySD : star_data) {
//                int star_id = entrySD.first;
//
//                const std::vector<double>& reference_vector = std::get<0>(entrySD.second);
//                double centroid_row = std::get<1>(entrySD.second);
//                double centroid_col = std::get<2>(entrySD.second);
//
//                outfile << "Star Neighbour ID: " << star_id << "\n";
//                outfile << "Centroid Row: " << centroid_row << ", Centroid Column: " << centroid_col << "\n";
//                outfile << "Reference Vector: ";
//
//                for (double val : reference_vector) {
//                    outfile << val << " ";
//                }
//                outfile << "\n\n";
//            }
//            outfile.close();
//        }
//        else {
//            std::cerr << "Unable to open file for writing\n";
//        }
//
//        for (const auto& entrySD : star_data) {
//            int star_id = entrySD.first;
//
//            const std::vector<double>& reference_vector2_local = std::get<0>(entrySD.second);
//
//            std::cout << "Star Neighbour ID: " << star_id << std::endl;
//            std::cout << "Reference Vector2: ";
//            for (double val : reference_vector2_local) {
//                std::cout << val << " ";
//            }
//            std::cout << std::endl << std::endl;
//        }
//
//        for (const auto& entrySD : star_data) {
//            int star_id = entrySD.first;
//            double centroid_row = std::get<1>(entrySD.second);
//            double centroid_col = std::get<2>(entrySD.second);
//
//            std::cout << "Star Neighbour ID: " << star_id << std::endl;
//            std::cout << "Centroid Row: " << centroid_row << ", Centroid Column: " << centroid_col << std::endl;
//
//            const std::vector<double>& reference_vector2_local = std::get<0>(entrySD.second);
//            std::cout << "Reference Vector: ";
//            for (double val : reference_vector2_local) {
//                std::cout << val << " ";
//            }
//            std::cout << "\n\n";
//        }
//
//        double angular_velocity = 0.5;
//        double sampling_time = 0.1;
//        double sensor_width = 0.01249;   // meters
//        double sensor_height = 0.00999;
//
//        double fov_x_degrees = 2 * std::atan(sensor_height / (2 * f)) * 180.0 / CV_PI;
//        double fov_y_degrees = 2 * std::atan(sensor_width / (2 * f)) * 180.0 / CV_PI;
//
//        std::cout << "FOV X (degrees): " << fov_x_degrees << std::endl;
//        std::cout << "FOV Y (degrees): " << fov_y_degrees << std::endl;
//
//        double epsilon_col = img_og.rows / fov_x_degrees;
//        double epsilon_row = img_og.cols / fov_y_degrees;
//
//        double window_size_col = epsilon_col * angular_velocity * sampling_time;
//        double window_size_row = epsilon_row * angular_velocity * sampling_time;
//
//        std::cout << "Window Size Column: " << window_size_col << std::endl;
//        std::cout << "Window Size Row: " << window_size_row << std::endl;
//
//        std::vector<std::vector<double>> centroid_data_neighbour;
//        std::vector<double> neighbour_B11;
//
//        std::cout << "star_data size: " << star_data.size() << std::endl;
//        std::cout << "Image size: " << img_og.cols << " x " << img_og.rows << std::endl;
//
//        for (const auto& entrySD : star_data) {
//            int star_id = entrySD.first;
//
//            double centroid_row = std::get<1>(entrySD.second);
//            double centroid_col = std::get<2>(entrySD.second);
//
//            double row_centered = (img_og.cols / 2.0 - centroid_row);
//            double col_centered = (img_og.rows / 2.0 + centroid_col);
//            std::cout << "Processing Star ID " << star_id << " at (" << row_centered << ", " << col_centered << ")" << std::endl;
//
//            double row_min = std::max(row_centered - window_size_row / 2.0, 0.0);
//            double row_max = std::min(row_centered + window_size_row / 2.0, static_cast<double>(img_og.cols));
//            double col_min = std::max(col_centered - window_size_col / 2.0, 0.0);
//            double col_max = std::min(col_centered + window_size_col / 2.0, static_cast<double>(img_og.rows));
//
//            int x = static_cast<int>(row_min - window_padding_tracking);
//            int y = static_cast<int>(col_min - window_padding_tracking);
//            int w = static_cast<int>(row_max - row_min + 2 * window_padding_tracking);
//            int h = static_cast<int>(col_max - col_min + 2 * window_padding_tracking);
//
//            if (x < 0 || y < 0 || x + w > img_og.cols || y + h > img_og.rows) {
//                std::cerr << "Warning: ROI out of bounds, skipping star " << star_id << std::endl;
//                continue;
//            }
//
//            cv::Rect roi(x, y, w, h);
//            cv::Mat window_neighbour_image = img_og(roi);
//
//            cv::Scalar meanN, stddevN;
//            cv::meanStdDev(window_neighbour_image, meanN, stddevN);
//            double mean_modified_image = meanN[0];
//            double stand_dev_modified_image = stddevN[0];
//            double tmp_modified_image = kt1 * mean_modified_image + kt2 * stand_dev_modified_image + kt3;
//
//            cv::Mat window_neighbour_image_1;
//            cv::threshold(window_neighbour_image, window_neighbour_image_1, tmp_modified_image, 0, cv::THRESH_TOZERO);
//
//            double B_10_N = calculate_moments_and_bkl(window_neighbour_image_1, 1, 0);
//            double B_01_N = calculate_moments_and_bkl(window_neighbour_image_1, 0, 1);
//            double B_00_N = calculate_moments_and_bkl(window_neighbour_image_1, 0, 0);
//            neighbour_B11.push_back(B_00_N);
//
//            if (B_00_N != 0) {
//                double c_row_X = B_10_N / B_00_N + row_min;
//                double c_col_Y = B_01_N / B_00_N + col_min;
//                centroid_data_neighbour.push_back({ c_row_X, c_col_Y, static_cast<double>(star_id) });
//            }
//        }
//
//        std::cout << "neighbour_B11 values: ";
//        for (const auto& val : neighbour_B11) {
//            std::cout << val << " ";
//        }
//        std::cout << std::endl;
//        std::cout << "----------------------------------------------------------------------------------" << endl;
//        std::cout << "centroid_data_neighbour:\n";
//        for (const auto& row : centroid_data_neighbour) {
//            for (const auto& val : row) {
//                std::cout << val << " ";
//            }
//            std::cout << std::endl;
//        }
//        std::cout << "----------------------------------------------------------------------------------" << endl;
//
//        cv::Mat centroid_image_neighbour(centroid_data_neighbour.size(), 3, CV_64F);
//        for (size_t i = 0; i < centroid_data_neighbour.size(); ++i) {
//            centroid_image_neighbour.at<double>(i, 0) = centroid_data_neighbour[i][0];
//            centroid_image_neighbour.at<double>(i, 1) = centroid_data_neighbour[i][1];
//            centroid_image_neighbour.at<double>(i, 2) = centroid_data_neighbour[i][2];
//        }
//
//        std::cout << "Centroid Image Neighbour Matrix:\n"
//            << cv::format(centroid_image_neighbour, cv::Formatter::FMT_DEFAULT) << std::endl;
//
//        std::set<int> star_ids_neighbour;
//        for (const auto& row : centroid_data_neighbour) {
//            star_ids_neighbour.insert(static_cast<int>(row[2]));
//        }
//
//        std::set<int> star_ids_image;
//        for (int i = 0; i < centroid_image_neighbour.rows; ++i) {
//            star_ids_image.insert(static_cast<int>(centroid_image_neighbour.at<double>(i, 2)));
//        }
//
//        std::set<int> common_star_ids;
//        std::set_intersection(star_ids_neighbour.begin(), star_ids_neighbour.end(),
//            star_ids_image.begin(), star_ids_image.end(),
//            std::inserter(common_star_ids, common_star_ids.begin()));
//
//        std::cout << "Common Star IDs: ";
//        for (int id : common_star_ids) {
//            std::cout << id << " ";
//        }
//        std::cout << std::endl;
//
//        std::vector<std::vector<double>> filtered_centroid_data_neighbour_star;
//        for (const auto& row : centroid_data_neighbour) {
//            if (common_star_ids.find(static_cast<int>(row[2])) != common_star_ids.end()) {
//                filtered_centroid_data_neighbour_star.push_back(row);
//            }
//        }
//
//        std::vector<std::vector<double>> filtered_centroid_image_neighbour;
//        for (int i = 0; i < centroid_image_neighbour.rows; ++i) {
//            double star_id = centroid_image_neighbour.at<double>(i, 2);
//            if (common_star_ids.find(static_cast<int>(star_id)) != common_star_ids.end()) {
//                filtered_centroid_image_neighbour.push_back({
//                    centroid_image_neighbour.at<double>(i, 0),
//                    centroid_image_neighbour.at<double>(i, 1),
//                    star_id
//                    });
//            }
//        }
//
//        std::vector<std::vector<double>> star_data_reference3;
//        for (const auto& entrySD : star_data) {
//            int star_id = entrySD.first;
//            if (common_star_ids.find(star_id) != common_star_ids.end()) {
//                star_data_reference3.push_back(std::get<0>(entrySD.second));
//            }
//        }
//
//        int original_rows = star_data_reference3.size();
//        int original_cols = star_data_reference3.empty() ? 0 : (int)star_data_reference3[0].size();
//        if (original_rows == 0 || original_cols == 0) {
//            std::cerr << "Error: No reference vectors for tracking.\n";
//            continue;
//        }
//
//        Eigen::MatrixXd reference_matrix1(original_cols, original_rows);
//        for (int i = 0; i < original_rows; ++i) {
//            for (int j = 0; j < original_cols; ++j) {
//                reference_matrix1(j, i) = star_data_reference3[i][j];
//            }
//        }
//
//        std::cout << "Reference Vector3 Matrix:\n";
//        for (int i = 0; i < reference_matrix1.rows(); ++i) {
//            for (int j = 0; j < reference_matrix1.cols(); ++j) {
//                std::cout << std::fixed << std::setprecision(6) << reference_matrix1(i, j) << "\t";
//            }
//            std::cout << std::endl;
//        }
//
//        std::cout << "Filtered centroid_data_neighbour_star:\n";
//        for (const auto& row : filtered_centroid_data_neighbour_star) {
//            std::cout << row[0] << ", " << row[1] << ", " << row[2] << std::endl;
//        }
//
//        std::cout << "Filtered centroid_image_neighbour:\n";
//        for (const auto& row : filtered_centroid_image_neighbour) {
//            std::cout << row[0] << ", " << row[1] << ", " << row[2] << std::endl;
//        }
//
//        std::vector<std::tuple<double, double, double>> shifted_centroid1;
//        std::map<std::pair<int, int>, double> star_dict_image_neighbour;
//        std::vector<std::array<double, 3>> observed_vectors_image;
//
//        if (centroid_image_neighbour.empty() || centroid_image_neighbour.cols < 3) {
//            std::cerr << "Error: centroid_image_neighbour is empty or has insufficient columns!" << std::endl;
//            continue;
//        }
//
//        int img_center_x = img_thr.cols / 2;
//        int img_center_y = img_thr.rows / 2;
//
//        for (int i = 0; i < centroid_image_neighbour.rows; ++i) {
//            double row_centroid = centroid_image_neighbour.at<double>(i, 0);
//            double col_centroid = centroid_image_neighbour.at<double>(i, 1);
//            double star_id = centroid_image_neighbour.at<double>(i, 2);
//
//            double row_shifted_centroid = img_center_x - row_centroid;
//            double col_shifted_centroid = col_centroid - img_center_y;
//
//            shifted_centroid1.push_back(std::make_tuple(row_shifted_centroid, col_shifted_centroid, star_id));
//        }
//
//        cv::Mat shifted_centroid_image(shifted_centroid1.size(), 3, CV_64F);
//        for (size_t i = 0; i < shifted_centroid1.size(); i++) {
//            shifted_centroid_image.at<double>(i, 0) = std::get<0>(shifted_centroid1[i]);
//            shifted_centroid_image.at<double>(i, 1) = std::get<1>(shifted_centroid1[i]);
//            shifted_centroid_image.at<double>(i, 2) = std::get<2>(shifted_centroid1[i]);
//        }
//
//        for (int i = 0; i < shifted_centroid_image.rows; i++) {
//            double row = shifted_centroid_image.at<double>(i, 1);
//            double col = shifted_centroid_image.at<double>(i, 0);
//
//            auto [ui, vi] = convert_to_pixels_sc({ row, col }, pixel_size, pixels_length);
//            auto observed_vector = calculate_unit_vector_uvf2(ui, vi, focal_length);
//
//            observed_vectors_image.push_back(observed_vector);
//        }
//
//        std::cout << "Observed Vectors Image***************:\n";
//        for (const auto& vec : observed_vectors_image) {
//            std::cout << "[" << vec[0] << ", " << vec[1] << ", " << vec[2] << "]\n";
//        }
//
//        std::vector<double> row_a1;
//        bool found = false;
//        double N_u = 0.0, N_v = 0.0;
//
//        for (const auto& entrySD : star_data) {
//            int star_id = entrySD.first;
//            if (star_id == a1) {
//                row_a1 = { static_cast<double>(star_id), std::get<1>(entrySD.second), std::get<2>(entrySD.second) };
//                N_u = std::get<1>(entrySD.second);
//                N_v = std::get<2>(entrySD.second);
//                found = true;
//                break;
//            }
//        }
//
//        if (!found) {
//            std::cerr << "Error: No matching row found for a1 = " << a1 << std::endl;
//            continue;
//        }
//
//        auto [pixel_u1, pixel_v1] = convert_to_pixels({ N_u, N_v }, pixel_size, pixels_length);
//        auto vec1_image = calculate_unit_vector_uvf(pixel_u1, pixel_v1, f);
//
//        std::cout << "unit_vec1: ";
//        for (double val : vec1_image) {
//            std::cout << val << "   \n";
//        }
//
//        std::map<std::pair<int, int>, double> star_dict_data_neighbour;
//
//        for (const auto& entrySD : star_data) {
//            int star_id = entrySD.first;
//            if (star_id == a1) {
//                continue;
//            }
//
//            double temp_N_u = std::get<1>(entrySD.second);
//            double temp_N_v = std::get<2>(entrySD.second);
//
//            auto [u2, v2] = convert_to_pixels({ temp_N_u,temp_N_v }, pixel_size, pixels_length);
//            auto vec2_image = calculate_unit_vector_uvf(u2, v2, f);
//            double piv_data = calculate_angle_between_vectors(vec1_image, vec2_image);
//
//            star_dict_data_neighbour[{a1, star_id}] = piv_data;
//        }
//
//        // Now image side: pivot in image between observed a1 and others
//        for (int i = 0; i < shifted_centroid_image.rows; ++i) {
//            if (shifted_centroid_image.at<double>(i, 2) == a1) {
//                double u1_image = shifted_centroid_image.at<double>(i, 0);
//                double v1_image = shifted_centroid_image.at<double>(i, 1);
//
//                auto [u1_pixel_img, v1_pixel_img] = convert_to_pixels({ u1_image, v1_image }, pixel_size, pixels_length);
//                std::vector<double> vec1_image_img = calculate_unit_vector_uvf(u1_pixel_img, v1_pixel_img, f);
//
//                for (int j = 0; j < shifted_centroid_image.rows; ++j) {
//                    if (shifted_centroid_image.at<double>(j, 2) == a1) continue;
//
//                    double u2_image = shifted_centroid_image.at<double>(j, 0);
//                    double v2_image = shifted_centroid_image.at<double>(j, 1);
//
//                    auto [u2_pixel_img, v2_pixel_img] = convert_to_pixels({ u2_image, v2_image }, pixel_size, pixels_length);
//                    std::vector<double> vec2_image_img = calculate_unit_vector_uvf(u2_pixel_img, v2_pixel_img, f);
//
//                    double piv_image = calculate_angle_between_vectors(vec1_image_img, vec2_image_img);
//                    star_dict_image_neighbour[{a1, static_cast<int>(shifted_centroid_image.at<double>(j, 2))}] = piv_image;
//                }
//            }
//        }
//
//        std::cout << "star_dict_image_neighbour:\n";
//        for (const auto& [key, value] : star_dict_image_neighbour) {
//            std::cout << key.first << ", " << key.second << ": " << value << std::endl;
//        }
//
//        std::cout << "star_dict_data_neighbour:\n";
//        for (const auto& [key, value] : star_dict_data_neighbour) {
//            std::cout << key.first << ", " << key.second << ": " << value << std::endl;
//        }
//
//        double nn = observed_vectors_image.size();
//
//        std::vector<double> error_values;
//        for (const auto& [key, value] : star_dict_image_neighbour) {
//            auto it = star_dict_data_neighbour.find(key);
//            if (it != star_dict_data_neighbour.end()) {
//                error_values.push_back(std::abs(value - it->second));
//            }
//        }
//
//        if (error_values.empty()) {
//            std::cerr << "Error: No overlapping pivot pairs for tracking QUEST.\n";
//            continue;
//        }
//
//        cv::Mat errors_mat(error_values.size(), 1, CV_64F);
//        for (int i = 0; i < errors_mat.rows; ++i) {
//            errors_mat.at<double>(i, 0) = error_values[i];
//        }
//
//        double epsilon = 1e-6;
//        cv::Mat weights(errors_mat.size(), CV_64F);
//        for (int i = 0; i < errors_mat.rows; ++i) {
//            weights.at<double>(i, 0) = 1.0 / (errors_mat.at<double>(i, 0) + epsilon);
//        }
//
//        double sum_weights = cv::sum(weights)[0];
//        cv::Mat ai1;
//        weights.convertTo(ai1, CV_64F, 1.0 / sum_weights);
//
//        cv::Mat ai_extended;
//        {
//            cv::Mat extra(1, 1, CV_64F);
//            extra.at<double>(0, 0) = 1.0 / nn;
//            cv::vconcat(ai1, extra, ai_extended);
//        }
//
//        std::cout << "Errors:\n" << errors_mat << std::endl;
//        std::cout << "Weights:\n" << weights << std::endl;
//        std::cout << "ai1 values:\n" << ai_extended << std::endl;
//
//        Eigen::MatrixXd observed_matrix1 = convertToMatrixXd(observed_vectors_image);
//        Eigen::VectorXd ai_extended_eigen = convertMatToEigenVector(ai_extended);
//
//        auto [qopt1, R1, J1] = my_quest(ai_extended_eigen, observed_matrix1, reference_matrix1);
//
//        std::cout << "qopt tracking: " << std::setprecision(16)
//            << qopt1[0] << ", " << qopt1[1] << ", " << qopt1[2] << ", " << qopt1[3] << std::endl;
//        std::cout << "Rotation Matrix:\n" << R1 << std::endl;
//
//        //--------------------------------------------------------------
//        // LISA MODE — GEO POSITION
//        //--------------------------------------------------------------
//        std::string timestring = buildTimeStringFromFITSPath(image_path);
//        std::cout << "Converted time string: " << timestring << "\n";
//
//        // Using qopt1 (tracking quaternion) as [x,y,z,w]
//        double quaternion_geo[4] = {
//            qopt1[3],  // w
//            qopt1[0],  // x
//            qopt1[1],  // y
//            qopt1[2]   // z
//        };
//
//        double latitude = 0.0;
//        double longitude = 0.0;
//
//        quatTimeToLatLon(timestring.c_str(), quaternion_geo, &latitude, &longitude);
//
//        std::cout << "\n=== GEO POSITION (LISA MODE) ===\n";
//        std::cout << "Latitude : " << std::fixed << std::setprecision(8) << latitude << "\n";
//        std::cout << "Longitude: " << std::fixed << std::setprecision(8) << longitude << "\n";
//
//        double dist = calculateDistance(latitude, longitude, 18.434, 73.979);
//        std::cout << "Distance to (18.434, 73.979): " << std::fixed << std::setprecision(2)
//            << dist << " m\n";
//        std::cout << "================================\n";
//
//        // --------------------------------------------------
//        //  CSV OUTPUT FOR THIS FRAME
//        // --------------------------------------------------
//        std::ostringstream star_ids_stream;
//        for (size_t i = 0; i < common_elements.size(); ++i) {
//            star_ids_stream << common_elements[i];
//            if (i + 1 < common_elements.size()) star_ids_stream << ";";
//        }
//        std::string star_ids_str = star_ids_stream.str();
//
//        // Print to console as well
//        std::cout << "Star IDs (LIS): " << star_ids_str << "\n";
//        std::cout << "Quaternion (tracking) [Q0,Q1,Q2,Q3] = ["
//            << std::setprecision(16)
//            << qopt1[0] << ", " << qopt1[1] << ", " << qopt1[2] << ", " << qopt1[3] << "]\n";
//
//        // Write CSV row: FileName,Latitude,Longitude,Distance,Q0,Q1,Q2,Q3,StarIDs
//        csv << file_name_only << ","
//            << std::fixed << std::setprecision(8) << latitude << ","
//            << std::fixed << std::setprecision(8) << longitude << ","
//            << std::fixed << std::setprecision(2) << dist << ","
//            << std::setprecision(16) << qopt1[0] << ","
//            << qopt1[1] << ","
//            << qopt1[2] << ","
//            << qopt1[3] << ","
//            << "\"" << star_ids_str << "\""
//            << "\n";
//
//        std::cout << "Row written to CSV for file: " << file_name_only << "\n";
//        std::cout << "----------------------------------------------------\n";
//    }
//
//    csv.close();
//    std::cout << "\nAll files processed. Results saved to results.csv\n";
//
//    return 0;
//}
