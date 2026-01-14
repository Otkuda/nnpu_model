import numpy as np
from math import exp


def readWeights(filename):
    res = []
    with open(filename, "r") as f:
        nl = int(f.readline())
        layers = list(map(int, f.readline().strip().split()))
        for i in range(1, len(layers)):
            line = f.readline().strip().split()
            arr = np.zeros((layers[i], layers[i-1]))
            for c in range(layers[i-1]):
                for r in range(layers[i]):
                    arr[r][c] = float(line[r + layers[i] * c])

            res.append(arr)
    return res

def readInput(filename):
    res = np.zeros((49, 1))
    with open(filename, "r") as f:
        line = f.readline().strip().split()[:49]
        for i in range(len(line)):
            res[i][0] = float(line[i])

    return res

def distributeWeights(arr, num):
    idx = 0
    res = [[] for _ in range(num)]
    print(res)
    arrt = arr.T.flatten()
    for i in range(len(arrt)):
        res[idx].append(float(arrt[i]))
        if idx < num-1:
            idx += 1
        else:
            idx = 0

    return res

def main():
    filename = "../input/w14_7.txt"
    inputfile = "../input/data_in.txt"
    ms = readWeights(filename)
    inp = readInput(inputfile)
    print(len(ms[0].T.flatten()))
   #distr = distributeWeights(ms[0], 3)
   #for i in range(3):
   #    print(distr[i], len(distr[i]))

    mul1 = np.dot(ms[0], inp)
    print(mul1)
    m1e = 1 / (1 + np.exp(-mul1))
    print(m1e, m1e.shape)
    mul2 = np.dot(ms[1], m1e)
    print(mul2)
    m2e = 1 / (1 + np.exp(-mul2))
    print(m2e)
    mul3 = np.dot(ms[2], m2e)
    m3e = 1 / (1 + np.exp(-mul3))
    print(m3e)
    


if __name__ == "__main__":
    main()
