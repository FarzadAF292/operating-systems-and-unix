import time
import socket
import pika

worker_id = socket.gethostname()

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
channel.basic_qos(prefetch_count=1)


def process_task(ch, method, properties, body):
    number = int(body.decode())
    result = number ** 2

    time.sleep(2)

    print(
        f"Worker {worker_id}: {number}^2 = {result}",
        flush=True
    )

    ch.basic_ack(delivery_tag=method.delivery_tag)


channel.basic_consume(
    queue="tasks",
    on_message_callback=process_task
)

print(f"Worker {worker_id} started", flush=True)

channel.start_consuming()