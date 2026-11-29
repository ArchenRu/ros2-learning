from demo_python_pkg.person_node import PersonNode,rclpy

class WriterNode(PersonNode):
    def __init__(self,node_name: str,name: str,age: int,book: str) ->None:
        super().__init__(node_name,name,age)
        self.book=book
    def write(self,fans: int):
        self.get_logger().info(f"作者{self.name},年龄{self.age},著作:{self.book},粉丝量:{fans}")
def main():
    node = WriterNode("zhangsan","张三",18,"论语")
    node.eat('鱼香肉丝')
    node.write(100)
    rclpy.spin(node)
    rclpy.shutdown()