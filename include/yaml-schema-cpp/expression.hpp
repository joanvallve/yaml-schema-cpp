/**
 * @file expression.hpp
 * @brief Expressions in the MANDATORY, DEFAULT, VALUE, MIN and MAX keys of schema specifications.
 *
 * Expressions start with '$' and follow the exprtk syntax (http://www.partow.net/programming/exprtk). The symbols are
 * the names of other parameters at the same level in the schema/input (e.g. "$mode == 'auto' and n_threads > 0").
 *
 * In MANDATORY the result is casted to bool. In MIN and MAX it is a bound of the (numeric) field. In DEFAULT and VALUE
 * it is only an expression if the field is a bool or a numeric scalar (see isValueExpression()); otherwise a value
 * starting with '$' is a literal (e.g. a string).
 */
#pragma once

#include "yaml-cpp/yaml.h"

namespace yaml_schema_cpp
{
/**
 * @brief Check if a node is an expression.
 * @param node YAML node
 * @return true if node is a scalar starting with '$'
 */
bool isExpression(const YAML::Node& node);

/**
 * @brief Check if a string is an expression.
 * @param expression string
 * @return true if expression starts with '$'
 */
bool isExpression(const std::string& expression);

/**
 * @brief Check if DEFAULT or VALUE of a specification node is an expression.
 *
 * Expressions in DEFAULT and VALUE are only allowed for fields whose TYPE is "bool" or numeric (see isNumericType()),
 * not sequences. For other types, a value starting with '$' is not an expression (e.g. a literal string).
 *
 * @param node_schema specification node
 * @param key DEFAULT or VALUE
 * @return true if node_schema[key] is an expression and TYPE is bool or numeric
 */
bool isValueExpression(const YAML::Node& node_schema, const std::string& key);

/**
 * @brief Check if a specification node has any expression.
 * @param node_schema schema node
 * @return true if node_schema is a specification with an expression in MANDATORY, MIN or MAX, or in DEFAULT or VALUE
 * (see isValueExpression())
 */
bool hasExpression(const YAML::Node& node_schema);

/**
 * @brief Check the syntax of an expression in a schema.
 *
 * All symbols in the expression should be parameters specified in node_schema_parent (i.e. at the same level) of
 * basic type (see isBasicType()) or string type, either mandatory (MANDATORY true) or with DEFAULT, and without any
 * expression themselves (see hasExpression()).
 *
 * @param node_expression node containing the expression (starting with '$')
 * @param node_schema_parent schema node containing the specifications of the parameters in the expression
 * @param err OUTPUT error message (if not valid)
 * @return true if the expression is valid
 */
bool checkExpression(const YAML::Node& node_expression, const YAML::Node& node_schema_parent, std::string& err);

/**
 * @brief Evaluate an expression with the values of an input node.
 *
 * The values of the symbols are taken from node_input_parent. Their type (bool, number or string) is taken from the
 * specifications in node_schema_parent if available, otherwise it is deduced from the value. Bools are 1 (true) or
 * 0 (false).
 *
 * @param expression_str expression (starting with '$')
 * @param node_input_parent input node containing the parameters in the expression
 * @param node_schema_parent schema node containing the specifications of the parameters (undefined if not available)
 * @return result of the expression
 * @throws std::runtime_error if the expression cannot be compiled (e.g. wrong syntax or a parameter is missing)
 */
double evalExpressionValue(std::string       expression_str,
                           const YAML::Node& node_input_parent,
                           const YAML::Node& node_schema_parent = YAML::Node(YAML::NodeType::Undefined));

/**
 * @brief Evaluate a boolean expression with the values of an input node (see evalExpressionValue()).
 *
 * @param expression_str expression (starting with '$')
 * @param node_input_parent input node containing the parameters in the expression
 * @param node_schema_parent schema node containing the specifications of the parameters (undefined if not available)
 * @return result of the expression casted to bool (numeric values are true except for 0)
 * @throws std::runtime_error if the expression cannot be compiled (e.g. wrong syntax or a parameter is missing)
 */
bool evalExpressionBool(std::string       expression_str,
                        const YAML::Node& node_input_parent,
                        const YAML::Node& node_schema_parent = YAML::Node(YAML::NodeType::Undefined));

/**
 * @brief Remove the leading '$' of an expression (if any).
 * @param expression_str INPUT/OUTPUT expression
 */
void preProcessExpression(std::string& expression_str);

}  // namespace yaml_schema_cpp
