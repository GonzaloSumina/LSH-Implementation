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

    // Distribucion normal para las proyecciones
    normal_distribution<float> normal(0.0f, 1.0f);

    // Distribucion uniforme para los desplazamientos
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
