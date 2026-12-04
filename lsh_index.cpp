#include "lsh_index.h"

#include <iostream>
#include <cmath>
#include <random>
#include <functional>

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

size_t LSHIndex::hash_vector(const vector<float> & v, int table_id){
    size_t final_hash = 0;
    for(int j=0; j<hashes_per_table; j++){
        float dot_product=0;
        for(int i=0; i<dimension;i++){
            dot_product+=projections[table_id][j][i] * v[i];
        }
        float value = dot_product+offsets[table_id][j];
        int hash_value = floor(value/bucket_width);
    }
    // Uso de MurmurHash3 (finalizer de 32 bits)
    /*
    // Aqui va el MurmurHash3
    */
}
