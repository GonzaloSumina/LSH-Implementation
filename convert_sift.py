
import h5py
import numpy as np
import os

input_file = "../datasets/sift-128-euclidean.hdf5"

def save_matrix(filename, matrix):
    matrix = np.ascontiguousarray(matrix)
    rows, cols = matrix.shape

    with open(filename, "wb") as f:
        np.array([rows, cols], dtype=np.uint32).tofile(f)
        matrix.tofile(f)

with h5py.File(input_file, "r") as f:
    train = np.asarray(f["train"], dtype=np.float32)
    test = np.asarray(f["test"], dtype=np.float32)
    neighbors = np.asarray(f["neighbors"], dtype=np.int32)

    print("Train:", train.shape)
    print("Test:", test.shape)
    print("Neighbors:", neighbors.shape)

    save_matrix("sift_train.bin", train)
    save_matrix("sift_test.bin", test)
    save_matrix("sift_neighbors.bin", neighbors)

print("Conversion terminada.")
