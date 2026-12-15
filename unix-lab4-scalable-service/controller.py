import time
import pika

connection = pika.BlockingConnection(
    pika.ConnectionParameters(
        host="rabbitmq",
        credentials=pika.PlainCredentials(
            "labuser", "labpassword"
        )
    )
)

channel = connection.channel()
channel.queue_declare(queue="tasks", durable=True)

number = 1

while True:
    channel.basic_publish(
        exchange="",
        routing_key="tasks",
        body=str(number),
        properties=pika.BasicProperties(delivery_mode=2)
    )

    print(f"Sent task: {number}", flush=True)

    number += 1
    time.sleep(1)