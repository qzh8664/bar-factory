import re
import traceback


class Node:
    """
    定价表达式的抽象语法树节点
    """

    def __init__(self, type: str, value: any = None, children: list["Node"] = None):
        self.type: str = type
        self.value: any = value
        self.children = children if children is not None else []


class Token:
    """
    定价表达式的词法单元
    """

    def __init__(self, type: str, value: any):
        self.type: str = type
        self.value: str = value

    def __str__(self) -> str:
        return f"{self.__class__}:{self.type}({self.value})"


def tokenize(expression):
    """
    定价表达式的词法分析器
    """

    token_specification = [
        ("NUMBER", r"\d+(\.\d*)?"),  # Integer, decimal number, or number with sign
        ("PLUS", r"\+"),  # Plus sign
        ("MINUS", r"-"),  # Minus sign
        ("TIMES", r"\*"),  # Multiplication sign
        ("DIVIDE", r"/"),  # Division sign
        (
            "VARIABLE",
            r"[a-zA-Z_][a-zA-Z\d_]*",
        ),  # Variable name: starts with letter, followed by letters or digits
        ("LPAREN", r"\("),  # Left parenthesis
        ("RPAREN", r"\)"),  # Right parenthesis
        ("SKIP", r"[ \t]+"),  # Skip over spaces and tabs
    ]
    tok_regex = "|".join("(?P<%s>%s)" % pair for pair in token_specification)

    tokens = []
    for mo in re.finditer(tok_regex, expression):
        kind = mo.lastgroup
        value = mo.group()
        if kind == "SKIP":
            continue
        elif kind == "NUMBER":
            value = (
                float(value)
                if "." in value or "+" in value or "-" in value
                else int(value)
            )
        tokens.append(Token(kind, value))
    return tokens


def parse_expression(tokens):
    """
    定价表达式的语法分析器
    """

    def next_token():
        """
        词法单元迭代器
        """
        nonlocal current_token_index
        if current_token_index < len(tokens):
            token = tokens[current_token_index]
            current_token_index += 1
            return token
        return None

    def parse_factor():
        """
        解析项, 解析合约占位符和倍数
        """
        token = next_token()
        if token.type == "NUMBER":
            return Node("number", token.value)
        elif token.type == "VARIABLE":
            return Node("variable", token.value)
        elif token.type == "LPAREN":
            node = parse_expression()
            token = next_token()
            if token.type != "RPAREN":
                raise ValueError("Missing right parenthesis")
            return node
        else:
            raise ValueError(f"Unexpected token: {token}")

    def parse_term():
        """
        解析项, 解析乘法
        """
        nonlocal current_token_index
        node = parse_factor()
        while True:
            token = next_token()
            if token is None:
                return node
            if token.type == "TIMES":
                node = Node("multiplication", children=[node, parse_factor()])
            else:
                current_token_index -= 1
                return node

    def parse_expression_inner():
        """
        解析表达式, 解析买、卖、价格比
        """
        nonlocal current_token_index
        node = parse_term()
        while True:
            token = next_token()
            if token is None:
                return node
            if token.type == "PLUS":
                node = Node("addition", children=[node, parse_term()])
            elif token.type == "MINUS":
                node = Node("subtraction", children=[node, parse_term()])
            elif token.type == "DIVIDE":
                node = Node("division", children=[node, parse_term()])
            else:
                current_token_index -= 1
                return node

    current_token_index = 0
    return parse_expression_inner()


def print_ast(node, indent=0, output=print):
    """
    打印抽象语法树
    """
    prefix = "  " * indent
    output(f"{prefix} {node.type}: {node.value}")
    for child in node.children:
        print_ast(child, indent + 1, output)


def extract_coefficients(ast: Node):
    """
    提取定价表达式的系数,
    通过遍历抽象语法树, 提取变量的系数
    """
    coefficients = {}

    def traverse(node: Node):
        """
        遍历抽象语法树节点
        """
        # print(f"Traversing node: {node.type}({node.value})")
        if node.type == "multiplication":
            v = None
            n = None
            for child in node.children:
                if child.type == "number":
                    n = child.value
                elif child.type == "variable":
                    v = child.value
            if n is None:
                n = 1
            if v is not None:
                if v in coefficients:
                    coefficients[v] += n
                else:
                    coefficients[v] = n

        elif node.type in ["addition", "subtraction", "division"]:
            # This is an addition or subtraction node.
            for child in node.children:
                traverse(child)
        elif node.type == "variable":
            v = node.value
            if v in coefficients:
                coefficients[v] += 1
            else:
                coefficients[v] = 1

    traverse(ast)
    return coefficients


def parse_leg_ratio(price_formula: str) -> dict:
    """
    从Spreader定价表达式中, 解析腿的比例系数
    期待的表达式格式: "leg1 - 2.5*leg2 + 3.5*leg3"
    原则上系数是一个正数
    """
    tokens = tokenize(price_formula)
    ast = parse_expression(tokens)
    coefficients = extract_coefficients(ast)
    return coefficients


def parse_root_operator(price_formula: str) -> str:
    """
    从Spreader定价表达式中, 解析根运算符

    addition
    subtraction
    division
    """
    try:
        tokens = tokenize(price_formula)
        ast = parse_expression(tokens)
        return ast.type
    except ValueError as e:
        # addition
        # subtraction
        # division
        return None


if __name__ == "__main__":
    # expression = "-1*leg1 - -leg2 + 2.5*leg3"
    # expression = "1*leg1 - leg2 + 2.5*leg3"
    # expression = "-1*leg1 - leg2 + 2.5*leg3"
    # expression = "2*leg1 / 3*leg2"
    # expression = "leg1 - 2.5*leg2 + leg3"
    # expression = "2.5*leg1 - 1.4*leg2 + -3.5*leg3"
    # expression = "2.5*leg1-1.4*leg2-3.5*leg3"
    # expression = "3*leg1-2*leg2"
    # expression = "3*leg1+2*leg2"
    # expression = "3*leg1+2*leg2"
    # expression = "3*leg1/2*leg2"
    expression = "3*leg1/2*leg2-leg3"
    # expression = "3*leg1+2*leg2/leg3"

    print(f"Expression: {expression}")

    try:
        tokens = tokenize(expression)
        for token in tokens:
            print(token)
        ast = parse_expression(tokens)
        print_ast(ast)

        coefficients = extract_coefficients(ast)
        print(coefficients)
    except ValueError as e:
        print(f"Error: {e}")
        print(f"traceback: {traceback.format_exc()}")

    print(parse_leg_ratio(expression))

    print(parse_root_operator(expression))
