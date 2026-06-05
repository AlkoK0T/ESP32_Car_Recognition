import tensorflow as tf
from tensorflow.keras import layers

IMG_SIZE = 96
BATCH_SIZE = 8

dataset = tf.keras.utils.image_dataset_from_directory(
    "./data",
    labels="inferred",
    label_mode="binary",
    image_size=(IMG_SIZE, IMG_SIZE),
    color_mode="grayscale",
    batch_size=BATCH_SIZE,
    validation_split=0.2,
    subset="both",
    seed=123
)

train_ds, val_ds = dataset

model = tf.keras.Sequential([
    layers.Rescaling(1./255),

    layers.Conv2D(8, 3, activation="relu"),
    layers.MaxPooling2D(),

    layers.Conv2D(16, 3, activation="relu"),
    layers.MaxPooling2D(),

    layers.Flatten(),

    layers.Dense(32, activation="relu"),

    layers.Dense(1, activation="sigmoid")
])

model.compile(
    optimizer="adam",
    loss="binary_crossentropy",
    metrics=["accuracy"]
)

model.fit(
    train_ds,
    validation_data=val_ds,
    epochs=15
)

model.save("car_model.keras")