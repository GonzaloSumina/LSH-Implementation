
#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>
#include <algorithm>
#include <unordered_set>
#include <stdexcept>
#include <cstdint>
#include "lsh_index.h"

using namespace std;
using namespace chrono;

// Lee una matriz binaria: filas, columnas y datos.
template <typename T>
vector<vector<T>> load_matrix(const string& filename,
                              uint32_t& rows,
                              uint32_t& cols) {
    ifstream file(filename, ios::binary);

    if (!file) {
        throw runtime_error("No se pudo abrir: " + filename);
    }

    file.read(reinterpret_cast<char*>(&rows), sizeof(uint32_t));
    file.read(reinterpret_cast<char*>(&cols), sizeof(uint32_t));

    if (!file || rows == 0 || cols == 0) {
        throw runtime_error("Dimensiones invalidas en: " + filename);
    }

    vector<T> buffer(static_cast<size_t>(rows) * cols);

    file.read(reinterpret_cast<char*>(buffer.data()),
              buffer.size() * sizeof(T));

    if (!file) {
        throw runtime_error("Error leyendo los datos: " + filename);
    }

    vector<vector<T>> matrix(rows, vector<T>(cols));

    for (uint32_t i = 0; i < rows; i++) {
        copy(buffer.begin() + static_cast<size_t>(i) * cols,
             buffer.begin() + static_cast<size_t>(i + 1) * cols,
             matrix[i].begin());
    }

    return matrix;
}

int main(int argc, char* argv[]) {
    try {
        string train_file = "sift_train.bin";
        string test_file = "sift_test.bin";
        string neighbors_file = "sift_neighbors.bin";

        int num_tables = 30;
        int hashes_per_table = 4;
        float bucket_width = 300.0f;

        if (argc >= 2) train_file = argv[1];
        if (argc >= 3) test_file = argv[2];
        if (argc >= 4) neighbors_file = argv[3];
        if (argc >= 5) num_tables = stoi(argv[4]);
        if (argc >= 6) hashes_per_table = stoi(argv[5]);
        if (argc >= 7) bucket_width = stof(argv[6]);

        uint32_t train_rows, train_cols;
        uint32_t test_rows, test_cols;
        uint32_t gt_rows, gt_cols;

        cout << "Cargando dataset..." << endl;

        auto train = load_matrix<float>(
            train_file, train_rows, train_cols
        );

        auto test = load_matrix<float>(
            test_file, test_rows, test_cols
        );

        auto groundtruth = load_matrix<int32_t>(
            neighbors_file, gt_rows, gt_cols
        );

        if (train_cols != test_cols ||
            train_cols != gt_cols && false ||
            test_rows != gt_rows) {
            throw runtime_error("Dimensiones incompatibles");
        }

        cout << "Train: " << train_rows << " vectores" << endl;
        cout << "Test: " << test_rows << " consultas" << endl;
        cout << "Dimensiones: " << train_cols << endl;

        cout << "\nParametros LSH:" << endl;
        cout << "Tablas: " << num_tables << endl;
        cout << "Hashes por tabla: " << hashes_per_table << endl;
        cout << "Bucket width: " << bucket_width << endl;

        LSHIndex index(train_cols, num_tables,
                       hashes_per_table, bucket_width);

        cout << "\nConstruyendo indice..." << endl;

        auto build_start = high_resolution_clock::now();

        for (uint32_t i = 0; i < train_rows; i++) {
            index.add(i, train[i]);
        }

        auto build_end = high_resolution_clock::now();

        double build_time =
            duration<double>(build_end - build_start).count();

        cout << "Indice construido." << endl;

        double search_time = 0.0;
        double total_recall = 0.0;
        int queries_with_results = 0;

        cout << "\nEjecutando consultas..." << endl;

        auto search_start = high_resolution_clock::now();

        for (uint32_t i = 0; i < test_rows; i++) {
            vector<int> results = index.search(test[i], 10);

            unordered_set<int> expected;
            for (int j = 0; j < 10; j++) {
                expected.insert(groundtruth[i][j]);
            }

            int correct = 0;
            for (int id : results) {
                if (expected.count(id)) {
                    correct++;
                }
            }

            total_recall += correct / 10.0;
            if (!results.empty()) {
                queries_with_results++;
            }

            if ((i + 1) % 1000 == 0) {
                cout << "Consultas procesadas: "
                     << i + 1 << "/" << test_rows << endl;
            }
        }

        auto search_end = high_resolution_clock::now();

        search_time =
            duration<double>(search_end - search_start).count();

        double recall = total_recall / test_rows;
        double average_time = search_time / test_rows;
        double qps = test_rows / search_time;

        cout << "\n========== RESULTADOS ==========" << endl;
        cout << "Recall@10: " << recall * 100.0 << "%" << endl;
        cout << "Tiempo construccion: "
             << build_time << " segundos" << endl;
        cout << "Tiempo busqueda total: "
             << search_time << " segundos" << endl;
        cout << "Tiempo promedio por consulta: "
             << average_time * 1000.0 << " ms" << endl;
        cout << "QPS: " << qps << endl;
        cout << "Consultas con resultados: "
             << queries_with_results << "/" << test_rows << endl;

    } catch (const exception& e) {
        cerr << "\nERROR: " << e.what() << endl;
        return 1;
    }

    return 0;
}
