#pragma once

#include <string>

using namespace std;

struct ExpressionNode
{
    string token;
    double number = 0;
    ExpressionNode *left = nullptr;
    ExpressionNode *right = nullptr;
};

ExpressionNode *parse_expression(const string &text, string &error);
void free_expression(ExpressionNode *node);

bool evaluate_expression(const ExpressionNode *node, double visits, double idle, double &result, string &error);
string expression_preorder(const ExpressionNode *node);
string expression_inorder(const ExpressionNode *node);
string expression_postorder(const ExpressionNode *node);

bool parse_number(const string &text, double &number, string &error);
string format_score(double score);
