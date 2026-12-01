from queue import Queue

from example_interfaces.msg import String
import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
import requests


class NovelPubNode(Node):
    def __init__(self, node_name):
        super().__init__(node_name)
        self.get_logger().info(f'{node_name},启动！')
        self.novels_queue_ = Queue()
        self.novel_publisher_ = self.create_publisher(String, 'novel', 10)
        self.create_timer(5, self.timer_callback)
        self.declare_parameter(
            'novel_source', 'http://127.0.0.1:8000/novel1.txt')

    def timer_callback(self):
        if self.novels_queue_.qsize() > 0:
            line = self.novels_queue_.get()
            msg = String()
            msg.data = line
            self.novel_publisher_.publish(msg)
            self.get_logger().info(f'发布了：{msg}')

    def download(self, source):
        if not source.startswith(('http://', 'https://')):
            raise ValueError(f'小说地址必须是 HTTP URL：{source}')
        response = requests.get(source, timeout=10)
        response.raise_for_status()
        response.encoding = response.apparent_encoding or 'utf-8'
        text = response.text
        self.get_logger().info(f'下载{source},{len(text)}')
        for line in text.splitlines():
            self.novels_queue_.put(line)


def main():
    rclpy.init()
    node = NovelPubNode('novel_pub')
    try:
        source = node.get_parameter('novel_source').value
        node.download(source)
        rclpy.spin(node)
    except (KeyboardInterrupt, ExternalShutdownException):
        return
    except (ValueError, requests.RequestException) as exc:
        node.get_logger().error(f'小说加载失败：{exc}')
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()
