#include <iostream>
#include "lsh_index.h"

using namespace std;

int main() {

    // Crear indice LSH
    LSHIndex indice(128, 4, 3, 4.0f);

    cout << "Indice LSH creado correctamente." << endl;

    return 0;
}
