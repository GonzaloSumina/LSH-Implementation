#include <algorithm>
#include "lsh_index.h"
#include <unordered_set>
#include <iostream>
#include <cmath>
#include <random>
#include <functional>
#include <cstdint>
#include <utility>

uint64_t fmix64(uint64_t h)
{
    h ^= h >> 33;
    h *= 0xff51afd7ed558ccdULL;
    h ^= h >> 33;
    h *= 0xc4ceb9fe1a85ec53ULL;
    h ^= h >> 33;

    return h;
}

LSHIndex::LSHIndex(int dimension, int num_tables,
                   int hashes_per_table, float bucket_width)
{
    this->dimension = dimension;
    this->num_tables = num_tables;
    this->hashes_per_table = hashes_per_table;
    this->bucket_width = bucket_width;

    // Generador de numeros aleatorios
    random_device rd;
    mt19937 gen(rd());

    // Distribucion normal para las proyecciones (componentes de vectore de proyeccion a).
    normal_distribution<float> normal(0.0f, 1.0f);

    // Distribucion uniforme para los desplazamientos (b<w)
    uniform_real_distribution<float> uniform(0.0f, bucket_width);

    // Reservar espacio para las tablas
    projections.resize(num_tables);
    offsets.resize(num_tables);
    tables.resize(num_tables);

    // Generar funciones hash
    for (int i = 0; i < num_tables; i++) {

        projections[i].resize(hashes_per_table);
        offsets[i].resize(hashes_per_table);

        for (int j = 0; j < hashes_per_table; j++) {

            projections[i][j].resize(dimension);

            // Generar vector aleatorio
            for (int d = 0; d < dimension; d++) {
                projections[i][j][d] = normal(gen);
            }

            // Generar desplazamiento
            offsets[i][j] = uniform(gen);
        }
    }
}

uint64_t LSHIndex::hash_vector(const vector<float> & v, int table_id){
    uint64_t combined_hash = 0;
    for(int j=0; j<hashes_per_table; j++){
        float dot_product=0;
        for(int i=0; i<dimension;i++){
            dot_product+=projections[table_id][j][i] * v[i];
        }
        float value = dot_product+offsets[table_id][j];
        int hash_value = floor(value/bucket_width);

        combined_hash = combined_hash * 31 + static_cast<uint64_t>(hash_value);
    }
    return fmix64(combined_hash);
}

void LSHIndex::add(int id, const vector<float>& v) {
    if (id < 0 || v.size() != static_cast<size_t>(dimension)) {
        return;
    }
    if (id >= static_cast<int>(data.size())) {
        data.resize(id + 1);
    }

    data[id] = v;
    for (int i = 0; i < num_tables; i++) {
        uint64_t key = hash_vector(v, i);

        tables[i][key].push_back(id);
    }
}
vector<int> LSHIndex::search(const vector<float>& query, int k) {
    if (query.size() != static_cast<size_t>(dimension) || k <= 0) {
        return {};
    }
    vector<int> candidates;

    for (int i = 0; i < num_tables; i++) {
        uint64_t key = hash_vector(query, i);
        auto it = tables[i].find(key);
        if (it != tables[i].end()) {
            vector<int>& bucket = it->second;
            for (int id : bucket) {
                candidates.push_back(id);
            }
        }
    }
    // Eliminar identificadores repetidos.
    unordered_set<int> unique_candidates(candidates.begin(), candidates.end());

    vector<pair<float, int>> distances;
    for(int id: unique_candidates){
        float distance = 0.0f;

        for(int d=0; d<dimension; d++){
            float diff = query[d] - data[id][d];
            distance += diff * diff;
        }
        distances.push_back({distance, id});
    }
    sort(distances.begin(),distances.end());
    vector<int> result;
    for(int i=0; i < k && i < static_cast<int>(distances.size()); i++) {
        result.push_back(distances[i].second);
    }
    return result;
}
