with open("car_model_float.tflite", "rb") as f:
    data = f.read()

with open("./model.h", "w") as f:

    f.write("#pragma once\n\n")

    f.write("const unsigned char model_data[] = {\n")

    for i, byte in enumerate(data):

        f.write(f"0x{byte:02x},")

        if i % 16 == 0:
            f.write("\n")

    f.write("\n};\n")

    f.write(
        f"const unsigned int model_data_len = {len(data)};"
    )