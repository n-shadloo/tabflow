#include "expression.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace std;


static bool is_digit(char ch)
{
    return ch >= '0' && ch <= '9';
}

static bool is_letter(char ch)
{
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '_';
}

static bool is_space(char ch)
{
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n'
           || ch == '\v' || ch == '\f';
}

static int scan_decimal(const string &text, int position, bool &has_digit)
{
    has_digit = false;
    while (position < (int)text.length() && is_digit(text[position]))
    {
        has_digit = true;
        position++;
    }
    if (position < (int)text.length() && text[position] == '.')
    {
        position++;
        while (position < (int)text.length() && is_digit(text[position]))
        {
            has_digit = true;
            position++;
        }
    }
    return position;
}

bool parse_number(const string &text, double &number, string &error)
{
    int start = 0;
    if (!text.empty() && (text[0] == '+' || text[0] == '-'))
    {
        start = 1;
    }

    bool has_digit = false;
    if (scan_decimal(text, start, has_digit) == (int)text.length() && has_digit)
    {
        char *end = nullptr;
        double value = strtod(text.c_str(), &end);
        if (end == text.c_str() + text.length() && isfinite(value))
        {
            number = value;
            return true;
        }
    }

    error = "invalid number '" + text + "'";
    return false;
}


static void skip_spaces(const string &text, int &position)
{
    while (position < (int)text.length() && is_space(text[position]))
    {
        position++;
    }
}

static char peek_char(const string &text, int &position)
{
    skip_spaces(text, position);
    if (position >= (int)text.length())
    {
        return '\0';
    }
    return text[position];
}

static ExpressionNode *fail_parse(int position, string &error, const string &message)
{
    error = "formula at column " + to_string(position + 1) + ": " + message;
    return nullptr;
}

static ExpressionNode *make_node(const string &token, double number = 0,
                                 ExpressionNode *left = nullptr, ExpressionNode *right = nullptr)
{
    ExpressionNode *node = new ExpressionNode;
    node->token = token;
    node->number = number;
    node->left = left;
    node->right = right;
    return node;
}

static ExpressionNode *parse_sum(const string &text, int &position, string &error);
static ExpressionNode *parse_unary(const string &text, int &position, string &error);

static ExpressionNode *parse_atom(const string &text, int &position, string &error)
{
    char ch = peek_char(text, position);
    if (ch == '(')
    {
        position++;
        ExpressionNode *node = parse_sum(text, position, error);
        if (node == nullptr)
        {
            return nullptr;
        }
        if (peek_char(text, position) != ')')
        {
            free_expression(node);
            return fail_parse(position, error, "expected ')'");
        }
        position++;
        return node;
    }

    int start = position;
    if (is_letter(ch))
    {
        do
        {
            position++;
        } while (position < (int)text.length()
                 && (is_letter(text[position]) || is_digit(text[position])));

        string token = text.substr(start, position - start);
        if (token != "visits" && token != "idle")
        {
            return fail_parse(start, error, "unknown variable '" + token + "'");
        }
        return make_node(token);
    }

    if (is_digit(ch) || ch == '.')
    {
        bool has_digit = false;
        position = scan_decimal(text, start, has_digit);
        string token = text.substr(start, position - start);
        double number = 0;
        string number_error;
        if (!parse_number(token, number, number_error))
        {
            return fail_parse(start, error, number_error);
        }
        return make_node(token, number);
    }

    return fail_parse(position, error, "expected a number, variable, or '('");
}

static ExpressionNode *parse_power(const string &text, int &position, string &error)
{
    ExpressionNode *left = parse_atom(text, position, error);
    if (left == nullptr)
    {
        return nullptr;
    }

    if (peek_char(text, position) == '^')
    {
        position++;
        ExpressionNode *right = parse_unary(text, position, error);
        if (right == nullptr)
        {
            free_expression(left);
            return nullptr;
        }
        return make_node("^", 0, left, right);
    }

    return left;
}

static ExpressionNode *parse_unary(const string &text, int &position, string &error)
{
    if (peek_char(text, position) == '-')
    {
        position++;
        ExpressionNode *child = parse_unary(text, position, error);
        if (child == nullptr)
        {
            return nullptr;
        }
        return make_node("neg", 0, child);
    }

    return parse_power(text, position, error);
}

static ExpressionNode *parse_product(const string &text, int &position, string &error)
{
    ExpressionNode *left = parse_unary(text, position, error);
    if (left == nullptr)
    {
        return nullptr;
    }

    char op = peek_char(text, position);
    while (op == '*' || op == '/')
    {
        position++;
        ExpressionNode *right = parse_unary(text, position, error);
        if (right == nullptr)
        {
            free_expression(left);
            return nullptr;
        }
        left = make_node(string(1, op), 0, left, right);
        op = peek_char(text, position);
    }

    return left;
}

static ExpressionNode *parse_sum(const string &text, int &position, string &error)
{
    ExpressionNode *left = parse_product(text, position, error);
    if (left == nullptr)
    {
        return nullptr;
    }

    char op = peek_char(text, position);
    while (op == '+' || op == '-')
    {
        position++;
        ExpressionNode *right = parse_product(text, position, error);
        if (right == nullptr)
        {
            free_expression(left);
            return nullptr;
        }
        left = make_node(string(1, op), 0, left, right);
        op = peek_char(text, position);
    }

    return left;
}


ExpressionNode *parse_expression(const string &text, string &error)
{
    int position = 0;
    ExpressionNode *root = parse_sum(text, position, error);
    if (root == nullptr)
    {
        return nullptr;
    }

    skip_spaces(text, position);
    if (position != (int)text.length())
    {
        free_expression(root);
        return fail_parse(position, error, "unexpected token");
    }

    return root;
}

void free_expression(ExpressionNode *node)
{
    if (node == nullptr)
    {
        return;
    }
    free_expression(node->left);
    free_expression(node->right);
    delete node;
}

bool evaluate_expression(const ExpressionNode *node, double visits, double idle, double &result, string &error)
{
    if (node->left == nullptr)
    {
        if (node->token == "visits")
        {
            result = visits;
        }
        else if (node->token == "idle")
        {
            result = idle;
        }
        else
        {
            result = node->number;
        }
        return true;
    }

    double first = 0;
    if (!evaluate_expression(node->left, visits, idle, first, error))
    {
        return false;
    }

    if (node->right == nullptr)
    {
        result = -first;
        return true;
    }

    double second = 0;
    if (!evaluate_expression(node->right, visits, idle, second, error))
    {
        return false;
    }

    double value = 0;
    char op = node->token[0];
    if (op == '+')
    {
        value = first + second;
    }
    else if (op == '-')
    {
        value = first - second;
    }
    else if (op == '*')
    {
        value = first * second;
    }
    else if (op == '/')
    {
        if (second == 0)
        {
            error = "division by zero";
            return false;
        }
        value = first / second;
    }
    else
    {
        if ((first < 0 && trunc(second) != second) || (first == 0 && second < 0))
        {
            error = "power has no real result";
            return false;
        }
        value = pow(first, second);
    }

    if (!isfinite(value))
    {
        error = "formula result is out of range";
        return false;
    }

    result = value;
    return true;
}

string expression_preorder(const ExpressionNode *node)
{
    string text = node->token;
    if (node->left != nullptr)
    {
        text += " " + expression_preorder(node->left);
    }
    if (node->right != nullptr)
    {
        text += " " + expression_preorder(node->right);
    }
    return text;
}

string expression_inorder(const ExpressionNode *node)
{
    if (node->right != nullptr)
    {
        return "(" + expression_inorder(node->left) + " " + node->token + " " + expression_inorder(node->right) + ")";
    }
    if (node->left != nullptr)
    {
        return "(-" + expression_inorder(node->left) + ")";
    }
    return node->token;
}

string expression_postorder(const ExpressionNode *node)
{
    string text;
    if (node->left != nullptr)
    {
        text += expression_postorder(node->left) + " ";
    }
    if (node->right != nullptr)
    {
        text += expression_postorder(node->right) + " ";
    }
    return text + node->token;
}

string format_score(double score)
{
    char buffer[512];
    snprintf(buffer, sizeof(buffer), "%.2f", score);
    string text = buffer;
    if (text.length() >= 3 && text.substr(text.length() - 3) == ".00")
    {
        text.erase(text.length() - 3);
    }
    if (text == "-0")
    {
        return "0";
    }
    return text;
}
