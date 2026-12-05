#include "lsh_index.h"

#include <algorithm>
#include <unordered_set>
#include <cmath>
#include <random>
#include <utility>
#include <stdexcept>
#include <cstdint>

using namespace std;

// Mezcla final de 64 bits basada en fmix64 de MurmurHash3.
static uint64_t fmix64(uint64_t h)
{
    h ^= h >> 33;
    h *= 0xff51afd7ed558ccdULL;
    h ^= h >> 33;
    h *= 0xc4ceb9fe1a85ec53ULL;
    h ^= h >> 33;

    return h;
}

// Constructor.
LSHIndex::LSHIndex(int dimension, int num_tables,
                   int hashes_per_table, float bucket_width)
{
    if (dimension <= 0 || num_tables <= 0 ||
        hashes_per_table <= 0 || bucket_width <= 0.0f) {
        throw invalid_argument("Parametros invalidos para LSH");
    }

    this->dimension = dimension;
    this->num_tables = num_tables;
    this->hashes_per_table = hashes_per_table;
    this->bucket_width = bucket_width;

    // Generador aleatorio.
    random_device rd;
    mt19937 gen(rd());

    // Proyecciones con distribucion normal.
    normal_distribution<float> normal(0.0f, 1.0f);

    // Desplazamientos uniformes entre 0 y w.
    uniform_real_distribution<float> uniform(0.0f, bucket_width);

    projections.resize(num_tables);
    offsets.resize(num_tables);
    tables.resize(num_tables);

    // Generar las funciones hash.
    for (int i = 0; i < num_tables; i++) {

        projections[i].resize(hashes_per_table);
        offsets[i].resize(hashes_per_table);

        for (int j = 0; j < hashes_per_table; j++) {

            projections[i][j].resize(dimension);

            for (int d = 0; d < dimension; d++) {
                projections[i][j][d] = normal(gen);
            }

            offsets[i][j] = uniform(gen);
        }
    }
}

// Calcula la clave hash de un vector para una tabla.
uint64_t LSHIndex::hash_vector(
    const vector<float>& v, int table_id)
{
    uint64_t combined_hash = 0;

    for (int j = 0; j < hashes_per_table; j++) {

        float dot_product = 0.0f;

        for (int i = 0; i < dimension; i++) {
            dot_product += projections[table_id][j][i] * v[i];
        }

        float value = dot_product + offsets[table_id][j];

        int64_t hash_value =
            static_cast<int64_t>(floor(value / bucket_width));

        // Combinar los resultados de las funciones hash.
        combined_hash = combined_hash * 31
                      + static_cast<uint64_t>(hash_value);
    }

    return fmix64(combined_hash);
}

// Inserta un vector en el indice.
void LSHIndex::add(int id, const vector<float>& v)
{
    if (id < 0 ||
        v.size() != static_cast<size_t>(dimension)) {
        return;
    }

    // Almacenar el vector original.
    if (id >= static_cast<int>(data.size())) {
        data.resize(static_cast<size_t>(id) + 1);
    }

    data[id] = v;

    // Insertar el identificador en cada tabla.
    for (int i = 0; i < num_tables; i++) {

        uint64_t key = hash_vector(v, i);

        tables[i][key].push_back(id);
    }
}

// Busca los k vecinos mas cercanos entre los candidatos LSH.
vector<int> LSHIndex::search(
    const vector<float>& query, int k)
{
    if (query.size() != static_cast<size_t>(dimension) ||
        k <= 0) {
        return {};
    }

    vector<int> candidates;

    // Buscar los buckets correspondientes a la consulta.
    for (int i = 0; i < num_tables; i++) {

        uint64_t key = hash_vector(query, i);

        auto it = tables[i].find(key);

        if (it != tables[i].end()) {

            const vector<int>& bucket = it->second;

            for (int id : bucket) {
                candidates.push_back(id);
            }
        }
    }

    // Eliminar candidatos repetidos.
    unordered_set<int> unique_candidates(
        candidates.begin(), candidates.end()
    );

    // Almacenar distancia cuadrada e identificador.
    vector<pair<float, int>> distances;

    for (int id : unique_candidates) {

        // Verificar que el identificador sea valido.
        if (id < 0 ||
            id >= static_cast<int>(data.size()) ||
            data[id].size() != static_cast<size_t>(dimension)) {
            continue;
        }

        float distance = 0.0f;

        // Calcular distancia euclidiana al cuadrado.
        for (int d = 0; d < dimension; d++) {

            float diff = query[d] - data[id][d];

            distance += diff * diff;
        }

        distances.push_back({distance, id});
    }

    // Ordenar de menor a mayor distancia.
    sort(distances.begin(), distances.end());

    // Devolver los primeros k identificadores.
    vector<int> result;

    for (int i = 0;
         i < k && i < static_cast<int>(distances.size());
         i++) {

        result.push_back(distances[i].second);
    }

    return result;
}
