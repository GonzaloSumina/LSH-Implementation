
#ifndef LSH_INDEX_H
#define LSH_INDEX_H

#include <vector>
#include <unordered_map>
#include <cstddef>
#include <cstdint>

using namespace std;

class LSHIndex {

private:

    int dimension;
    int num_tables;
    int hashes_per_table;
    vector<vector<float>> data;
    float bucket_width; // w = ancho del bucket

    //Proyecciones aleatorias: tabla -> funcion -> dimensiones
    vector<vector<vector<float>>> projections; // a = vector aleatorio almacenado en este

    //Desplazamientos: tabla -> funcion
    vector<vector<float>> offsets; // b = desplazamiento almacenado en offsets

    //Tablas hash: clave -> identificadores de vectores
    vector<unordered_map<uint64_t, vector<int>>> tables;

public:

    LSHIndex(int dimension, int num_tables,
             int hashes_per_table, float bucket_width);

    // calcula hash -> tabla
    uint64_t hash_vector(const vector<float>& v, int table_id);

    // Inserta
    void add(int id, const vector<float>& v);

    // k vecinos aprox
    vector<int> search(const vector<float>& query, int k);
};

#endif
