import tensorflow as tf

interpreter = tf.lite.Interpreter(
    model_path="car_model_float.tflite"
)

print(interpreter.get_input_details())
print(interpreter.get_tensor_details())