#ifndef LSH_INDEX_H
#define LSH_INDEX_H

#include <vector>
#include <unordered_map>
#include <cstdint>

using namespace std;

class LSHIndex {
private:
    int dimension;
    int num_tables;
    int hashes_per_table;
    float bucket_width;

    // Vectores originales: identificador -> vector.
    vector<vector<float>> data;

    // Proyecciones: tabla -> funcion hash -> dimension.
    vector<vector<vector<float>>> projections;

    // Desplazamientos: tabla -> funcion hash.
    vector<vector<float>> offsets;

    // Tablas hash: clave -> identificadores.
    vector<unordered_map<uint64_t, vector<int>>> tables;

public:
    LSHIndex(int dimension, int num_tables,
             int hashes_per_table, float bucket_width);

    uint64_t hash_vector(const vector<float>& v, int table_id);

    void add(int id, const vector<float>& v);

    vector<int> search(const vector<float>& query, int k);
};

#endif
