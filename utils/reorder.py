
def reorder_weights(filename="../test_14_7.csv", layers=[49, 14, 7, 3]):
    fw = open("w14_7.txt", "w")

    with open(filename, "r") as f_read:
        for n in range(1, len(layers)):
            weights = []
            for i in range(layers[n]): 
                weights.append(f_read.readline().strip().split(','))

            for i in range(layers[n-1]):
                for j in range(layers[n]):
                    fw.write(f"{weights[j][i]} ")

            fw.write("\n")

    fw.close()


def main():
    reorder_weights()


if __name__ == "__main__":
    main()
